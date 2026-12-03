// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATPlayerController.h"
#include "AudioDevice.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Characters/ATPlayerBase.h"
#include "Components/AudioComponent.h"
#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerState.h"
#include "Core/ATSaveGame.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/GameUserSettings.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "MyProject.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "Systems/Interaction/ATInteractionComponent.h"
#include "Systems/Notebook/ATNotebookComponent.h"
#include "Systems/WalkieTalkie/ATWalkieTalkieComponent.h"
#include "TimerManager.h"
#include "UI/ATCinematicUIWidget.h"

float AATPlayerController::GlobalMouseSensitivity = 1.0f;
float AATPlayerController::GlobalMasterVolume = 0.85f;
float AATPlayerController::GlobalMusicVolume = 0.80f;
float AATPlayerController::GlobalSFXVolume = 1.0f;
float AATPlayerController::GlobalAmbientVolume = 0.90f;
int32 AATPlayerController::GlobalGraphicsPreset = 1;
int32 AATPlayerController::GlobalDifficultyIndex = 1;
bool AATPlayerController::GlobalReduceMotion = false;
bool AATPlayerController::GlobalInvertY = false;
bool AATPlayerController::GlobalToggleWalkie = false;
bool AATPlayerController::GlobalLargeSubtitles = false;
int32 AATPlayerController::GlobalHighestUnlockedChapter = 1;
int32 AATPlayerController::GlobalLastPlayedChapter = 1;
bool AATPlayerController::bProfileLoadedFromDisk = false;
bool AATPlayerController::bMainMenuShownThisSession = false;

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

	if (!bProfileLoadedFromDisk)
	{
		LoadProfileFromDisk();
		ApplyGraphicsPreset(GlobalGraphicsPreset);
	}

	if (const UWorld* World = GetWorld())
	{
		const FString MapName = World->GetMapName();
		int32 CurrentChapter = 1;
		if (MapName.Contains(TEXT("Ch05"))) { CurrentChapter = 5; }
		else if (MapName.Contains(TEXT("Ch04"))) { CurrentChapter = 4; }
		else if (MapName.Contains(TEXT("Ch03"))) { CurrentChapter = 3; }
		else if (MapName.Contains(TEXT("Ch02"))) { CurrentChapter = 2; }
		UnlockChapterProgress(CurrentChapter, CurrentChapter);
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

	if (!IsGameplayInputBlockedByOverlay())
	{
		SetGameplayInputSuppressed(false);
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
	}
	BindActivePawnComponents(GetPawn());
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UATAudioSubsystem* AudioSub = GI->GetSubsystem<UATAudioSubsystem>())
		{
			AudioSub->ApplyMixVolumes(GlobalMusicVolume, GlobalSFXVolume, GlobalAmbientVolume);
		}
	}
	StartChapterAmbientAudio();
	ApplyMasterVolume(GlobalMasterVolume);

	if (!ShouldShowMainMenuOnStart() && PlayerCameraManager)
	{
		PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 0.55f, FLinearColor::Black, false, false);
	}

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
		CinematicUIWidget->AddToPlayerScreen(500);
		CinematicUIWidget->InitializeForController(this);
		RefreshActivePawnUI();
	}
}

void AATPlayerController::EnsureCinematicUIActive()
{
	if (!IsLocalController())
	{
		return;
	}

	if (!CinematicUIWidget || !CinematicUIWidget->IsInViewport())
	{
		if (CinematicUIWidget)
		{
			CinematicUIWidget->RemoveFromParent();
			CinematicUIWidget = nullptr;
		}
		InitializeCinematicUI();
		RefreshChapterAmbientAudio();
	}
	else
	{
		CinematicUIWidget->CheckAndBindCurrentGameState();
	}
}

void AATPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (IsLocalController())
	{
		EnsureCinematicUIActive();
		BindActivePawnComponents(InPawn);
	}
}

void AATPlayerController::AcknowledgePossession(APawn* P)
{
	Super::AcknowledgePossession(P);

	if (IsLocalController())
	{
		EnsureCinematicUIActive();
		BindActivePawnComponents(P);
	}
}

