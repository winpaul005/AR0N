// Fill out your copyright notice in the Description page of Project Settings.


#include "C_PlayerCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"
// Sets default values
AC_PlayerCharacter::AC_PlayerCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 85.0f);
	GetCapsuleComponent()->SetRelativeLocation(FVector(0.0f, 0.0f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 200.f;
	SpringArm->bUsePawnControlRotation = true;

		MainCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("MainCamera"));
		//MainCamera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
		MainCamera->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);

		MainCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
		MainCamera->bUsePawnControlRotation = false;
	MaxHealth = 100.0f;
	CurrentHealth = MaxHealth;
	IsLidOpen = false;
	_attackStartDelay = FAttackStartDelay;
}

void AC_PlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AC_PlayerCharacter, CurrentHealth);
}

void AC_PlayerCharacter::SetCurrentHealth(float HealthValue)
{
	if (GetLocalRole() == ROLE_Authority)
	{
		CurrentHealth = FMath::Clamp(HealthValue, 0.0f, MaxHealth);
		OnHealthUpdate();
	}
}

float AC_PlayerCharacter::TakeDamage(float DamageTaken, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	float DamageApplied = CurrentHealth - DamageTaken;
	SetCurrentHealth(DamageApplied);
	return DamageApplied;
}

// Called when the game starts or when spawned
void AC_PlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	//------------INPUT SETUP -------------------------------------------------------------
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}
	}
	
	if (IsLocallyControlled())
	{
		APlayerController* MyController = GetWorld()->GetFirstPlayerController();
		MyController->SetInputMode(FInputModeGameOnly());
	}
	//-----------------------------------------------------------------------------------
}

void AC_PlayerCharacter::Move(const FInputActionValue& Value)
{
	FRotator Rotation = Controller->GetControlRotation();
	FVector2D MovementVector = Value.Get<FVector2D>();
	FVector XDirection = FRotationMatrix(FRotator(0,Rotation.Yaw, 0)).GetUnitAxis(EAxis::X);
	FVector YDirection = FRotationMatrix(FRotator(0, Rotation.Yaw, 0)).GetUnitAxis(EAxis::Y);

	if (Controller != nullptr)
	{
		AddMovementInput(XDirection, MovementVector.Y * FSpeed);
		AddMovementInput(YDirection, MovementVector.X * FSpeed);
		
	}
}

void AC_PlayerCharacter::Look(const FInputActionValue& Value)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();
	if (Controller != nullptr)
	{
		AddControllerYawInput(LookAxisVector.Y * FLookFactor);
		AddControllerPitchInput(LookAxisVector.X * FLookFactor);
	}

}

void AC_PlayerCharacter::InitAttack()
{
	if (!IsLidOpen)
	{
		IsLidOpen = true;
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, FString::Printf(TEXT("%s Opened his lid"), *GetFName().ToString()));
	}
	else
	{
		IsLidOpen = false;
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, FString::Printf(TEXT("%s Closed his lid"), *GetFName().ToString()));
		_attackStartDelay = FAttackStartDelay;
		_attackInterval=0.0f;
	}
}

void AC_PlayerCharacter::Attack()
{
	if(IsLidOpen)
		_attackStartDelay -= GetWorld()->GetDeltaSeconds();;
	if(_attackStartDelay <=0.0f && IsLidOpen)
	{
		_attackInterval -= GetWorld()->GetDeltaSeconds();
		if(_attackInterval <= 0.0f)
		{
			FHitResult OutHit;
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, FString::Printf(TEXT("%s Pewed"), *GetFName().ToString()));
			DrawDebugLine(GetWorld(), this->MainCamera->GetComponentLocation(), this->MainCamera->GetComponentLocation() + this->MainCamera->GetComponentTransform().GetRotation().GetForwardVector() * 1200.f, FColor::Green, false, 1.f);
			if (GetWorld()->LineTraceSingleByChannel(OutHit, this->MainCamera->GetComponentLocation(), this->MainCamera->GetComponentLocation() + this->MainCamera->GetComponentTransform().GetRotation().GetForwardVector() * 1200.f, ECC_Visibility))
			{
				if(OutHit.bBlockingHit != false && OutHit.GetActor() != nullptr)
				{
					GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Yellow, FString::Printf(TEXT("Hit %s"), *OutHit.GetActor()->GetName()));
				}

				TSubclassOf<UDamageType> DamageType;
				if (IsValid(OutHit.GetActor()))
				{
					UGameplayStatics::ApplyPointDamage(OutHit.GetActor(), 5.f, OutHit.ImpactNormal, OutHit, GetInstigator()->Controller, this, DamageType);
				}
			}
			_attackInterval = FAttackInterval;
		}

	}

}

void AC_PlayerCharacter::OnHealthUpdate()
{
	if (IsLocallyControlled())
	{
		//Player side shenanigans
		FString STR_HealthMSG = FString::Printf(TEXT("You have now %f health left"), CurrentHealth);
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Blue, STR_HealthMSG);
		if (CurrentHealth <= 0)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("DEAD!")));
		}
	}
	if (GetLocalRole() == ROLE_Authority)
	{
		//Server side Shenanigans
		GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Blue, FString::Printf(TEXT("%s has %f health left"), *GetFName().ToString(), CurrentHealth));
	}
	//Common sh*t (e.g. Death messages, sounds, etc.)
}
void AC_PlayerCharacter::OnRep_CurrentHealth()
{
	OnHealthUpdate();
}
// Called every frame
void AC_PlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	//Lerp For camera
	if(IsLocallyControlled())
	{
		MainCamera->SetWorldLocationAndRotation(FMath::Lerp(MainCamera->GetComponentLocation(), SpringArm->GetSocketLocation(USpringArmComponent::SocketName), 0.5f), FQuat::Slerp(FQuat(MainCamera->GetComponentRotation()), FQuat(SpringArm->GetSocketRotation(USpringArmComponent::SocketName)), 0.5f));
	}
	Attack();
}

// Called to bind functionality to input
void AC_PlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (IsLocallyControlled()) {
		Super::SetupPlayerInputComponent(PlayerInputComponent);
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
			//Bind all the Input Actions (TBA)
			//EXAMPLE: EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			//And yada yada yada
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AC_PlayerCharacter::Move);
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AC_PlayerCharacter::Look);
			EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &AC_PlayerCharacter::InitAttack);
			EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Completed, this, &AC_PlayerCharacter::InitAttack);
		}
	}
}
