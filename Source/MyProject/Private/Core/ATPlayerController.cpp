// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATPlayerController.h"
#include "Core/ATGameMode.h"
#include "Characters/ATPlayerBase.h"
#include "Systems/Interaction/ATInteractionComponent.h"
#include "Systems/WalkieTalkie/ATWalkieTalkieComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "MyProject.h"

AATPlayerController::AATPlayerController()
{
}

void AATPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (!bInputContextsInitialized)
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* Context : DefaultMappingContexts)
			{
				if (Context)
				{
					Subsystem->AddMappingContext(Context, 0);
				}
			}
			bInputContextsInitialized = true;
		}
	}

	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}

void AATPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!InputComponent)
	{
		return;
	}

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);

	if (EnhancedInput && InteractAction)
	{
		EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AATPlayerController::OnInteractPressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::E, IE_Pressed, this, &AATPlayerController::OnInteractPressed);
	}

	if (EnhancedInput && WalkieAction)
	{
		EnhancedInput->BindAction(WalkieAction, ETriggerEvent::Started, this, &AATPlayerController::OnWalkiePressed);
		EnhancedInput->BindAction(WalkieAction, ETriggerEvent::Completed, this, &AATPlayerController::OnWalkieReleased);
	}
	else
	{
		InputComponent->BindKey(EKeys::V, IE_Pressed, this, &AATPlayerController::OnWalkiePressed);
		InputComponent->BindKey(EKeys::V, IE_Released, this, &AATPlayerController::OnWalkieReleased);
	}

	if (EnhancedInput && NotebookAction)
	{
		EnhancedInput->BindAction(NotebookAction, ETriggerEvent::Started, this, &AATPlayerController::OnNotebookPressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::J, IE_Pressed, this, &AATPlayerController::OnNotebookPressed);
	}

#if !UE_BUILD_SHIPPING
	if (EnhancedInput && DebugSwitchRoleAction)
	{
		EnhancedInput->BindAction(DebugSwitchRoleAction, ETriggerEvent::Started, this, &AATPlayerController::OnDebugSwitchRolePressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AATPlayerController::OnDebugSwitchRolePressed);
	}
#endif
}

void AATPlayerController::OnInteractPressed()
{
	if (const AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
	{
		if (UATInteractionComponent* InteractionComp = PlayerBase->GetInteractionComponent())
		{
			InteractionComp->TryInteract();
		}
	}
}

void AATPlayerController::OnWalkiePressed()
{
	if (const AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
	{
		if (UATWalkieTalkieComponent* WalkieComp = PlayerBase->GetWalkieTalkieComponent())
		{
			WalkieComp->StartTransmit();
		}
	}
}

void AATPlayerController::OnWalkieReleased()
{
	if (const AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
	{
		if (UATWalkieTalkieComponent* WalkieComp = PlayerBase->GetWalkieTalkieComponent())
		{
			WalkieComp->StopTransmit();
		}
	}
}

void AATPlayerController::OnNotebookPressed()
{
	const AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>();
	if (!PlayerBase || !PlayerBase->HasNotebookAccess())
	{
		return;
	}

	OnNotebookToggleRequested.Broadcast();
}

void AATPlayerController::OnDebugSwitchRolePressed()
{
#if !UE_BUILD_SHIPPING
	if (IsLocalController())
	{
		Server_DebugSwitchRole();
	}
#endif
}

void AATPlayerController::Server_DebugSwitchRole_Implementation()
{
#if !UE_BUILD_SHIPPING
	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->HandleDebugSwitchRole(this);
		}
	}
#endif
}