void AATPlayerController::OnRep_Pawn()
{
	Super::OnRep_Pawn();

	if (IsLocalController())
	{
		EnsureCinematicUIActive();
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

	if (EnhancedInput && LanternAction)
	{
		EnhancedInput->BindAction(LanternAction, ETriggerEvent::Started, this, &AATPlayerController::OnLanternTogglePressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::F, IE_Pressed, this, &AATPlayerController::OnLanternTogglePressed);
	}

	if (EnhancedInput && ContinueAction)
	{
		EnhancedInput->BindAction(ContinueAction, ETriggerEvent::Started, this, &AATPlayerController::OnChapterContinuePressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &AATPlayerController::OnChapterContinuePressed).bExecuteWhenPaused = true;
	}

	if (EnhancedInput && AdvanceAction)
	{
		EnhancedInput->BindAction(AdvanceAction, ETriggerEvent::Started, this, &AATPlayerController::OnSpaceBarPressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AATPlayerController::OnSpaceBarPressed).bExecuteWhenPaused = true;
	}

	if (EnhancedInput && RetryAction)
	{
		EnhancedInput->BindAction(RetryAction, ETriggerEvent::Started, this, &AATPlayerController::OnRetryDecisionPressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::R, IE_Pressed, this, &AATPlayerController::OnRetryDecisionPressed);
	}

	if (EnhancedInput && PauseAction)
	{
		EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &AATPlayerController::OnCloseOverlayPressed);
	}
	else
	{
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AATPlayerController::OnCloseOverlayPressed).bExecuteWhenPaused = true;
		InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AATPlayerController::OnCloseOverlayPressed).bExecuteWhenPaused = true;
	}

	// Complete Gamepad dual-bindings alongside KB+M
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Left, IE_Pressed, this, &AATPlayerController::OnInteractPressed);
	InputComponent->BindKey(EKeys::Gamepad_LeftShoulder, IE_Pressed, this, &AATPlayerController::OnWalkiePressed);
	InputComponent->BindKey(EKeys::Gamepad_LeftShoulder, IE_Released, this, &AATPlayerController::OnWalkieReleased);
	InputComponent->BindKey(EKeys::Gamepad_Special_Left, IE_Pressed, this, &AATPlayerController::OnNotebookPressed);
	InputComponent->BindKey(EKeys::Gamepad_DPad_Up, IE_Pressed, this, &AATPlayerController::OnLanternTogglePressed);
	InputComponent->BindKey(EKeys::Gamepad_Special_Right, IE_Pressed, this, &AATPlayerController::OnCloseOverlayPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Right, IE_Pressed, this, &AATPlayerController::OnCancelOverlayPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Bottom, IE_Pressed, this, &AATPlayerController::OnSpaceBarPressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::Gamepad_FaceButton_Top, IE_Pressed, this, &AATPlayerController::OnRetryDecisionPressed);
	InputComponent->BindKey(EKeys::Gamepad_RightShoulder, IE_Pressed, this, &AATPlayerController::OnChapterContinuePressed).bExecuteWhenPaused = true;
	InputComponent->BindKey(EKeys::LeftShift, IE_Pressed, this, &AATPlayerController::OnSprintPressed);
	InputComponent->BindKey(EKeys::LeftShift, IE_Released, this, &AATPlayerController::OnSprintReleased);
	InputComponent->BindKey(EKeys::Gamepad_LeftThumbstick, IE_Pressed, this, &AATPlayerController::OnSprintPressed);
	InputComponent->BindKey(EKeys::Gamepad_LeftThumbstick, IE_Released, this, &AATPlayerController::OnSprintReleased);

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
	if (IsGameplayInputBlockedByOverlay())
	{
		return;
	}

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
	if (IsGameplayInputBlockedByOverlay())
	{
		return;
	}

	UE_LOG(LogApartTogether, Log, TEXT("Input: Walkie [V] Pressed (Pawn=%s)"), *GetNameSafe(GetPawn()));
	if (const AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
	{
		if (UATWalkieTalkieComponent* WalkieComp = PlayerBase->GetWalkieTalkieComponent())
		{
			if (GlobalToggleWalkie)
			{
				if (WalkieComp->IsTransmitting())
				{
					WalkieComp->StopTransmit();
				}
				else
				{
					WalkieComp->StartTransmit();
				}
			}
			else
			{
				WalkieComp->StartTransmit();
			}
		}
	}
}

