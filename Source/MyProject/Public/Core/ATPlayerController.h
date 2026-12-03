// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/ATTypes.h"
#include "ATPlayerController.generated.h"

class AActor;
class AATPlayerBase;
class UATCinematicUIWidget;
class UATNotebookComponent;
class UAudioComponent;
class UInputAction;
class UInputMappingContext;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNotebookToggleRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnATActiveRoleChanged, EATPlayerRole, NewRole);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnATWalkieTransmittingUI, bool, bIsTransmitting);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnATFocusedPromptUI, AActor*, FocusedActor, const FText&, PromptText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnATNotebookDataUI, UATNotebookComponent*, NotebookComp);

UCLASS()
class MYPROJECT_API AATPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AATPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void AcknowledgePossession(APawn* P) override;
	virtual void OnRep_Pawn() override;

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|UI")
	void RefreshActivePawnUI();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToChapter2();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToChapter3();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToChapter4();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToChapter5();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Ch05")
	void RequestRetryCh05Decision();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToNextChapter();

	UFUNCTION(Client, Reliable)
	void Client_PlayCameraFade(float FromAlpha, float ToAlpha, float Duration, FLinearColor Color, bool bHoldWhenFinished);

	// Runtime Settings, Menu Actions & Audio Helpers
	static float GetGlobalMouseSensitivity() { return GlobalMouseSensitivity; }
	static float GetGlobalMasterVolume() { return GlobalMasterVolume; }
	static float GetGlobalMusicVolume() { return GlobalMusicVolume; }
	static float GetGlobalSFXVolume() { return GlobalSFXVolume; }
	static float GetGlobalAmbientVolume() { return GlobalAmbientVolume; }
	static int32 GetGlobalGraphicsPreset() { return GlobalGraphicsPreset; }
	static int32 GetGlobalDifficultyIndex() { return GlobalDifficultyIndex; }
	static EATDifficulty GetGlobalDifficulty();
	static bool GetGlobalReduceMotion() { return GlobalReduceMotion; }
	static bool GetGlobalInvertY() { return GlobalInvertY; }
	static bool GetGlobalToggleWalkie() { return GlobalToggleWalkie; }
	static bool GetGlobalLargeSubtitles() { return GlobalLargeSubtitles; }
	static int32 GetGlobalHighestUnlockedChapter() { return GlobalHighestUnlockedChapter; }
	static int32 GetGlobalLastPlayedChapter() { return GlobalLastPlayedChapter; }
	static void MarkMainMenuDismissed() { bMainMenuShownThisSession = true; }
	bool ShouldShowMainMenuOnStart() const;

	void LoadProfileFromDisk();
	void SaveProfileToDisk();
	void UnlockChapterProgress(int32 UnlockedChapterIndex, int32 CurrentChapterIndex = 0);
	void SaveNotebookEntriesToProfile(const TArray<FATNotebookEntry>& Entries);
	TArray<FATNotebookEntry> LoadNotebookEntriesFromProfile() const;

	void ApplyMouseSensitivity(float NewSensitivity);
	void ApplyMasterVolume(float NewVolume);
	void ApplyMusicVolume(float NewVolume);
	void ApplySFXVolume(float NewVolume);
	void ApplyAmbientVolume(float NewVolume);
	void ApplyGraphicsPreset(int32 PresetIndex);
	void ApplyDifficulty(int32 DifficultyIndex);
	void UnlockAchievementInProfile(FName AchievementId);
	void ApplyReduceMotion(bool bEnable);
	void ApplyInvertY(bool bEnable);
	void ApplyToggleWalkie(bool bEnable);
	void ApplyLargeSubtitles(bool bEnable);
	void ShowLocalAudioCueSubtitle(const FText& SpeakerName, const FText& CueSubtitle, float Duration = 3.2f);
	void HostCoopSession();
	void JoinCoopSession(const FString& IPAddress);
	void TravelToChapterByIndex(int32 ChapterIndex);
	void RestartCurrentChapter();
	void ReturnToMainMenu();
	void QuitGameRequested();
	void SetGameplayPaused(bool bPause);
	void SetGameplayInputSuppressed(bool bSuppress);
	bool IsGameplayInputBlockedByOverlay() const;
	bool IsHostAuthorizedController() const { return HasAuthority() && IsLocalController(); }
	void PlayUISound(const TCHAR* AssetPath, float Volume = 0.50f, float Pitch = 1.0f);
	void PlayRumble(float Intensity, float Duration = 0.12f);
	void RefreshChapterAmbientAudio();

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnNotebookToggleRequested OnNotebookToggleRequested;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnATActiveRoleChanged OnActiveRoleChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnATWalkieTransmittingUI OnWalkieTransmittingUI;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnATFocusedPromptUI OnFocusedPromptUI;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnATNotebookDataUI OnNotebookDataUI;

protected:
	void OnInteractPressed();
	void OnWalkiePressed();
	void OnWalkieReleased();
	void OnNotebookPressed();
	void OnLanternTogglePressed();
	void OnDebugSwitchRolePressed();
	void OnSprintPressed();
	void OnSprintReleased();
	void OnChapterContinuePressed();
	void OnSpaceBarPressed();
	void OnRetryDecisionPressed();
	void OnCloseOverlayPressed();
	void OnCancelOverlayPressed();

	void StartChapterAmbientAudio();

	void InitializeCinematicUI();
	void EnsureCinematicUIActive();
	void BindActivePawnComponents(APawn* NewPawn);
	void UnbindActivePawnComponents();

	UFUNCTION()
	void HandleFocusedInteractableChanged(AActor* FocusedActor, const FText& PromptText);

	UFUNCTION()
	void HandleWalkieTransmittingChanged(bool bNewTransmitting);

	UFUNCTION()
	void HandleNotebookUpdated();

	UFUNCTION(Server, Reliable)
	void Server_DebugSwitchRole();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToChapter2();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToChapter3();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToChapter4();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToChapter5();

	UFUNCTION(Server, Reliable)
	void Server_RequestRetryCh05Decision();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToNextChapter();

	UFUNCTION(Server, Reliable)
	void Server_RequestRestartCurrentChapter(int32 ChapterIndex);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> WalkieAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> NotebookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> DebugSwitchRoleAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> LanternAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> ContinueAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> AdvanceAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> RetryAction;

private:
	static float GlobalMouseSensitivity;
	static float GlobalMasterVolume;
	static float GlobalMusicVolume;
	static float GlobalSFXVolume;
	static float GlobalAmbientVolume;
	static int32 GlobalGraphicsPreset;
	static int32 GlobalDifficultyIndex;
	static bool GlobalReduceMotion;
	static bool GlobalInvertY;
	static bool GlobalToggleWalkie;
	static bool GlobalLargeSubtitles;
	static int32 GlobalHighestUnlockedChapter;
	static int32 GlobalLastPlayedChapter;
	static bool bProfileLoadedFromDisk;
	static bool bMainMenuShownThisSession;

	bool bInputContextsInitialized = false;
	bool bGameplayInputSuppressed = false;
	TWeakObjectPtr<AATPlayerBase> BoundPawn;
	FTimerHandle InitUITimerHandle;

	UPROPERTY(Transient)
	TObjectPtr<UATCinematicUIWidget> CinematicUIWidget;
};
