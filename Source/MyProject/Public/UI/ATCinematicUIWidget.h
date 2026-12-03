// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/ATTypes.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "ATCinematicUIWidget.generated.h"

class AActor;
class AATGameState;
class AATPlayerController;
class SBorder;
class SBox;
class SButton;
class SEditableTextBox;
class SImage;
class SOverlay;
class SProgressBar;
class SScrollBox;
class STextBlock;
class UATNotebookComponent;
class UTexture2D;

struct FATCinematicBeat
{
	FString SceneTag;
	FString Heading;
	FString Narration;
	FVector2D PanStart = FVector2D::ZeroVector;
	FVector2D PanEnd = FVector2D::ZeroVector;
	float ZoomStart = 1.03f;
	float ZoomEnd = 1.13f;
	float Duration = 4.2f;
};

struct FATQueuedSubtitle
{
	FText SpeakerName;
	FText DialogueLine;
	float Duration = 4.0f;
};

/**
 * PC-grade atmospheric steampunk-archaeological HUD, subtitle, journal, and chapter-end overlay
 * built directly in C++ Slate to replace prototype mobile-style UMG screens.
 */
UCLASS()
class MYPROJECT_API UATCinematicUIWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UATCinematicUIWidget(const FObjectInitializer& ObjectInitializer);

	void InitializeForController(AATPlayerController* InController);

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|UI")
	void ToggleNotebook();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|UI")
	void CloseNotebook();

	void TogglePauseMenu();
	void ClosePauseMenu();
	void OpenMainMenu();
	void DismissMainMenu();
	void OpenSettingsPanel(bool bFromMainMenu);
	void CloseSettingsPanel();
	void AdvanceInterludeBeat();
	void RefreshSettingsDisplay();
	void RefreshSubtitleStyle();
	void PushLocalDialogueSubtitle(const FText& SpeakerName, const FText& DialogueLine, float Duration);
	void CheckAndBindCurrentGameState();

	bool IsNotebookOpen() const { return bNotebookOpen; }
	bool IsChapterEndVisible() const { return bChapterEndVisible; }
	bool IsBadEndingVisible() const { return bBadEndingVisible; }
	bool IsCreditsVisible() const { return bCreditsVisible; }
	bool IsMainMenuVisible() const { return bMainMenuVisible; }
	bool IsPauseMenuVisible() const { return bPauseMenuVisible; }
	bool IsSettingsOpen() const { return bSettingsPanelVisible; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	void InitBrushesAndStyles();
	void LoadUITexturesIfNeeded();
	void TryBindGameState();
	void DetectCurrentChapterIntro();
	void UpdateInputModeForOverlays();
	void PurgeLegacyPrototypeWidgets();

	void RefreshRoleMedallion();
	void RefreshInteractPrompt();
	void RefreshNotebookEntriesUI();
	void SelectNotebookEntry(int32 Index);

	void ShowChapterEndScreen(int32 CompletedChapterIndex);
	void ShowBadEndingScreen(EATCh05EndingType EndingType);
	void ShowFinaleCreditsScreen();
	void ApplyCurrentBeatVisuals();
	void RefreshInterludeReadyUI();

	FReply HandleContinueChapterClicked();
	FReply HandleNextBeatClicked();
	FReply HandleRetryDecisionClicked();
	FReply HandleCloseNotebookClicked();
	FReply HandleShareEntryClicked();

	// Main Menu & Pause Menu handlers
	FReply HandleStartSoloClicked();
	FReply HandleOpenCoopClicked();
	FReply HandleOpenChaptersClicked();
	FReply HandleBackToMainNavClicked();
	FReply HandleHostCoopClicked();
	FReply HandleJoinCoopClicked();
	FReply HandleChapterSelectClicked(int32 ChapterIndex);
	FReply HandleOpenSettingsFromMainClicked();
	FReply HandleOpenSettingsFromPauseClicked();
	FReply HandleCloseSettingsClicked();
	FReply HandleResumeClicked();
	FReply HandleRestartChapterClicked();
	FReply HandleReturnToMainMenuClicked();
	FReply HandleQuitClicked();
	FReply HandleAdjustSensitivityClicked(float Delta);
	FReply HandleAdjustVolumeClicked(float Delta);
	FReply HandleAdjustMusicVolumeClicked(float Delta);
	FReply HandleAdjustSFXVolumeClicked(float Delta);
	FReply HandleAdjustAmbientVolumeClicked(float Delta);
	FReply HandleSelectGraphicsPresetClicked(int32 PresetIndex);
	FReply HandleSelectDifficultyClicked(int32 DifficultyIndex);
	FReply HandleToggleReduceMotionClicked();
	FReply HandleToggleInvertYClicked();
	FReply HandleToggleWalkieModeClicked();
	FReply HandleToggleLargeSubtitlesClicked();

	void HandleNetworkErrorMessage(const FText& ErrorMsg);
	void RefreshChapterSelectLabels();
	void DisplayDialogueImmediate(const FText& SpeakerName, const FText& DialogueLine, float Duration);

	UFUNCTION()
	void HandleActiveRoleChanged(EATPlayerRole NewRole);

	UFUNCTION()
	void HandleWalkieTransmitting(bool bIsTransmitting);

	UFUNCTION()
	void HandleFocusedPrompt(AActor* FocusedActor, const FText& PromptText);

	UFUNCTION()
	void HandleNotebookData(UATNotebookComponent* NotebookComp);

	UFUNCTION()
	void HandleDialogueBroadcast(const FText& SpeakerName, const FText& DialogueLine, float Duration);

	UFUNCTION()
	void HandleRadioSignalBroadcast(const FATWalkieSignal& Signal);

	UFUNCTION()
	void HandleChapter1StageChanged(EATChapter1Stage NewStage);

	UFUNCTION()
	void HandleChapter2StageChanged(EATChapter2Stage NewStage);

	UFUNCTION()
	void HandleChapter3StageChanged(EATChapter3Stage NewStage);

	UFUNCTION()
	void HandleChapter4StageChanged(EATChapter4Stage NewStage);

	UFUNCTION()
	void HandleChapter5StageChanged(EATChapter5Stage NewStage);

	UFUNCTION()
	void HandleCh05FinaleCreditsReady();

	UFUNCTION()
	void HandleInterludeReadyChanged(int32 ReadyCount, int32 RequiredCount);

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> EirenPortraitTex;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> KaelPortraitTex;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CineCh01Tex;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CineCh02Tex;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CineCh03Tex;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CineCh04Tex;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CineCh05Tex;

	UPROPERTY(Transient)
	TWeakObjectPtr<AATPlayerController> OwningATController;

	UPROPERTY(Transient)
	TWeakObjectPtr<UATNotebookComponent> CachedNotebookComp;

private:
	// Member Slate brushes & styles (must outlive widget rendering; stored as FSlateBrush so UHT vtable helper ctor can default-construct)
	FSlateBrush ObsidianCardBrush;
	FSlateBrush SubtitlePanelBrush;
	FSlateBrush KeycapBadgeBrush;
	FSlateBrush LeatherCoverBrush;
	FSlateBrush ParchmentPageBrush;
	FSlateBrush PortraitFrameBrush;
	FSlateBrush TensionTrackBrush;
	FSlateBrush TensionFillBrush;
	FSlateBrush EntrySelectedBrush;

	FSlateBrush BrassHairlineBrush;
	FSlateBrush SpeakerAccentBrush;
	FSlateBrush ReticleDotBrush;
	FSlateBrush CurtainBrush;
	FSlateBrush LetterboxBrush;
	FSlateBrush DimScrimBrush;
	FSlateBrush PageSpineBrush;

	FSlateBrush EirenPortraitBrush;
	FSlateBrush KaelPortraitBrush;
	FSlateBrush ActiveRolePortraitBrush;
	FSlateBrush ActiveSpeakerPortraitBrush;

	FSlateBrush CineCh01Brush;
	FSlateBrush CineCh02Brush;
	FSlateBrush CineCh03Brush;
	FSlateBrush CineCh04Brush;
	FSlateBrush CineCh05Brush;
	FSlateBrush ActiveCineBrush;

	FButtonStyle BrassOutlineButtonStyle;
	FButtonStyle ParchmentEntryButtonStyle;
	FButtonStyle ParchmentEntrySelectedStyle;
	FProgressBarStyle ATProgressBarStyle;
	FProgressBarStyle ATTensionBarStyle;

	// Slate handles
	TSharedPtr<SBorder> RoleCardBorder;
	TSharedPtr<SBox> RolePortraitBox;
	TSharedPtr<STextBlock> RoleNameText;
	TSharedPtr<STextBlock> RoleSubText;
	TSharedPtr<STextBlock> RoleStatusText;
	TSharedPtr<STextBlock> HUDExtraStatusText;
	TSharedPtr<SProgressBar> StaminaProgressBar;
	TSharedPtr<STextBlock> KeyLegendText;

	TSharedPtr<SBorder> IntroBannerContainer;
	TSharedPtr<STextBlock> IntroChapterEyebrowText;
	TSharedPtr<STextBlock> IntroChapterTitleText;
	TSharedPtr<SImage> ReticleDotImage;

	TSharedPtr<SBorder> InteractPromptContainer;
	TSharedPtr<STextBlock> InteractPromptText;

	TSharedPtr<SBorder> TensionContainer;
	TSharedPtr<STextBlock> TensionLabelText;
	TSharedPtr<SProgressBar> TensionFillBar;

	TSharedPtr<SBorder> SubtitleContainer;
	TSharedPtr<SBorder> SpeakerAccentBar;
	TSharedPtr<SBox> SpeakerPortraitBox;
	TSharedPtr<STextBlock> SpeakerNameText;
	TSharedPtr<STextBlock> DialogueBodyText;

	TSharedPtr<SBorder> NotebookOverlayRoot;
	TSharedPtr<SScrollBox> NotebookListScroll;
	TSharedPtr<STextBlock> NotebookDetailTitleText;
	TSharedPtr<STextBlock> NotebookDetailSymbolText;
	TSharedPtr<STextBlock> NotebookDetailBodyText;
	TSharedPtr<SBox> NotebookShareButtonBox;

	TSharedPtr<SOverlay> CinematicOverlayRoot;
	TSharedPtr<SImage> CinematicArtworkImage;
	TSharedPtr<SBorder> CinematicCurtainBorder;
	TSharedPtr<SBorder> CinematicLetterboxTop;
	TSharedPtr<SBorder> CinematicLetterboxBottom;
	TSharedPtr<STextBlock> EndEyebrowText;
	TSharedPtr<STextBlock> EndHeadingText;
	TSharedPtr<STextBlock> EndSubtitleText;
	TSharedPtr<STextBlock> EndEpigraphText;
	TSharedPtr<SBox> EndProgressTrackBox;
	TSharedPtr<SProgressBar> EndProgressBar;
	TSharedPtr<STextBlock> InterludeReadyStatusText;
	TSharedPtr<SBox> NextBeatButtonBox;
	TSharedPtr<SBox> ContinueButtonBox;
	TSharedPtr<SButton> ContinuePrimaryButton;
	TSharedPtr<SBox> RetryButtonBox;
	TSharedPtr<SButton> RetryPrimaryButton;
	TSharedPtr<SBox> CreditsButtonBox;
	TSharedPtr<SButton> CreditsMenuButton;

	// Main Menu, Pause Menu & Shared Settings
	TSharedPtr<SOverlay> MainMenuOverlayRoot;
	TSharedPtr<SImage> MainMenuBackdropImage;
	TSharedPtr<SBox> MainMenuColumnBox;
	TSharedPtr<SBox> MainMenuNavBox;
	TSharedPtr<SButton> MainMenuPrimaryButton;
	TSharedPtr<SBox> MainMenuCoopBox;
	TSharedPtr<STextBlock> CoopStatusBannerText;
	TSharedPtr<SBox> MainMenuChaptersBox;
	TSharedPtr<STextBlock> ChapterSelectTitleTexts[5];
	TSharedPtr<SEditableTextBox> CoopIPTextBox;

	TSharedPtr<SOverlay> PauseMenuOverlayRoot;
	TSharedPtr<SButton> PausePrimaryButton;

	TSharedPtr<SBorder> SettingsOverlayRoot;
	TSharedPtr<SButton> SettingsPrimaryButton;
	TSharedPtr<STextBlock> SensValueText;
	TSharedPtr<SProgressBar> SensProgressBar;
	TSharedPtr<STextBlock> VolValueText;
	TSharedPtr<SProgressBar> VolProgressBar;
	TSharedPtr<STextBlock> MusicVolValueText;
	TSharedPtr<SProgressBar> MusicVolProgressBar;
	TSharedPtr<STextBlock> SFXVolValueText;
	TSharedPtr<SProgressBar> SFXVolProgressBar;
	TSharedPtr<STextBlock> AmbientVolValueText;
	TSharedPtr<SProgressBar> AmbientVolProgressBar;
	TSharedPtr<STextBlock> GfxPresetText;
	TSharedPtr<STextBlock> GfxLowText;
	TSharedPtr<STextBlock> GfxMedText;
	TSharedPtr<STextBlock> GfxHighText;
	TSharedPtr<STextBlock> DiffEasyText;
	TSharedPtr<STextBlock> DiffNormalText;
	TSharedPtr<STextBlock> DiffHardText;
	TSharedPtr<STextBlock> ReduceMotionValueText;
	TSharedPtr<STextBlock> InvertYValueText;
	TSharedPtr<STextBlock> WalkieModeValueText;
	TSharedPtr<STextBlock> LargeSubValueText;

	TArray<TSharedPtr<SButton>> NotebookEntryButtons;
	TArray<TSharedPtr<STextBlock>> NotebookEntryTexts;

	// Runtime UI state
	EATPlayerRole CurrentRole = EATPlayerRole::None;
	bool bIsWalkieTransmitting = false;
	bool bLastLanternState = false;
	bool bTexturesLoaded = false;
	int32 LastTensionDisplayMode = -1;
	FText CurrentPromptText;

	bool bBoundToController = false;
	TWeakObjectPtr<AATGameState> BoundGameState;
	FTimerHandle BindGameStateTimerHandle;

	// Animation timers & alphas
	float IntroTimer = -1.0f;
	float IntroTotalDuration = 5.2f;
	float InteractPromptAlpha = 0.0f;
	float SubtitleAlpha = 0.0f;
	float SubtitleTimeRemaining = 0.0f;
	FString LastSubtitleKey;
	FString LastHUDExtraStatusKey;
	TArray<FATQueuedSubtitle> SubtitleQueue;
	FDelegateHandle NetworkErrorDelegateHandle;

	bool bNotebookOpen = false;
	int32 SelectedNotebookIndex = 0;
	TArray<FATNotebookEntry> CachedEntries;

	bool bChapterEndVisible = false;
	bool bBadEndingVisible = false;
	bool bCreditsVisible = false;
	float CinematicCurtainAlpha = 0.0f;
	float ChapterEndAutoElapsed = 0.0f;
	float ChapterEndAutoTotal = 12.6f;

	TArray<FATCinematicBeat> ActiveInterludeBeats;
	int32 CurrentInterludeBeatIndex = 0;
	float CurrentBeatElapsed = 0.0f;
	bool bInterludeAutoTraveled = false;

	bool bMainMenuVisible = false;
	bool bPauseMenuVisible = false;
	bool bSettingsPanelVisible = false;
	bool bSettingsOpenedFromMainMenu = false;
	float MainMenuKenBurnsTime = 0.0f;
	float ModalOverlayFadeAlpha = 0.0f;
	bool bHoverAudioInitialized = false;
};