void AATPlayerController::OnWalkieReleased()
{
	if (GlobalToggleWalkie)
	{
		return;
	}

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
	if (CinematicUIWidget)
	{
		const bool bOtherModalOpen =
			CinematicUIWidget->IsMainMenuVisible() ||
			CinematicUIWidget->IsPauseMenuVisible() ||
			CinematicUIWidget->IsSettingsOpen() ||
			CinematicUIWidget->IsChapterEndVisible() ||
			CinematicUIWidget->IsBadEndingVisible() ||
			CinematicUIWidget->IsCreditsVisible();
		if (bOtherModalOpen && !CinematicUIWidget->IsNotebookOpen())
		{
			return;
		}
	}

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

void AATPlayerController::OnSpaceBarPressed()
{
	if (CinematicUIWidget && CinematicUIWidget->IsChapterEndVisible())
	{
		CinematicUIWidget->AdvanceInterludeBeat();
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
	if (!CinematicUIWidget)
	{
		return;
	}

	if (CinematicUIWidget->IsNotebookOpen())
	{
		CinematicUIWidget->CloseNotebook();
		return;
	}

	if (CinematicUIWidget->IsSettingsOpen())
	{
		CinematicUIWidget->CloseSettingsPanel();
		return;
	}

	if (CinematicUIWidget->IsCreditsVisible())
	{
		ReturnToMainMenu();
		return;
	}

	if (!CinematicUIWidget->IsMainMenuVisible() &&
		!CinematicUIWidget->IsChapterEndVisible() &&
		!CinematicUIWidget->IsBadEndingVisible())
	{
		CinematicUIWidget->TogglePauseMenu();
	}
}

void AATPlayerController::OnCancelOverlayPressed()
{
	if (!CinematicUIWidget)
	{
		return;
	}

	if (CinematicUIWidget->IsSettingsOpen())
	{
		CinematicUIWidget->CloseSettingsPanel();
		return;
	}

	if (CinematicUIWidget->IsNotebookOpen())
	{
		CinematicUIWidget->CloseNotebook();
		return;
	}

	if (CinematicUIWidget->IsPauseMenuVisible())
	{
		CinematicUIWidget->ClosePauseMenu();
		return;
	}

	if (CinematicUIWidget->IsCreditsVisible())
	{
		ReturnToMainMenu();
	}
}

void AATPlayerController::OnLanternTogglePressed()
{
	if (IsGameplayInputBlockedByOverlay())
	{
		return;
	}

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

void AATPlayerController::OnSprintPressed()
{
	if (IsGameplayInputBlockedByOverlay())
	{
		return;
	}
	if (AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
	{
		PlayerBase->SetSprinting(true);
	}
}

void AATPlayerController::OnSprintReleased()
{
	if (AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
	{
		PlayerBase->SetSprinting(false);
	}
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
	if (IsLocalController() && IsHostAuthorizedController())
	{
		Server_RequestTravelToChapter2();
	}
}

void AATPlayerController::Server_RequestTravelToChapter2_Implementation()
{
	if (!IsHostAuthorizedController())
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestTravelToChapter2 rejected: non-host controller %s."), *GetNameSafe(this));
		return;
	}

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
	if (IsLocalController() && IsHostAuthorizedController())
	{
		Server_RequestTravelToChapter3();
	}
}

void AATPlayerController::Server_RequestTravelToChapter3_Implementation()
{
	if (!IsHostAuthorizedController())
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestTravelToChapter3 rejected: non-host controller %s."), *GetNameSafe(this));
		return;
	}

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
	if (IsLocalController() && IsHostAuthorizedController())
	{
		Server_RequestTravelToChapter4();
	}
}

void AATPlayerController::Server_RequestTravelToChapter4_Implementation()
{
	if (!IsHostAuthorizedController())
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestTravelToChapter4 rejected: non-host controller %s."), *GetNameSafe(this));
		return;
	}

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
	if (IsLocalController() && IsHostAuthorizedController())
	{
		Server_RequestTravelToChapter5();
	}
}

void AATPlayerController::Server_RequestTravelToChapter5_Implementation()
{
	if (!IsHostAuthorizedController())
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestTravelToChapter5 rejected: non-host controller %s."), *GetNameSafe(this));
		return;
	}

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
			if (ATGS->GetChapter5Stage() == EATChapter5Stage::BadEndingLocked)
			{
				ATGS->ResetCh05DecisionAuthority();
			}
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
	UWorld* World = GetWorld();
	AATGameState* ATGS = World ? World->GetGameState<AATGameState>() : nullptr;
	AATGameMode* ATGM = World ? World->GetAuthGameMode<AATGameMode>() : nullptr;
	if (!ATGS || !ATGM)
	{
		return;
	}

	const bool bAnyChapterComplete =
		(ATGS->GetChapter1Stage() == EATChapter1Stage::Chapter1Complete) ||
		(ATGS->GetChapter2Stage() == EATChapter2Stage::Chapter2Complete) ||
		(ATGS->GetChapter3Stage() == EATChapter3Stage::Chapter3Complete) ||
		(ATGS->GetChapter4Stage() == EATChapter4Stage::Chapter4Complete);
	if (!bAnyChapterComplete)
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestTravelToNextChapter rejected: no chapter complete stage active (%s)."), *GetNameSafe(this));
		return;
	}

	const int32 RequiredCount = ATGS->GetInterludeRequiredCount();
	if (RequiredCount <= 1)
	{
		if (!IsHostAuthorizedController())
		{
			UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestTravelToNextChapter rejected in solo: non-host controller %s."), *GetNameSafe(this));
			return;
		}
		ATGM->TravelToNextChapterAuthority();
		return;
	}

	EATPlayerRole CallerRole = EATPlayerRole::None;
	if (const AATPlayerState* ATPS = GetPlayerState<AATPlayerState>())
	{
		CallerRole = ATPS->GetPlayerRole();
	}
	if (CallerRole == EATPlayerRole::None)
	{
		if (const AATPlayerBase* ATPlayer = GetPawn<AATPlayerBase>())
		{
			CallerRole = ATPlayer->GetPlayerRole();
		}
	}

	if (CallerRole != EATPlayerRole::Eiren && CallerRole != EATPlayerRole::Kael)
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestTravelToNextChapter rejected: controller %s has no valid role."), *GetNameSafe(this));
		return;
	}

	ATGS->SetInterludeReadyAuthority(CallerRole, true);
	if (ATGS->GetInterludeReadyCount() >= RequiredCount)
	{
		ATGM->TravelToNextChapterAuthority();
	}
}

