// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATPlayerController.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Characters/ATPlayerBase.h"
#include "Systems/Interaction/ATInteractionComponent.h"
#include "Systems/Notebook/ATNotebookComponent.h"
#include "Systems/WalkieTalkie/ATWalkieTalkieComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "MyProject.h"
#include "TimerManager.h"
#include "UI/ATCinematicUIWidget.h"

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
	BindActivePawnComponents(GetPawn());

	if (UWorld* World = GetWorld())
	{
		InitUITimerHandle = World->GetTimerManager().SetTimerForNextTick(this, &AATPlayerController::InitializeCinematicUI);
	}
}

void AATPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(InitUITimerHandle);
	}
	if (CinematicUIWidget)
	{
		CinematicUIWidget->RemoveFromParent();
		CinematicUIWidget = nullptr;
	}
	UnbindActivePawnComponents();
	Super::EndPlay(EndPlayReason);
}

void AATPlayerController::InitializeCinematicUI()
{
	if (!IsLocalController() || CinematicUIWidget)
	{
		return;
	}

	TArray<UUserWidget*> LegacyWidgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, LegacyWidgets, UUserWidget::StaticClass(), true);
	for (UUserWidget* Widget : LegacyWidgets)
	{
		if (!Widget || Widget->GetOwningPlayer() != this || Widget == CinematicUIWidget)
		{
			continue;
		}

		const FString ClassName = GetNameSafe(Widget->GetClass());
		if (ClassName.Contains(TEXT("WBP_HUD")) ||
			ClassName.Contains(TEXT("WBP_DialogueSubtitle")) ||
			ClassName.Contains(TEXT("WBP_Notebook")) ||
			ClassName.Contains(TEXT("WBP_ChapterEnd")))
		{
			Widget->SetVisibility(ESlateVisibility::Collapsed);
			Widget->RemoveFromParent();
		}
	}

	CinematicUIWidget = CreateWidget<UATCinematicUIWidget>(this, UATCinematicUIWidget::StaticClass());
	if (CinematicUIWidget)
	{
		CinematicUIWidget->InitializeForController(this);
		CinematicUIWidget->AddToPlayerScreen(100);
		RefreshActivePawnUI();
	}
}

void AATPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (IsLocalController())
	{
		BindActivePawnComponents(InPawn);
	}
}

void AATPlayerController::AcknowledgePossession(APawn* P)
{
	Super::AcknowledgePossession(P);

	if (IsLocalController())
	{
		BindActivePawnComponents(P);
	}
}

void AATPlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();

	if (IsLocalController())
	{
		BindActivePawnComponents(GetPawn());
	}
}

void AATPlayerController::RefreshActivePawnUI()
{
	if (!IsLocalController())
	{
		return;
	}

	BindActivePawnComponents(GetPawn());
}

void AATPlayerController::BindActivePawnComponents(APawn* NewPawn)
{
	if (!IsLocalController())
	{
		return;
	}

	AATPlayerBase* NewATPlayer = Cast<AATPlayerBase>(NewPawn);
	if (BoundPawn.Get() != NewATPlayer)
	{
		UnbindActivePawnComponents();
		BoundPawn = NewATPlayer;

		if (NewATPlayer)
		{
			if (UATInteractionComponent* IC = NewATPlayer->GetInteractionComponent())
			{
				IC->OnFocusedInteractableChanged.AddUniqueDynamic(this, &AATPlayerController::HandleFocusedInteractableChanged);
			}
			if (UATWalkieTalkieComponent* WC = NewATPlayer->GetWalkieTalkieComponent())
			{
				WC->OnTransmittingChanged.AddUniqueDynamic(this, &AATPlayerController::HandleWalkieTransmittingChanged);
			}
			if (UATNotebookComponent* NC = NewATPlayer->GetNotebookComponent())
			{
				NC->OnNotebookUpdated.AddUniqueDynamic(this, &AATPlayerController::HandleNotebookUpdated);
			}
		}
	}

	if (NewATPlayer)
	{
		OnActiveRoleChanged.Broadcast(NewATPlayer->GetPlayerRole());

		if (const UATInteractionComponent* IC = NewATPlayer->GetInteractionComponent())
		{
			OnFocusedPromptUI.Broadcast(IC->GetCurrentFocusedActor(), IC->GetCurrentPrompt());
		}
		else
		{
			OnFocusedPromptUI.Broadcast(nullptr, FText::GetEmpty());
		}

		if (const UATWalkieTalkieComponent* WC = NewATPlayer->GetWalkieTalkieComponent())
		{
			OnWalkieTransmittingUI.Broadcast(WC->IsTransmitting());
		}
		else
		{
			OnWalkieTransmittingUI.Broadcast(false);
		}

		OnNotebookDataUI.Broadcast(NewATPlayer->GetNotebookComponent());
	}
	else
	{
		OnFocusedPromptUI.Broadcast(nullptr, FText::GetEmpty());
		OnWalkieTransmittingUI.Broadcast(false);
		OnNotebookDataUI.Broadcast(nullptr);
	}
}

