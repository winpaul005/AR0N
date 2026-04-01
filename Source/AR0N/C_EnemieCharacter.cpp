// Fill out your copyright notice in the Description page of Project Settings.


#include "C_EnemieCharacter.h"

// Sets default values
AC_EnemieCharacter::AC_EnemieCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

}

// Called when the game starts or when spawned
void AC_EnemieCharacter::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AC_EnemieCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

// Called to bind functionality to input
void AC_EnemieCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