void AATPlayerController::Client_PlayCameraFade_Implementation(float FromAlpha, float ToAlpha, float Duration, FLinearColor Color, bool bHoldWhenFinished)
{
	if (PlayerCameraManager)
	{
		PlayerCameraManager->StartCameraFade(FromAlpha, ToAlpha, Duration, Color, false, bHoldWhenFinished);
	}
}

void AATPlayerController::Server_RequestRestartCurrentChapter_Implementation(int32 ChapterIndex)
{
	if (!IsHostAuthorizedController())
	{
		UE_LOG(LogApartTogether, Warning, TEXT("Server_RequestRestartCurrentChapter rejected: non-host controller %s."), *GetNameSafe(this));
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapterByIndexAuthority(ChapterIndex);
		}
	}
}

bool AATPlayerController::ShouldShowMainMenuOnStart() const
{
	if (bMainMenuShownThisSession)
	{
		return false;
	}

	const UWorld* World = GetWorld();
	const FString MapName = World ? World->GetMapName() : FString();
	return MapName.Contains(TEXT("Ch01"));
}

void AATPlayerController::PlayUISound(const TCHAR* AssetPath, float Volume, float Pitch)
{
	if (!IsLocalController() || !AssetPath)
	{
		return;
	}

	UATAudioSubsystem::PlayUISFX(this, AssetPath, Volume, Pitch);
}