void AATPlayerController::UnbindActivePawnComponents()
{
	if (AATPlayerBase* OldPlayer = BoundPawn.Get())
	{
		if (UATInteractionComponent* IC = OldPlayer->GetInteractionComponent())
		{
			IC->OnFocusedInteractableChanged.RemoveDynamic(this, &AATPlayerController::HandleFocusedInteractableChanged);
		}
		if (UATWalkieTalkieComponent* WC = OldPlayer->GetWalkieTalkieComponent())
		{
			WC->OnTransmittingChanged.RemoveDynamic(this, &AATPlayerController::HandleWalkieTransmittingChanged);
		}
		if (UATNotebookComponent* NC = OldPlayer->GetNotebookComponent())
		{
			NC->OnNotebookUpdated.RemoveDynamic(this, &AATPlayerController::HandleNotebookUpdated);
		}
	}

	BoundPawn.Reset();
}

void AATPlayerController::HandleFocusedInteractableChanged(AActor* FocusedActor, const FText& PromptText)
{
	OnFocusedPromptUI.Broadcast(FocusedActor, PromptText);
}

void AATPlayerController::HandleWalkieTransmittingChanged(bool bNewTransmitting)
{
	OnWalkieTransmittingUI.Broadcast(bNewTransmitting);
}

void AATPlayerController::HandleNotebookUpdated()
{
	if (const AATPlayerBase* ATPlayer = BoundPawn.Get())
	{
		OnNotebookDataUI.Broadcast(ATPlayer->GetNotebookComponent());
	}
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
		InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &AATPlayerController::OnNotebookPressed);
		InputComponent->BindKey(EKeys::J, IE_Pressed, this, &AATPlayerController::OnNotebookPressed);
	}

	InputComponent->BindKey(EKeys::F, IE_Pressed, this, &AATPlayerController::OnLanternTogglePressed);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &AATPlayerController::OnChapterContinuePressed);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AATPlayerController::OnRetryDecisionPressed);
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AATPlayerController::OnCloseOverlayPressed);

#if !UE_BUILD_SHIPPING
	if (EnhancedInput && DebugSwitchRoleAction)
	{
		EnhancedInput->BindAction(DebugSwitchRoleAction, ETriggerEvent::Started, this, &AATPlayerController::OnDebugSwitchRolePressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::Q, IE_Pressed, this, &AATPlayerController::OnDebugSwitchRolePressed);
	}
#endif
}

void AATPlayerController::OnInteractPressed()
{
	if (AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
	{
		if (PlayerBase->IsHangingOnLedge())
		{
			PlayerBase->RequestReleaseLedge();
			return;
		}

		if (UATInteractionComponent* InteractionComp = PlayerBase->GetInteractionComponent())
		{
			InteractionComp->TryInteract();
		}
	}
}

void AATPlayerController::OnWalkiePressed()
{
	UE_LOG(LogApartTogether, Log, TEXT("Input: Walkie [V] Pressed (Pawn=%s)"), *GetNameSafe(GetPawn()));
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
	UE_LOG(LogApartTogether, Log, TEXT("Input: Walkie [V] Released (Pawn=%s)"), *GetNameSafe(GetPawn()));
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
	if (CinematicUIWidget)
	{
		CinematicUIWidget->ToggleNotebook();
	}
}

void AATPlayerController::OnChapterContinuePressed()
{
	if (CinematicUIWidget && CinematicUIWidget->IsChapterEndVisible())
	{
		RequestTravelToNextChapter();
	}
}

void AATPlayerController::OnRetryDecisionPressed()
{
	if (CinematicUIWidget && CinematicUIWidget->IsBadEndingVisible())
	{
		RequestRetryCh05Decision();
	}
}

void AATPlayerController::OnCloseOverlayPressed()
{
	if (CinematicUIWidget && CinematicUIWidget->IsNotebookOpen())
	{
		CinematicUIWidget->CloseNotebook();
	}
}

void AATPlayerController::OnLanternTogglePressed()
{
	if (AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
	{
		if (PlayerBase->HasNotebookAccess())
		{
			PlayerBase->ToggleLantern();
		}
	}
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

void AATPlayerController::RequestTravelToChapter2()
{
	if (IsLocalController())
	{
		Server_RequestTravelToChapter2();
	}
}

void AATPlayerController::Server_RequestTravelToChapter2_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapter2Authority();
		}
	}
}

void AATPlayerController::RequestTravelToChapter3()
{
	if (IsLocalController())
	{
		Server_RequestTravelToChapter3();
	}
}

void AATPlayerController::Server_RequestTravelToChapter3_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapter3Authority();
		}
	}
}

void AATPlayerController::RequestTravelToChapter4()
{
	if (IsLocalController())
	{
		Server_RequestTravelToChapter4();
	}
}

void AATPlayerController::Server_RequestTravelToChapter4_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapter4Authority();
		}
	}
}

void AATPlayerController::RequestTravelToChapter5()
{
	if (IsLocalController())
	{
		Server_RequestTravelToChapter5();
	}
}

void AATPlayerController::Server_RequestTravelToChapter5_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapter5Authority();
		}
	}
}

void AATPlayerController::RequestRetryCh05Decision()
{
	if (IsLocalController())
	{
		Server_RequestRetryCh05Decision();
	}
}

void AATPlayerController::Server_RequestRetryCh05Decision_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (AATGameState* ATGS = World->GetGameState<AATGameState>())
		{
			ATGS->ResetCh05DecisionAuthority();
		}
	}
}

void AATPlayerController::RequestTravelToNextChapter()
{
	if (IsLocalController())
	{
		Server_RequestTravelToNextChapter();
	}
}

void AATPlayerController::Server_RequestTravelToNextChapter_Implementation()
{
	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToNextChapterAuthority();
		}
	}
}
