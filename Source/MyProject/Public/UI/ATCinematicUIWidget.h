// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Core/ATTypes.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "ATCinematicUIWidget.generated.h"

class AActor;
class AATPlayerController;
class SBorder;
class SBox;
class SOverlay;
class SScrollBox;
class STextBlock;
class UATNotebookComponent;
class UTexture2D;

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

	bool IsNotebookOpen() const { return bNotebookOpen; }
	bool IsChapterEndVisible() const { return bChapterEndVisible; }
	bool IsBadEndingVisible() const { return bBadEndingVisible; }
	bool IsCreditsVisible() const { return bCreditsVisible; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

	void InitBrushesAndStyles();
	void TryBindGameState();
	void DetectCurrentChapterIntro();
	void UpdateInputModeForOverlays();

	void RefreshRoleMedallion();
	void RefreshInteractPrompt();
	void RefreshNotebookEntriesUI();
	void SelectNotebookEntry(int32 Index);

	void ShowChapterEndScreen(int32 CompletedChapterIndex);
	void ShowBadEndingScreen(EATCh05EndingType EndingType);
	void ShowFinaleCreditsScreen();

	FReply HandleContinueChapterClicked();
	FReply HandleRetryDecisionClicked();
	FReply HandleCloseNotebookClicked();
	FReply HandleShareEntryClicked();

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

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> EirenPortraitTex;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> KaelPortraitTex;

	UPROPERTY(Transient)
	TWeakObjectPtr<AATPlayerController> OwningATController;

	UPROPERTY(Transient)
	TWeakObjectPtr<UATNotebookComponent> CachedNotebookComp;

private:
	// Member Slate brushes & styles (must outlive widget rendering)
	FSlateRoundedBoxBrush ObsidianCardBrush;
	FSlateRoundedBoxBrush SubtitlePanelBrush;
	FSlateRoundedBoxBrush KeycapBadgeBrush;
	FSlateRoundedBoxBrush LeatherCoverBrush;
	FSlateRoundedBoxBrush ParchmentPageBrush;
	FSlateRoundedBoxBrush PortraitFrameBrush;
	FSlateRoundedBoxBrush TensionTrackBrush;
	FSlateRoundedBoxBrush TensionFillBrush;
	FSlateRoundedBoxBrush EntrySelectedBrush;

	FSlateColorBrush BrassHairlineBrush;
	FSlateColorBrush SpeakerAccentBrush;
	FSlateColorBrush ReticleDotBrush;
	FSlateColorBrush CurtainBrush;
	FSlateColorBrush LetterboxBrush;
	FSlateColorBrush DimScrimBrush;
	FSlateColorBrush PageSpineBrush;

	FSlateBrush EirenPortraitBrush;
	FSlateBrush KaelPortraitBrush;
	FSlateBrush ActiveRolePortraitBrush;
	FSlateBrush ActiveSpeakerPortraitBrush;

	FButtonStyle BrassOutlineButtonStyle;
	FButtonStyle ParchmentEntryButtonStyle;
	FButtonStyle ParchmentEntrySelectedStyle;

	// Slate handles
	TSharedPtr<SBorder> RoleCardBorder;
	TSharedPtr<SBox> RolePortraitBox;
	TSharedPtr<STextBlock> RoleNameText;
	TSharedPtr<STextBlock> RoleSubText;
	TSharedPtr<STextBlock> RoleStatusText;
	TSharedPtr<STextBlock> KeyLegendText;

	TSharedPtr<SBorder> IntroBannerContainer;
	TSharedPtr<STextBlock> IntroChapterEyebrowText;
	TSharedPtr<STextBlock> IntroChapterTitleText;

	TSharedPtr<SBorder> InteractPromptContainer;
	TSharedPtr<STextBlock> InteractPromptText;

	TSharedPtr<SBorder> TensionContainer;
	TSharedPtr<STextBlock> TensionLabelText;
	TSharedPtr<SBox> TensionFillBox;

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
	TSharedPtr<SBorder> CinematicCurtainBorder;
	TSharedPtr<SBorder> CinematicLetterboxTop;
	TSharedPtr<SBorder> CinematicLetterboxBottom;
	TSharedPtr<STextBlock> EndEyebrowText;
	TSharedPtr<STextBlock> EndHeadingText;
	TSharedPtr<STextBlock> EndSubtitleText;
	TSharedPtr<STextBlock> EndEpigraphText;
	TSharedPtr<SBox> EndProgressTrackBox;
	TSharedPtr<SBox> EndProgressFillBox;
	TSharedPtr<SBox> ContinueButtonBox;
	TSharedPtr<SBox> RetryButtonBox;

	// Runtime UI state
	EATPlayerRole CurrentRole = EATPlayerRole::None;
	bool bIsWalkieTransmitting = false;
	bool bLastLanternState = false;
	FText CurrentPromptText;

	bool bBoundToController = false;
	bool bBoundToGameState = false;
	FTimerHandle BindGameStateTimerHandle;

	// Animation timers & alphas
	float IntroTimer = -1.0f;
	float IntroTotalDuration = 5.2f;
	float InteractPromptAlpha = 0.0f;
	float SubtitleAlpha = 0.0f;
	float SubtitleTimeRemaining = 0.0f;

	bool bNotebookOpen = false;
	int32 SelectedNotebookIndex = 0;
	TArray<FATNotebookEntry> CachedEntries;

	bool bChapterEndVisible = false;
	bool bBadEndingVisible = false;
	bool bCreditsVisible = false;
	float CinematicCurtainAlpha = 0.0f;
	float ChapterEndAutoElapsed = 0.0f;
	float ChapterEndAutoTotal = 6.0f;
};