void AATPlayerController::PlayRumble(float Intensity, float Duration)
{
	if (!IsLocalController() || GlobalReduceMotion || Intensity <= KINDA_SMALL_NUMBER || Duration <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	const float ClampedIntensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
	PlayDynamicForceFeedback(ClampedIntensity, Duration, true, true, true, true);
}

void AATPlayerController::StartChapterAmbientAudio()
{
	if (!IsLocalController())
	{
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UATAudioSubsystem* AudioSub = GI->GetSubsystem<UATAudioSubsystem>())
		{
			AudioSub->SyncChapterAudioForWorld(GetWorld());
		}
	}
}

void AATPlayerController::RefreshChapterAmbientAudio()
{
	StartChapterAmbientAudio();
}

void AATPlayerController::LoadProfileFromDisk()
{
	bProfileLoadedFromDisk = true;
	if (const UATSaveGame* Profile = UATSaveGame::LoadOrCreate())
	{
		GlobalMouseSensitivity = FMath::Clamp(Profile->MouseSensitivity, 0.3f, 2.5f);
		GlobalMasterVolume = FMath::Clamp(Profile->MasterVolume, 0.0f, 1.0f);
		GlobalMusicVolume = FMath::Clamp(Profile->MusicVolume, 0.0f, 1.0f);
		GlobalSFXVolume = FMath::Clamp(Profile->SFXVolume, 0.0f, 1.0f);
		GlobalAmbientVolume = FMath::Clamp(Profile->AmbientVolume, 0.0f, 1.0f);
		GlobalGraphicsPreset = FMath::Clamp(Profile->GraphicsPreset, 0, 2);
		GlobalDifficultyIndex = FMath::Clamp(Profile->DifficultyIndex, 0, 2);
		GlobalReduceMotion = Profile->bReduceMotion;
		GlobalInvertY = Profile->bInvertY;
		GlobalToggleWalkie = Profile->bToggleWalkie;
		GlobalLargeSubtitles = Profile->bLargeSubtitles;
		GlobalHighestUnlockedChapter = FMath::Clamp(Profile->HighestUnlockedChapter, 1, 5);
		GlobalLastPlayedChapter = FMath::Clamp(Profile->LastPlayedChapter, 1, 5);
	}
}

void AATPlayerController::SaveProfileToDisk()
{
	if (!IsLocalController())
	{
		return;
	}

	if (UATSaveGame* Profile = UATSaveGame::LoadOrCreate())
	{
		Profile->MouseSensitivity = GlobalMouseSensitivity;
		Profile->MasterVolume = GlobalMasterVolume;
		Profile->MusicVolume = GlobalMusicVolume;
		Profile->SFXVolume = GlobalSFXVolume;
		Profile->AmbientVolume = GlobalAmbientVolume;
		Profile->GraphicsPreset = GlobalGraphicsPreset;
		Profile->DifficultyIndex = GlobalDifficultyIndex;
		Profile->bReduceMotion = GlobalReduceMotion;
		Profile->bInvertY = GlobalInvertY;
		Profile->bToggleWalkie = GlobalToggleWalkie;
		Profile->bLargeSubtitles = GlobalLargeSubtitles;
		Profile->HighestUnlockedChapter = FMath::Max(Profile->HighestUnlockedChapter, GlobalHighestUnlockedChapter);
		Profile->LastPlayedChapter = GlobalLastPlayedChapter;
		UATSaveGame::SaveProfile(Profile);
	}
}

