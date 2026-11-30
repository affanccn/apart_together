// Copyright Epic Games, Inc. All Rights Reserved.

#include "Characters/ATPlayerBase.h"
#include "Core/ATPlayerState.h"
#include "Systems/Interaction/ATInteractionComponent.h"
#include "Systems/Notebook/ATNotebookComponent.h"
#include "Systems/WalkieTalkie/ATWalkieTalkieComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "MyProject.h"

AATPlayerBase::AATPlayerBase()
{
	bReplicates = true;
	SetReplicateMovement(true);

	GetCapsuleComponent()->InitCapsuleSize(34.0f, 96.0f);

	FirstPersonCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
	FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
	FirstPersonCamera->bUsePawnControlRotation = true;

	// Third-person representation visible to the partner through glass and multi-floor views
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -90.0f), FRotator(0.0f, -90.0f, 0.0f));

	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;

	InteractionComponent = CreateDefaultSubobject<UATInteractionComponent>(TEXT("InteractionComponent"));
	WalkieTalkieComponent = CreateDefaultSubobject<UATWalkieTalkieComponent>(TEXT("WalkieTalkieComponent"));
	NotebookComponent = CreateDefaultSubobject<UATNotebookComponent>(TEXT("NotebookComponent"));
}

EATPlayerRole AATPlayerBase::GetPlayerRole() const
{
	if (DefaultCharacterRole != EATPlayerRole::None)
	{
		return DefaultCharacterRole;
	}

	if (const AATPlayerState* ATPS = GetPlayerState<AATPlayerState>())
	{
		return ATPS->GetPlayerRole();
	}

	return EATPlayerRole::None;
}

void AATPlayerBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		return;
	}

	if (JumpAction)
	{
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}

	if (MoveAction)
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AATPlayerBase::MoveInput);
	}

	if (LookAction)
	{
		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AATPlayerBase::LookInput);
	}

	if (MouseLookAction)
	{
		EnhancedInput->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AATPlayerBase::LookInput);
	}
}

void AATPlayerBase::MoveInput(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();
	DoMove(MovementVector.X, MovementVector.Y);
}

void AATPlayerBase::LookInput(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();
	DoAim(LookAxisVector.X, LookAxisVector.Y);
}

void AATPlayerBase::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void AATPlayerBase::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}