void AATPlayerController::UnlockChapterProgress(int32 UnlockedChapterIndex, int32 CurrentChapterIndex)
{
	if (!IsLocalController())
	{
		return;
	}

	const int32 ClampedUnlocked = FMath::Clamp(UnlockedChapterIndex, 1, 5);
	const int32 ClampedCurrent = (CurrentChapterIndex >= 1 && CurrentChapterIndex <= 5) ? CurrentChapterIndex : GlobalLastPlayedChapter;
	const bool bChanged = (ClampedUnlocked > GlobalHighestUnlockedChapter) || (ClampedCurrent != GlobalLastPlayedChapter);
	GlobalHighestUnlockedChapter = FMath::Max(GlobalHighestUnlockedChapter, ClampedUnlocked);
	GlobalLastPlayedChapter = FMath::Clamp(ClampedCurrent, 1, 5);
	if (bChanged)
	{
		SaveProfileToDisk();
	}
}

void AATPlayerController::SaveNotebookEntriesToProfile(const TArray<FATNotebookEntry>& Entries)
{
	if (!IsLocalController() || Entries.IsEmpty())
	{
		return;
	}

	if (UATSaveGame* Profile = UATSaveGame::LoadOrCreate())
	{
		const int32 BeforeCount = Profile->SavedNotebookEntries.Num();
		Profile->MergeNotebookEntries(Entries);
		if (Profile->SavedNotebookEntries.Num() != BeforeCount)
		{
			UATSaveGame::SaveProfile(Profile);
		}
	}
}

TArray<FATNotebookEntry> AATPlayerController::LoadNotebookEntriesFromProfile() const
{
	if (const UATSaveGame* Profile = UATSaveGame::LoadOrCreate())
	{
		return Profile->SavedNotebookEntries;
	}
	return TArray<FATNotebookEntry>();
}

void AATPlayerController::ApplyMouseSensitivity(float NewSensitivity)
{
	GlobalMouseSensitivity = FMath::Clamp(NewSensitivity, 0.3f, 2.5f);
	SaveProfileToDisk();
}

void AATPlayerController::ApplyMasterVolume(float NewVolume)
{
	GlobalMasterVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	if (UWorld* World = GetWorld())
	{
		if (FAudioDevice* AudioDev = World->GetAudioDeviceRaw())
		{
			AudioDev->SetTransientPrimaryVolume(GlobalMasterVolume);
		}
	}
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UATAudioSubsystem* AudioSub = GI->GetSubsystem<UATAudioSubsystem>())
		{
			AudioSub->ApplyMixVolumes(GlobalMusicVolume, GlobalSFXVolume, GlobalAmbientVolume);
		}
	}
	SaveProfileToDisk();
}

void AATPlayerController::ApplyMusicVolume(float NewVolume)
{
	GlobalMusicVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UATAudioSubsystem* AudioSub = GI->GetSubsystem<UATAudioSubsystem>())
		{
			AudioSub->ApplyMixVolumes(GlobalMusicVolume, GlobalSFXVolume, GlobalAmbientVolume);
		}
	}
	SaveProfileToDisk();
}

void AATPlayerController::ApplySFXVolume(float NewVolume)
{
	GlobalSFXVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UATAudioSubsystem* AudioSub = GI->GetSubsystem<UATAudioSubsystem>())
		{
			AudioSub->ApplyMixVolumes(GlobalMusicVolume, GlobalSFXVolume, GlobalAmbientVolume);
		}
	}
	SaveProfileToDisk();
}

void AATPlayerController::ApplyAmbientVolume(float NewVolume)
{
	GlobalAmbientVolume = FMath::Clamp(NewVolume, 0.0f, 1.0f);
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UATAudioSubsystem* AudioSub = GI->GetSubsystem<UATAudioSubsystem>())
		{
			AudioSub->ApplyMixVolumes(GlobalMusicVolume, GlobalSFXVolume, GlobalAmbientVolume);
		}
	}
	SaveProfileToDisk();
}

EATDifficulty AATPlayerController::GetGlobalDifficulty()
{
	switch (GlobalDifficultyIndex)
	{
	case 0: return EATDifficulty::Easy;
	case 2: return EATDifficulty::Hard;
	default: return EATDifficulty::Normal;
	}
}

void AATPlayerController::ApplyDifficulty(int32 DifficultyIndex)
{
	GlobalDifficultyIndex = FMath::Clamp(DifficultyIndex, 0, 2);
	if (HasAuthority())
	{
		if (UWorld* World = GetWorld())
		{
			if (AATGameState* ATGS = World->GetGameState<AATGameState>())
			{
				ATGS->SetDifficultyAuthority(GetGlobalDifficulty());
			}
		}
	}
	SaveProfileToDisk();
}

void AATPlayerController::UnlockAchievementInProfile(FName AchievementId)
{
	if (!IsLocalController() || AchievementId.IsNone())
	{
		return;
	}

	if (UATSaveGame* Profile = UATSaveGame::LoadOrCreate())
	{
		if (Profile->UnlockAchievement(AchievementId))
		{
			UATSaveGame::SaveProfile(Profile);
		}
	}
}

void AATPlayerController::ApplyReduceMotion(bool bEnable)
{
	GlobalReduceMotion = bEnable;
	SaveProfileToDisk();
}

void AATPlayerController::ApplyInvertY(bool bEnable)
{
	GlobalInvertY = bEnable;
	SaveProfileToDisk();
}

void AATPlayerController::ApplyToggleWalkie(bool bEnable)
{
	GlobalToggleWalkie = bEnable;
	SaveProfileToDisk();
}

void AATPlayerController::ApplyLargeSubtitles(bool bEnable)
{
	GlobalLargeSubtitles = bEnable;
	if (CinematicUIWidget)
	{
		CinematicUIWidget->RefreshSubtitleStyle();
	}
	SaveProfileToDisk();
}

void AATPlayerController::ShowLocalAudioCueSubtitle(const FText& SpeakerName, const FText& CueSubtitle, float Duration)
{
	if (IsLocalController() && CinematicUIWidget && !CueSubtitle.IsEmpty())
	{
		CinematicUIWidget->PushLocalDialogueSubtitle(SpeakerName, CueSubtitle, Duration);
	}
}

void AATPlayerController::ApplyGraphicsPreset(int32 PresetIndex)
{
	const bool bPresetChanged = (GlobalGraphicsPreset != FMath::Clamp(PresetIndex, 0, 2));
	GlobalGraphicsPreset = FMath::Clamp(PresetIndex, 0, 2);
	if (UGameUserSettings* UserSettings = UGameUserSettings::GetGameUserSettings())
	{
		const int32 ScalabilityLevel = (GlobalGraphicsPreset == 0) ? 0 : (GlobalGraphicsPreset == 1 ? 1 : 2);
		UserSettings->SetOverallScalabilityLevel(ScalabilityLevel);
		UserSettings->ApplySettings(false);
	}

	const TCHAR* ScreenPctCmd = (GlobalGraphicsPreset == 0)
		? TEXT("r.ScreenPercentage 70")
		: (GlobalGraphicsPreset == 1 ? TEXT("r.ScreenPercentage 80") : TEXT("r.ScreenPercentage 95"));
	ConsoleCommand(ScreenPctCmd, false);

	if (bPresetChanged)
	{
		SaveProfileToDisk();
	}
}

void AATPlayerController::HostCoopSession()
{
	bMainMenuShownThisSession = true;
	SetGameplayPaused(false);
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/ApartTogether/Levels/Ch01_Awakening/Lvl_Ch01_Awakening")), true, TEXT("listen"));
}

void AATPlayerController::JoinCoopSession(const FString& IPAddress)
{
	const FString CleanIP = IPAddress.TrimStartAndEnd();
	if (CleanIP.IsEmpty())
	{
		return;
	}

	bMainMenuShownThisSession = true;
	SetGameplayPaused(false);
	ClientTravel(CleanIP, TRAVEL_Absolute);
}

void AATPlayerController::TravelToChapterByIndex(int32 ChapterIndex)
{
	bMainMenuShownThisSession = true;
	SetGameplayPaused(false);
	UnlockChapterProgress(ChapterIndex, ChapterIndex);

	switch (ChapterIndex)
	{
	case 2: RequestTravelToChapter2(); break;
	case 3: RequestTravelToChapter3(); break;
	case 4: RequestTravelToChapter4(); break;
	case 5: RequestTravelToChapter5(); break;
	default:
		UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/ApartTogether/Levels/Ch01_Awakening/Lvl_Ch01_Awakening")), true, TEXT("listen"));
		break;
	}
}

void AATPlayerController::RestartCurrentChapter()
{
	if (!IsHostAuthorizedController())
	{
		UE_LOG(LogApartTogether, Warning, TEXT("RestartCurrentChapter ignored on non-host client."));
		return;
	}

	bMainMenuShownThisSession = true;
	SetGameplayPaused(false);
	int32 ChapterIndex = 1;
	if (const UWorld* World = GetWorld())
	{
		const FString CurrentMap = World->GetMapName();
		if (CurrentMap.Contains(TEXT("Ch02")))      { ChapterIndex = 2; }
		else if (CurrentMap.Contains(TEXT("Ch03"))) { ChapterIndex = 3; }
		else if (CurrentMap.Contains(TEXT("Ch04"))) { ChapterIndex = 4; }
		else if (CurrentMap.Contains(TEXT("Ch05"))) { ChapterIndex = 5; }
	}
	Server_RequestRestartCurrentChapter(ChapterIndex);
}

void AATPlayerController::ReturnToMainMenu()
{
	bMainMenuShownThisSession = false;
	SetGameplayPaused(false);
	SetGameplayInputSuppressed(false);
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/ApartTogether/Levels/Ch01_Awakening/Lvl_Ch01_Awakening")), true, TEXT(""));
}

void AATPlayerController::QuitGameRequested()
{
	SetGameplayPaused(false);
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

bool AATPlayerController::IsGameplayInputBlockedByOverlay() const
{
	if (bGameplayInputSuppressed)
	{
		return true;
	}

	if (!CinematicUIWidget)
	{
		return false;
	}

	return CinematicUIWidget->IsMainMenuVisible() ||
		CinematicUIWidget->IsPauseMenuVisible() ||
		CinematicUIWidget->IsSettingsOpen() ||
		CinematicUIWidget->IsNotebookOpen() ||
		CinematicUIWidget->IsChapterEndVisible() ||
		CinematicUIWidget->IsBadEndingVisible() ||
		CinematicUIWidget->IsCreditsVisible();
}

void AATPlayerController::SetGameplayInputSuppressed(bool bSuppress)
{
	if (!IsLocalController() || bGameplayInputSuppressed == bSuppress)
	{
		return;
	}

	bGameplayInputSuppressed = bSuppress;
	if (bSuppress)
	{
		SetIgnoreMoveInput(true);
		SetIgnoreLookInput(true);
	}
	else
	{
		ResetIgnoreMoveInput();
		ResetIgnoreLookInput();
	}

	if (bSuppress)
	{
		if (AATPlayerBase* PlayerBase = GetPawn<AATPlayerBase>())
		{
			PlayerBase->SetSprinting(false);
			if (UATWalkieTalkieComponent* WalkieComp = PlayerBase->GetWalkieTalkieComponent())
			{
				if (WalkieComp->IsTransmitting())
				{
					WalkieComp->StopTransmit();
				}
			}
		}
	}
}

void AATPlayerController::SetGameplayPaused(bool bPause)
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UATAudioSubsystem* AudioSub = GI->GetSubsystem<UATAudioSubsystem>())
		{
			AudioSub->SetPausedDucking(bPause);
		}
	}

	if (const UWorld* World = GetWorld())
	{
		if (World->GetNetMode() == NM_Standalone)
		{
			SetPause(bPause);
		}
	}
}
