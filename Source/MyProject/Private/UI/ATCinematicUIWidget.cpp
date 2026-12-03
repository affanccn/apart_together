// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/ATCinematicUIWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Characters/ATPlayerBase.h"
#include "Core/ATGameInstance.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Sound/SlateSound.h"
#include "Sound/SoundBase.h"
#include "Styling/CoreStyle.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "Systems/Notebook/ATNotebookComponent.h"
#include "TimerManager.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSafeZone.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace ATCinematicPalette
{
	static const FLinearColor ObsidianGlass(0.024f, 0.028f, 0.038f, 0.84f);
	static const FLinearColor ObsidianSubtitle(0.020f, 0.024f, 0.032f, 0.88f);
	static const FLinearColor ObsidianCurtain(0.014f, 0.016f, 0.022f, 1.0f);
	static const FLinearColor LetterboxDark(0.008f, 0.009f, 0.012f, 1.0f);
	static const FLinearColor BrassGold(0.76f, 0.59f, 0.28f, 0.82f);
	static const FLinearColor BrassMuted(0.76f, 0.59f, 0.28f, 0.42f);
	static const FLinearColor WarmIvory(0.93f, 0.90f, 0.84f, 1.0f);
	static const FLinearColor MutedSilver(0.68f, 0.69f, 0.72f, 0.85f);
	static const FLinearColor LeatherBrown(0.085f, 0.062f, 0.045f, 0.98f);
	static const FLinearColor ParchmentBase(0.87f, 0.81f, 0.70f, 1.0f);
	static const FLinearColor SepiaInk(0.13f, 0.095f, 0.065f, 1.0f);
	static const FLinearColor SepiaMuted(0.32f, 0.24f, 0.16f, 0.90f);
	static const FLinearColor EirenAccent(0.45f, 0.72f, 0.92f, 1.0f);
	static const FLinearColor KaelAccent(0.92f, 0.67f, 0.30f, 1.0f);
	static const FLinearColor CoreAccent(0.88f, 0.34f, 0.26f, 1.0f);
	static const FLinearColor FoundersAccent(0.84f, 0.76f, 0.46f, 1.0f);
}

static FSlateFontInfo MakeATFont(const FName& Typeface, float Size, int32 LetterSpacing = 0)
{
	FSlateFontInfo Info = FCoreStyle::GetDefaultFontStyle(Typeface, Size);
	Info.LetterSpacing = LetterSpacing;
	return Info;
}

static FString ToUpperTR(const FString& InStr)
{
	FString Out = InStr;
	Out.ReplaceInline(TEXT("i"), TEXT("\u0130"), ESearchCase::CaseSensitive);
	Out.ReplaceInline(TEXT("\u0131"), TEXT("I"), ESearchCase::CaseSensitive);
	Out.ReplaceInline(TEXT("\u015f"), TEXT("\u015e"), ESearchCase::CaseSensitive);
	Out.ReplaceInline(TEXT("\u011f"), TEXT("\u011e"), ESearchCase::CaseSensitive);
	Out.ReplaceInline(TEXT("\u00fc"), TEXT("\u00dc"), ESearchCase::CaseSensitive);
	Out.ReplaceInline(TEXT("\u00f6"), TEXT("\u00d6"), ESearchCase::CaseSensitive);
	Out.ReplaceInline(TEXT("\u00e7"), TEXT("\u00c7"), ESearchCase::CaseSensitive);
	return Out.ToUpper();
}

UATCinematicUIWidget::UATCinematicUIWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	InitBrushesAndStyles();
}

void UATCinematicUIWidget::InitBrushesAndStyles()
{
	ObsidianCardBrush = FSlateRoundedBoxBrush(ATCinematicPalette::ObsidianGlass, 3.0f, ATCinematicPalette::BrassMuted, 1.0f);
	SubtitlePanelBrush = FSlateRoundedBoxBrush(ATCinematicPalette::ObsidianSubtitle, 2.0f, ATCinematicPalette::BrassMuted, 1.0f);
	KeycapBadgeBrush = FSlateRoundedBoxBrush(FLinearColor(0.045f, 0.052f, 0.068f, 0.92f), 3.0f, ATCinematicPalette::BrassGold, 1.2f);
	LeatherCoverBrush = FSlateRoundedBoxBrush(ATCinematicPalette::LeatherBrown, 6.0f, ATCinematicPalette::BrassGold, 1.5f);
	ParchmentPageBrush = FSlateRoundedBoxBrush(ATCinematicPalette::ParchmentBase, 3.0f, FLinearColor(0.55f, 0.44f, 0.28f, 0.55f), 1.0f);
	PortraitFrameBrush = FSlateRoundedBoxBrush(FLinearColor(0.015f, 0.018f, 0.025f, 0.95f), 2.0f, ATCinematicPalette::BrassGold, 1.0f);
	TensionTrackBrush = FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.05f, 0.06f, 0.85f), 2.0f, ATCinematicPalette::BrassMuted, 1.0f);
	TensionFillBrush = FSlateRoundedBoxBrush(ATCinematicPalette::KaelAccent, 1.5f);
	EntrySelectedBrush = FSlateRoundedBoxBrush(FLinearColor(0.65f, 0.50f, 0.24f, 0.24f), 2.0f, FLinearColor(0.52f, 0.38f, 0.16f, 0.70f), 1.0f);

	BrassHairlineBrush = FSlateColorBrush(ATCinematicPalette::BrassGold);
	SpeakerAccentBrush = FSlateColorBrush(FLinearColor::White);
	ReticleDotBrush = FSlateColorBrush(FLinearColor(0.95f, 0.93f, 0.88f, 0.72f));
	CurtainBrush = FSlateColorBrush(FLinearColor::White);
	LetterboxBrush = FSlateColorBrush(ATCinematicPalette::LetterboxDark);
	DimScrimBrush = FSlateColorBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.68f));
	PageSpineBrush = FSlateColorBrush(FLinearColor(0.24f, 0.17f, 0.10f, 0.55f));

	auto SetupTexBrush = [](FSlateBrush& Brush, float Width, float Height)
	{
		Brush = FSlateBrush();
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.ImageType = ESlateBrushImageType::FullColor;
		Brush.Tiling = ESlateBrushTileType::NoTile;
		Brush.SetImageSize(FVector2f(Width, Height));
	};

	SetupTexBrush(EirenPortraitBrush, 56.0f, 56.0f);
	SetupTexBrush(KaelPortraitBrush, 56.0f, 56.0f);
	ActiveRolePortraitBrush = EirenPortraitBrush;
	ActiveSpeakerPortraitBrush = EirenPortraitBrush;

	SetupTexBrush(CineCh01Brush, 1280.0f, 720.0f);
	SetupTexBrush(CineCh02Brush, 1280.0f, 720.0f);
	SetupTexBrush(CineCh03Brush, 1280.0f, 720.0f);
	SetupTexBrush(CineCh04Brush, 1280.0f, 720.0f);
	SetupTexBrush(CineCh05Brush, 1280.0f, 720.0f);
	ActiveCineBrush = CineCh01Brush;

	BrassOutlineButtonStyle = FButtonStyle()
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.06f, 0.08f, 0.90f), 2.0f, ATCinematicPalette::BrassGold, 1.2f))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.16f, 0.13f, 0.07f, 0.96f), 2.0f, ATCinematicPalette::KaelAccent, 1.5f))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.24f, 0.19f, 0.09f, 1.0f), 2.0f, ATCinematicPalette::WarmIvory, 1.5f))
		.SetDisabled(FSlateRoundedBoxBrush(FLinearColor(0.03f, 0.035f, 0.045f, 0.55f), 2.0f, FLinearColor(0.35f, 0.28f, 0.16f, 0.30f), 1.0f))
		.SetNormalPadding(FMargin(24.0f, 11.0f))
		.SetPressedPadding(FMargin(24.0f, 12.0f, 24.0f, 10.0f));

	ParchmentEntryButtonStyle = FButtonStyle()
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f), 2.0f, FLinearColor(0.35f, 0.27f, 0.16f, 0.20f), 1.0f))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.58f, 0.45f, 0.22f, 0.16f), 2.0f, FLinearColor(0.45f, 0.34f, 0.16f, 0.55f), 1.0f))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.58f, 0.45f, 0.22f, 0.28f), 2.0f, FLinearColor(0.45f, 0.34f, 0.16f, 0.80f), 1.0f))
		.SetNormalPadding(FMargin(12.0f, 8.0f))
		.SetPressedPadding(FMargin(12.0f, 9.0f, 12.0f, 7.0f));

	ParchmentEntrySelectedStyle = FButtonStyle()
		.SetNormal(EntrySelectedBrush)
		.SetHovered(EntrySelectedBrush)
		.SetPressed(EntrySelectedBrush)
		.SetNormalPadding(FMargin(12.0f, 8.0f))
		.SetPressedPadding(FMargin(12.0f, 8.0f));

	ATProgressBarStyle = FProgressBarStyle()
		.SetBackgroundImage(TensionTrackBrush)
		.SetFillImage(BrassHairlineBrush)
		.SetMarqueeImage(BrassHairlineBrush);

	ATTensionBarStyle = FProgressBarStyle()
		.SetBackgroundImage(TensionTrackBrush)
		.SetFillImage(TensionFillBrush)
		.SetMarqueeImage(TensionFillBrush);
}

void UATCinematicUIWidget::LoadUITexturesIfNeeded()
{
	if (bTexturesLoaded || HasAnyFlags(RF_ClassDefaultObject))
	{
		return;
	}
	bTexturesLoaded = true;

	EirenPortraitTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Textures/T_Portrait_Eiren.T_Portrait_Eiren"));
	KaelPortraitTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Textures/T_Portrait_Kael.T_Portrait_Kael"));
	CineCh01Tex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Cinematics/T_Cine_Ch01_Ascent.T_Cine_Ch01_Ascent"));
	CineCh02Tex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Cinematics/T_Cine_Ch02_Descent.T_Cine_Ch02_Descent"));
	CineCh03Tex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Cinematics/T_Cine_Ch03_Truth.T_Cine_Ch03_Truth"));
	CineCh04Tex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Cinematics/T_Cine_Ch04_Core.T_Cine_Ch04_Core"));
	CineCh05Tex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Cinematics/T_Cine_Ch05_Reunion.T_Cine_Ch05_Reunion"));

	EirenPortraitBrush.SetResourceObject(EirenPortraitTex);
	KaelPortraitBrush.SetResourceObject(KaelPortraitTex);
	CineCh01Brush.SetResourceObject(CineCh01Tex);
	CineCh02Brush.SetResourceObject(CineCh02Tex);
	CineCh03Brush.SetResourceObject(CineCh03Tex);
	CineCh04Brush.SetResourceObject(CineCh04Tex);
	CineCh05Brush.SetResourceObject(CineCh05Tex);

	ActiveRolePortraitBrush = (CurrentRole == EATPlayerRole::Kael) ? KaelPortraitBrush : EirenPortraitBrush;
	ActiveSpeakerPortraitBrush = ActiveRolePortraitBrush;
	ActiveCineBrush = CineCh01Brush;
}

TSharedRef<SWidget> UATCinematicUIWidget::RebuildWidget()
{
	LoadUITexturesIfNeeded();
	return SNew(SOverlay)

		// ============================================================
		// 1. TOP-LEFT: ATMOSPHERIC CHARACTER ROLE MEDALLION
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(32.0f, 26.0f, 0.0f, 0.0f))
		[
			SNew(SSafeZone)
			.PadLeft(true)
			.PadTop(true)
			.PadRight(false)
			.PadBottom(false)
			[
				SAssignNew(RoleCardBorder, SBorder)
			.BorderImage(&ObsidianCardBrush)
			.Padding(FMargin(12.0f, 10.0f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(0.0f, 0.0f, 12.0f, 0.0f))
				[
					SAssignNew(RolePortraitBox, SBox)
					.WidthOverride(44.0f)
					.HeightOverride(44.0f)
					[
						SNew(SBorder)
						.BorderImage(&PortraitFrameBrush)
						.Padding(FMargin(2.0f))
						[
							SNew(SImage)
							.Image_Lambda([WeakThis = TWeakObjectPtr<UATCinematicUIWidget>(this)]() -> const FSlateBrush*
							{
								return WeakThis.IsValid() ? &WeakThis->ActiveRolePortraitBrush : FCoreStyle::Get().GetDefaultBrush();
							})
						]
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SAssignNew(RoleNameText, STextBlock)
						.Font(MakeATFont("Bold", 12.0f, 220))
						.ColorAndOpacity(ATCinematicPalette::WarmIvory)
						.Text(FText::FromString(TEXT("EIREN")))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 2.0f, 0.0f, 0.0f))
					[
						SAssignNew(RoleSubText, STextBlock)
						.Font(MakeATFont("Regular", 9.0f, 140))
						.ColorAndOpacity(ATCinematicPalette::MutedSilver)
						.Text(FText::FromString(TEXT("ARKEOLOG")))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
					[
						SAssignNew(RoleStatusText, STextBlock)
						.Font(MakeATFont("Bold", 9.0f, 90))
						.ColorAndOpacity(ATCinematicPalette::KaelAccent)
						.Visibility(EVisibility::Collapsed)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
					[
						SAssignNew(HUDExtraStatusText, STextBlock)
						.Font(MakeATFont("Bold", 8.5f, 60))
						.ColorAndOpacity(ATCinematicPalette::BrassGold)
						.Visibility(EVisibility::Collapsed)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
					[
						SNew(SBox)
						.WidthOverride(140.0f)
						.HeightOverride(4.0f)
						[
							SAssignNew(StaminaProgressBar, SProgressBar)
							.Style(&ATProgressBarStyle)
							.BorderPadding(FVector2D::ZeroVector)
							.Percent(1.0f)
							.Visibility(EVisibility::Collapsed)
						]
					]
				]
			]
			]
		]

		// ============================================================
		// 2. TOP-CENTER: CHAPTER TITLE INTRO BANNER
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.0f, 46.0f, 0.0f, 0.0f))
		[
			SNew(SSafeZone)
			.PadLeft(false)
			.PadTop(true)
			.PadRight(false)
			.PadBottom(false)
			[
				SAssignNew(IntroBannerContainer, SBorder)
			.BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
			.Padding(FMargin(0.0f))
			.Visibility(EVisibility::HitTestInvisible)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				[
					SAssignNew(IntroChapterEyebrowText, STextBlock)
					.Font(MakeATFont("Bold", 10.0f, 340))
					.ColorAndOpacity(ATCinematicPalette::BrassGold)
					.ShadowOffset(FVector2D(1.0f, 1.0f))
					.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(FMargin(0.0f, 8.0f, 0.0f, 8.0f))
				[
					SNew(SBox)
					.WidthOverride(220.0f)
					.HeightOverride(1.0f)
					[
						SNew(SImage)
						.Image(&BrassHairlineBrush)
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				[
					SAssignNew(IntroChapterTitleText, STextBlock)
					.Font(MakeATFont("Light", 22.0f, 260))
					.ColorAndOpacity(ATCinematicPalette::WarmIvory)
					.ShadowOffset(FVector2D(1.5f, 1.5f))
					.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.90f))
				]
			]
			]
		]

		// ============================================================
		// 3. CENTER: MINIMAL RETICLE + FLOATING CONTEXTUAL PROMPT
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(4.0f)
			.HeightOverride(4.0f)
			[
				SAssignNew(ReticleDotImage, SImage)
				.Image(&ReticleDotBrush)
				.RenderTransformPivot(FVector2D(0.5f, 0.5f))
			]
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.0f, 76.0f, 0.0f, 0.0f))
		[
			SAssignNew(InteractPromptContainer, SBorder)
			.BorderImage(&ObsidianCardBrush)
			.Padding(FMargin(14.0f, 7.0f))
			.Visibility(EVisibility::Collapsed)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))
				[
					SNew(SBorder)
					.BorderImage(&KeycapBadgeBrush)
					.Padding(FMargin(7.0f, 2.0f))
					[
						SNew(STextBlock)
						.Font(MakeATFont("Bold", 10.0f, 60))
						.ColorAndOpacity(ATCinematicPalette::KaelAccent)
						.Text(FText::FromString(TEXT("E")))
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SAssignNew(InteractPromptText, STextBlock)
					.Font(MakeATFont("Regular", 12.0f, 30))
					.ColorAndOpacity(ATCinematicPalette::WarmIvory)
					.ShadowOffset(FVector2D(1.0f, 1.0f))
					.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.85f))
				]
			]
		]

		// ============================================================
		// 4. BOTTOM-RIGHT: ULTRA-SUBTLE SINGLE-LINE KEY LEGEND
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 32.0f, 24.0f))
		[
			SNew(SSafeZone)
			.PadLeft(false)
			.PadTop(false)
			.PadRight(true)
			.PadBottom(true)
			[
				SAssignNew(KeyLegendText, STextBlock)
				.Font(MakeATFont("Regular", 9.5f, 60))
				.ColorAndOpacity(FLinearColor(0.86f, 0.84f, 0.78f, 0.50f))
				.ShadowOffset(FVector2D(1.0f, 1.0f))
				.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f))
				.Text(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [Tab / J] G\u00fcnl\u00fck   \u00b7   [F] Fener")))
			]
		]

		// ============================================================
		// 5. BOTTOM-CENTER: LEDGE / STEAM TENSION BAR
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 182.0f))
		[
			SNew(SSafeZone)
			.PadLeft(false)
			.PadTop(false)
			.PadRight(false)
			.PadBottom(true)
			[
				SAssignNew(TensionContainer, SBorder)
				.BorderImage(&ObsidianCardBrush)
				.Padding(FMargin(16.0f, 10.0f))
				.Visibility(EVisibility::Collapsed)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
					[
						SAssignNew(TensionLabelText, STextBlock)
						.Font(MakeATFont("Bold", 10.0f, 150))
						.ColorAndOpacity(ATCinematicPalette::CoreAccent)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					[
						SNew(SBox)
						.WidthOverride(280.0f)
						.HeightOverride(7.0f)
						[
							SAssignNew(TensionFillBar, SProgressBar)
							.Style(&ATTensionBarStyle)
							.FillColorAndOpacity(FLinearColor::White)
							.BorderPadding(FVector2D::ZeroVector)
							.Percent(1.0f)
						]
					]
				]
			]
		]

		// ============================================================
		// 6. BOTTOM-CENTER: CINEMATIC DIALOGUE SUBTITLE BAR
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 54.0f))
		[
			SNew(SSafeZone)
			.PadLeft(false)
			.PadTop(false)
			.PadRight(false)
			.PadBottom(true)
			[
				SAssignNew(SubtitleContainer, SBorder)
			.BorderImage(&SubtitlePanelBrush)
			.Padding(FMargin(0.0f))
			.Visibility(EVisibility::Collapsed)
			[
				SNew(SBox)
				.MinDesiredWidth(460.0f)
				.MaxDesiredWidth(760.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SAssignNew(SpeakerAccentBar, SBorder)
						.BorderImage(&SpeakerAccentBrush)
						.BorderBackgroundColor(ATCinematicPalette::EirenAccent)
						.Padding(FMargin(0.0f))
						[
							SNew(SBox)
							.WidthOverride(3.5f)
						]
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					.Padding(FMargin(16.0f, 12.0f, 0.0f, 12.0f))
					[
						SAssignNew(SpeakerPortraitBox, SBox)
						.WidthOverride(56.0f)
						.HeightOverride(56.0f)
						[
							SNew(SBorder)
							.BorderImage(&PortraitFrameBrush)
							.Padding(FMargin(2.0f))
							[
								SNew(SImage)
								.Image_Lambda([WeakThis = TWeakObjectPtr<UATCinematicUIWidget>(this)]() -> const FSlateBrush*
								{
									return WeakThis.IsValid() ? &WeakThis->ActiveSpeakerPortraitBrush : FCoreStyle::Get().GetDefaultBrush();
								})
							]
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					.Padding(FMargin(18.0f, 14.0f, 24.0f, 14.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 4.0f))
						[
							SAssignNew(SpeakerNameText, STextBlock)
							.Font(MakeATFont("Bold", 10.5f, 200))
							.ColorAndOpacity(ATCinematicPalette::BrassGold)
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SAssignNew(DialogueBodyText, STextBlock)
							.Font(MakeATFont("Regular", 14.5f, 15))
							.ColorAndOpacity(ATCinematicPalette::WarmIvory)
							.AutoWrapText(true)
							.ShadowOffset(FVector2D(1.5f, 1.5f))
							.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.90f))
						]
					]
				]
			]
			]
		]

		// ============================================================
		// 7. CENTER: TWO-PAGE ARCHAEOLOGIST PARCHMENT JOURNAL [J]
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(NotebookOverlayRoot, SBorder)
			.BorderImage(&DimScrimBrush)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.Visibility(EVisibility::Collapsed)
			[
				SNew(SBox)
				.WidthOverride(860.0f)
				.HeightOverride(510.0f)
				[
					SNew(SBorder)
					.BorderImage(&LeatherCoverBrush)
					.Padding(FMargin(14.0f))
					[
						SNew(SHorizontalBox)
						// LEFT PARCHMENT PAGE (INDEX)
						+ SHorizontalBox::Slot()
						.FillWidth(0.42f)
						[
							SNew(SBorder)
							.BorderImage(&ParchmentPageBrush)
							.Padding(FMargin(22.0f, 20.0f))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot()
								.AutoHeight()
								[
									SNew(STextBlock)
									.Font(MakeATFont("Bold", 12.0f, 180))
									.ColorAndOpacity(ATCinematicPalette::SepiaInk)
									.Text(FText::FromString(TEXT("EIREN'\u0130N G\u00dcNL\u00dc\u011e\u00dc")))
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 8.0f, 0.0f, 12.0f))
								[
									SNew(SBox)
									.HeightOverride(1.0f)
									[
										SNew(SImage)
										.Image(&PageSpineBrush)
									]
								]
								+ SVerticalBox::Slot()
								.FillHeight(1.0f)
								[
									SAssignNew(NotebookListScroll, SScrollBox)
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
								[
									SNew(STextBlock)
									.Font(MakeATFont("Regular", 9.5f, 40))
									.ColorAndOpacity(ATCinematicPalette::SepiaMuted)
									.Text(FText::FromString(TEXT("[Tab / J / ESC] G\u00fcnl\u00fc\u011f\u00fc Kapat")))
								]
							]
						]
						// BOOK SPINE DIVIDER
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.Padding(FMargin(4.0f, 6.0f))
						[
							SNew(SBox)
							.WidthOverride(6.0f)
							[
								SNew(SImage)
								.Image(&PageSpineBrush)
							]
						]
						// RIGHT PARCHMENT PAGE (DETAILS)
						+ SHorizontalBox::Slot()
						.FillWidth(0.58f)
						[
							SNew(SBorder)
							.BorderImage(&ParchmentPageBrush)
							.Padding(FMargin(26.0f, 22.0f))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot()
								.AutoHeight()
								[
									SAssignNew(NotebookDetailSymbolText, STextBlock)
									.Font(MakeATFont("Bold", 9.5f, 180))
									.ColorAndOpacity(FLinearColor(0.50f, 0.34f, 0.14f, 1.0f))
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 4.0f, 0.0f, 10.0f))
								[
									SAssignNew(NotebookDetailTitleText, STextBlock)
									.Font(MakeATFont("Bold", 16.0f, 40))
									.ColorAndOpacity(ATCinematicPalette::SepiaInk)
									.AutoWrapText(true)
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 14.0f))
								[
									SNew(SBox)
									.HeightOverride(1.0f)
									[
										SNew(SImage)
										.Image(&PageSpineBrush)
									]
								]
								+ SVerticalBox::Slot()
								.FillHeight(1.0f)
								[
									SNew(SScrollBox)
									+ SScrollBox::Slot()
									[
										SAssignNew(NotebookDetailBodyText, STextBlock)
										.Font(MakeATFont("Regular", 12.5f, 10))
										.ColorAndOpacity(ATCinematicPalette::SepiaInk)
										.AutoWrapText(true)
										.LineHeightPercentage(1.35f)
									]
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.HAlign(HAlign_Right)
								.Padding(FMargin(0.0f, 12.0f, 0.0f, 0.0f))
								[
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot()
									.AutoWidth()
									.Padding(FMargin(0.0f, 0.0f, 10.0f, 0.0f))
									[
										SAssignNew(NotebookShareButtonBox, SBox)
										[
											SNew(SButton)
											.ButtonStyle(&BrassOutlineButtonStyle)
											.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleShareEntryClicked))
											[
												SNew(STextBlock)
												.Font(MakeATFont("Bold", 9.5f, 120))
												.ColorAndOpacity(ATCinematicPalette::WarmIvory)
												.Text(FText::FromString(TEXT("TELS\u0130ZLE PAYLA\u015e")))
											]
										]
									]
									+ SHorizontalBox::Slot()
									.AutoWidth()
									[
										SNew(SButton)
										.ButtonStyle(&BrassOutlineButtonStyle)
										.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleCloseNotebookClicked))
										[
											SNew(STextBlock)
											.Font(MakeATFont("Bold", 9.5f, 120))
											.ColorAndOpacity(ATCinematicPalette::WarmIvory)
											.Text(FText::FromString(TEXT("KAPAT")))
										]
									]
								]
							]
						]
					]
				]
			]
		]

		// ============================================================
		// 8. FULLSCREEN: ANIMATED FILM INTERLUDE / BAD ENDING / CREDITS
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(CinematicOverlayRoot, SOverlay)
			.Visibility(EVisibility::Collapsed)
			.Clipping(EWidgetClipping::ClipToBounds)
			// Fullscreen Ken Burns Painted / Graded Film Backdrop (ScaleToFill preserves 16:9 art ratio on 16:10 / 21:9)
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFill)
				[
					SAssignNew(CinematicArtworkImage, SImage)
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.Image_Lambda([WeakThis = TWeakObjectPtr<UATCinematicUIWidget>(this)]() -> const FSlateBrush*
					{
						return WeakThis.IsValid() ? &WeakThis->ActiveCineBrush : FCoreStyle::Get().GetDefaultBrush();
					})
				]
			]
			// Dark atmospheric obsidian vignette over the painting so subtitles shine
			+ SOverlay::Slot()
			[
				SAssignNew(CinematicCurtainBorder, SBorder)
				.BorderImage(&CurtainBrush)
				.BorderBackgroundColor(FLinearColor(0.012f, 0.014f, 0.020f, 0.44f))
			]
			// Top letterbox bar
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Top)
			[
				SAssignNew(CinematicLetterboxTop, SBorder)
				.BorderImage(&LetterboxBrush)
				[
					SNew(SBox)
					.HeightOverride(76.0f)
				]
			]
			// Bottom letterbox bar
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Bottom)
			[
				SAssignNew(CinematicLetterboxBottom, SBorder)
				.BorderImage(&LetterboxBrush)
				[
					SNew(SBox)
					.HeightOverride(76.0f)
				]
			]
			// Lower-middle film caption & controls card
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Bottom)
			.Padding(FMargin(40.0f, 0.0f, 40.0f, 108.0f))
			[
				SNew(SBox)
				.MaxDesiredWidth(840.0f)
				[
					SNew(SBorder)
					.BorderImage(&SubtitlePanelBrush)
					.Padding(FMargin(36.0f, 24.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						[
							SAssignNew(EndEyebrowText, STextBlock)
							.Font(MakeATFont("Bold", 11.0f, 380))
							.ColorAndOpacity(ATCinematicPalette::BrassGold)
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						.Padding(FMargin(0.0f, 10.0f, 0.0f, 10.0f))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot()
							.AutoWidth()
							.VAlign(VAlign_Center)
							[
								SNew(SBox)
								.WidthOverride(110.0f)
								.HeightOverride(1.0f)
								[
									SNew(SImage)
									.Image(&BrassHairlineBrush)
								]
							]
							+ SHorizontalBox::Slot()
							.AutoWidth()
							.VAlign(VAlign_Center)
							.Padding(FMargin(14.0f, 0.0f))
							[
								SNew(STextBlock)
								.Font(MakeATFont("Regular", 10.0f, 0))
								.ColorAndOpacity(ATCinematicPalette::BrassGold)
								.Text(FText::FromString(TEXT("\u25c6")))
							]
							+ SHorizontalBox::Slot()
							.AutoWidth()
							.VAlign(VAlign_Center)
							[
								SNew(SBox)
								.WidthOverride(110.0f)
								.HeightOverride(1.0f)
								[
									SNew(SImage)
									.Image(&BrassHairlineBrush)
								]
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						[
							SAssignNew(EndHeadingText, STextBlock)
							.Font(MakeATFont("Light", 24.0f, 220))
							.ColorAndOpacity(ATCinematicPalette::WarmIvory)
							.Justification(ETextJustify::Center)
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						.Padding(FMargin(0.0f, 8.0f, 0.0f, 0.0f))
						[
							SAssignNew(EndSubtitleText, STextBlock)
							.Font(MakeATFont("Regular", 12.5f, 180))
							.ColorAndOpacity(ATCinematicPalette::MutedSilver)
							.Justification(ETextJustify::Center)
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						.Padding(FMargin(0.0f, 12.0f, 0.0f, 18.0f))
						[
							SAssignNew(EndEpigraphText, STextBlock)
							.Font(MakeATFont("Italic", 13.0f, 20))
							.ColorAndOpacity(FLinearColor(0.92f, 0.87f, 0.74f, 0.96f))
							.AutoWrapText(true)
							.Justification(ETextJustify::Center)
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
						[
							SAssignNew(EndProgressTrackBox, SBox)
							.WidthOverride(360.0f)
							.HeightOverride(4.0f)
							.Visibility(EVisibility::Collapsed)
							[
								SAssignNew(EndProgressBar, SProgressBar)
								.Style(&ATProgressBarStyle)
								.FillColorAndOpacity(FLinearColor::White)
								.BorderPadding(FVector2D::ZeroVector)
								.Percent(0.0f)
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
						[
							SAssignNew(InterludeReadyStatusText, STextBlock)
							.Font(MakeATFont("Bold", 10.0f, 140))
							.ColorAndOpacity(ATCinematicPalette::KaelAccent)
							.Justification(ETextJustify::Center)
							.Visibility(EVisibility::Collapsed)
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot()
							.AutoWidth()
							.Padding(FMargin(0.0f, 0.0f, 12.0f, 0.0f))
							[
								SAssignNew(NextBeatButtonBox, SBox)
								.Visibility(EVisibility::Collapsed)
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleNextBeatClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 10.5f, 150))
										.ColorAndOpacity(ATCinematicPalette::BrassGold)
										.Text(FText::FromString(TEXT("SONRAK\u0130 SAHNE   [SPACE]")))
									]
								]
							]
							+ SHorizontalBox::Slot()
							.AutoWidth()
							[
								SAssignNew(ContinueButtonBox, SBox)
								.Visibility(EVisibility::Collapsed)
								[
									SAssignNew(ContinuePrimaryButton, SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleContinueChapterClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 10.5f, 160))
										.ColorAndOpacity(ATCinematicPalette::WarmIvory)
										.Text(FText::FromString(TEXT("B\u00d6L\u00dcME GE\u00c7 / ATLA   \u2192   [ENTER]")))
									]
								]
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						[
							SAssignNew(RetryButtonBox, SBox)
							.Visibility(EVisibility::Collapsed)
							[
								SAssignNew(RetryPrimaryButton, SButton)
								.ButtonStyle(&BrassOutlineButtonStyle)
								.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleRetryDecisionClicked))
								[
									SNew(STextBlock)
									.Font(MakeATFont("Bold", 11.0f, 180))
									.ColorAndOpacity(ATCinematicPalette::WarmIvory)
									.Text(FText::FromString(TEXT("SON KONTROL NOKTASINDAN TEKRAR DENE   [R]")))
								]
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						[
							SAssignNew(CreditsButtonBox, SBox)
							.Visibility(EVisibility::Collapsed)
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot()
								.AutoWidth()
								.Padding(FMargin(0.0f, 0.0f, 12.0f, 0.0f))
								[
									SAssignNew(CreditsMenuButton, SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleReturnToMainMenuClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 11.0f, 160))
										.ColorAndOpacity(ATCinematicPalette::WarmIvory)
										.Text(FText::FromString(TEXT("ANA MEN\u00dcYE D\u00d6N   [ESC]")))
									]
								]
								+ SHorizontalBox::Slot()
								.AutoWidth()
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleQuitClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 11.0f, 160))
										.ColorAndOpacity(ATCinematicPalette::MutedSilver)
										.Text(FText::FromString(TEXT("OYUNDAN \u00c7IK")))
									]
								]
							]
						]
					]
				]
			]
		]

		// ============================================================
		// 9. ESC PAUSE MENU OVERLAY
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(PauseMenuOverlayRoot, SOverlay)
			.Visibility(EVisibility::Collapsed)
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(&DimScrimBrush)
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.WidthOverride(420.0f)
				[
					SNew(SBorder)
					.BorderImage(&ObsidianCardBrush)
					.Padding(FMargin(32.0f, 28.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						[
							SNew(STextBlock)
							.Font(MakeATFont("Bold", 10.5f, 340))
							.ColorAndOpacity(ATCinematicPalette::BrassGold)
							.Text(FText::FromString(TEXT("A P A R T   T O G E T H E R")))
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.HAlign(HAlign_Center)
						.Padding(FMargin(0.0f, 6.0f, 0.0f, 16.0f))
						[
							SNew(STextBlock)
							.Font(MakeATFont("Light", 20.0f, 200))
							.ColorAndOpacity(ATCinematicPalette::WarmIvory)
							.Text(FText::FromString(TEXT("OYUN DURAKLATILDI")))
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
						[
							SAssignNew(PausePrimaryButton, SButton)
							.ButtonStyle(&BrassOutlineButtonStyle)
							.HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleResumeClicked))
							[
								SNew(STextBlock)
								.Font(MakeATFont("Bold", 11.5f, 160))
								.ColorAndOpacity(ATCinematicPalette::WarmIvory)
								.Text(FText::FromString(TEXT("DEVAM ET")))
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
						[
							SNew(SButton)
							.ButtonStyle(&BrassOutlineButtonStyle)
							.HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleOpenSettingsFromPauseClicked))
							[
								SNew(STextBlock)
								.Font(MakeATFont("Bold", 11.5f, 160))
								.ColorAndOpacity(ATCinematicPalette::WarmIvory)
								.Text(FText::FromString(TEXT("AYARLAR")))
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
						[
							SNew(SButton)
							.ButtonStyle(&BrassOutlineButtonStyle)
							.HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleRestartChapterClicked))
							[
								SNew(STextBlock)
								.Font(MakeATFont("Bold", 11.5f, 160))
								.ColorAndOpacity(ATCinematicPalette::WarmIvory)
								.Text(FText::FromString(TEXT("B\u00d6L\u00dcM\u00dc YEN\u0130DEN BA\u015eLAT")))
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
						[
							SNew(SButton)
							.ButtonStyle(&BrassOutlineButtonStyle)
							.HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleReturnToMainMenuClicked))
							[
								SNew(STextBlock)
								.Font(MakeATFont("Bold", 11.5f, 160))
								.ColorAndOpacity(ATCinematicPalette::MutedSilver)
								.Text(FText::FromString(TEXT("ANA MEN\u00dcYE D\u00d6N")))
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SNew(SButton)
							.ButtonStyle(&BrassOutlineButtonStyle)
							.HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleQuitClicked))
							[
								SNew(STextBlock)
								.Font(MakeATFont("Bold", 11.5f, 160))
								.ColorAndOpacity(ATCinematicPalette::CoreAccent)
								.Text(FText::FromString(TEXT("OYUNDAN \u00c7IK")))
							]
						]
					]
				]
			]
		]

		// ============================================================
		// 10. ATMOSPHERIC MAIN MENU OVERLAY
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(MainMenuOverlayRoot, SOverlay)
			.Visibility(EVisibility::Collapsed)
			.Clipping(EWidgetClipping::ClipToBounds)
			// Animated Key-Art Backdrop (ScaleToFill preserves 16:9 key-art ratio on all aspect ratios)
			+ SOverlay::Slot()
			.HAlign(HAlign_Fill)
			.VAlign(VAlign_Fill)
			[
				SNew(SScaleBox)
				.Stretch(EStretch::ScaleToFill)
				[
					SAssignNew(MainMenuBackdropImage, SImage)
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.Image(&CineCh01Brush)
				]
			]
			// Obsidian Vignette Scrim
			+ SOverlay::Slot()
			[
				SNew(SBorder)
				.BorderImage(&CurtainBrush)
				.BorderBackgroundColor(FLinearColor(0.014f, 0.017f, 0.024f, 0.56f))
			]
			// Left-aligned Title & Menu Column
			+ SOverlay::Slot()
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Center)
			.Padding(FMargin(88.0f, 0.0f, 0.0f, 0.0f))
			[
				SNew(SSafeZone)
				.PadLeft(true)
				.PadTop(false)
				.PadRight(false)
				.PadBottom(false)
				[
					SAssignNew(MainMenuColumnBox, SBox)
					.WidthOverride(440.0f)
				[
					SNew(SBorder)
					.BorderImage(&ObsidianCardBrush)
					.Padding(FMargin(34.0f, 32.0f))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SNew(STextBlock)
							.Font(MakeATFont("Bold", 10.5f, 360))
							.ColorAndOpacity(ATCinematicPalette::BrassGold)
							.Text(FText::FromString(TEXT("\u0130K\u0130 D\u00dcNYA   \u00b7   TEK B\u0130R YANKI")))
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(0.0f, 10.0f, 0.0f, 6.0f))
						[
							SNew(STextBlock)
							.Font(MakeATFont("Light", 28.0f, 240))
							.ColorAndOpacity(ATCinematicPalette::WarmIvory)
							.Text(FText::FromString(TEXT("APART TOGETHER")))
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(FMargin(0.0f, 0.0f, 0.0f, 22.0f))
						[
							SNew(SBox)
							.WidthOverride(220.0f)
							.HeightOverride(1.5f)
							[
								SNew(SImage)
								.Image(&BrassHairlineBrush)
							]
						]
						// Primary Nav Buttons
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SAssignNew(MainMenuNavBox, SBox)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
								[
									SAssignNew(MainMenuPrimaryButton, SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleStartSoloClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 12.0f, 180))
										.ColorAndOpacity(ATCinematicPalette::KaelAccent)
										.Text(FText::FromString(TEXT("OYUNA BA\u015eLA")))
									]
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleOpenCoopClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 11.5f, 160))
										.ColorAndOpacity(ATCinematicPalette::WarmIvory)
										.Text(FText::FromString(TEXT("2 K\u0130\u015e\u0130L\u0130K CO-OP (ODA KUR / KATIL)")))
									]
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleOpenChaptersClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 11.5f, 160))
										.ColorAndOpacity(ATCinematicPalette::WarmIvory)
										.Text(FText::FromString(TEXT("B\u00d6L\u00dcMLER")))
									]
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleOpenSettingsFromMainClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 11.5f, 160))
										.ColorAndOpacity(ATCinematicPalette::WarmIvory)
										.Text(FText::FromString(TEXT("AYARLAR")))
									]
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleQuitClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 11.5f, 160))
										.ColorAndOpacity(ATCinematicPalette::CoreAccent)
										.Text(FText::FromString(TEXT("\u00c7IKI\u015e")))
									]
								]
							]
						]
						// Co-op Sub-Panel
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SAssignNew(MainMenuCoopBox, SBox)
							.Visibility(EVisibility::Collapsed)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleHostCoopClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 11.5f, 160))
										.ColorAndOpacity(ATCinematicPalette::KaelAccent)
										.Text(FText::FromString(TEXT("ODA KUR (EIREN / HOST)")))
									]
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 4.0f, 0.0f, 6.0f))
								[
									SNew(STextBlock)
									.Font(MakeATFont("Regular", 10.0f, 60))
									.ColorAndOpacity(ATCinematicPalette::MutedSilver)
									.Text(FText::FromString(TEXT("SUNUCU IP ADRES\u0130 (KATILMAK \u0130\u00c7\u0130N):")))
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
								[
									SNew(SBorder)
									.BorderImage(&KeycapBadgeBrush)
									.Padding(FMargin(10.0f, 6.0f))
									[
										SAssignNew(CoopIPTextBox, SEditableTextBox)
										.Text(FText::FromString(TEXT("127.0.0.1")))
										.Font(MakeATFont("Regular", 12.0f, 40))
									]
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleJoinCoopClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 11.5f, 160))
										.ColorAndOpacity(ATCinematicPalette::EirenAccent)
										.Text(FText::FromString(TEXT("ODAYA KATIL (KAEL / JOIN)")))
									]
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
								[
									SAssignNew(CoopStatusBannerText, STextBlock)
									.Font(MakeATFont("Bold", 9.5f, 40))
									.ColorAndOpacity(ATCinematicPalette::CoreAccent)
									.AutoWrapText(true)
									.Visibility(EVisibility::Collapsed)
								]
								+ SVerticalBox::Slot()
								.AutoHeight()
								[
									SNew(SButton)
									.ButtonStyle(&BrassOutlineButtonStyle)
									.HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleBackToMainNavClicked))
									[
										SNew(STextBlock)
										.Font(MakeATFont("Bold", 10.5f, 140))
										.ColorAndOpacity(ATCinematicPalette::MutedSilver)
										.Text(FText::FromString(TEXT("\u2190   GER\u0130")))
									]
								]
							]
						]
						// Chapters Sub-Panel
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SAssignNew(MainMenuChaptersBox, SBox)
							.Visibility(EVisibility::Collapsed)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
								[
									SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleChapterSelectClicked, 1))
									[ SAssignNew(ChapterSelectTitleTexts[0], STextBlock).Font(MakeATFont("Bold", 11.0f, 140)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("I  \u00b7  UYANI\u015e"))) ]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
								[
									SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleChapterSelectClicked, 2))
									[ SAssignNew(ChapterSelectTitleTexts[1], STextBlock).Font(MakeATFont("Bold", 11.0f, 140)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("II  \u00b7  D\u0130\u015eL\u0130 SALONU"))) ]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
								[
									SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleChapterSelectClicked, 3))
									[ SAssignNew(ChapterSelectTitleTexts[2], STextBlock).Font(MakeATFont("Bold", 11.0f, 140)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("III  \u00b7  SESLER LAB\u0130RENT\u0130"))) ]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
								[
									SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleChapterSelectClicked, 4))
									[ SAssignNew(ChapterSelectTitleTexts[3], STextBlock).Font(MakeATFont("Bold", 11.0f, 140)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("IV  \u00b7  AYIRAN MAK\u0130NE"))) ]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
								[
									SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleChapterSelectClicked, 5))
									[ SAssignNew(ChapterSelectTitleTexts[4], STextBlock).Font(MakeATFont("Bold", 11.0f, 140)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("V  \u00b7  SON AKTARIM"))) ]
								]
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
									.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleBackToMainNavClicked))
									[ SNew(STextBlock).Font(MakeATFont("Bold", 10.5f, 140)).ColorAndOpacity(ATCinematicPalette::MutedSilver).Text(FText::FromString(TEXT("\u2190   GER\u0130"))) ]
								]
							]
						]
					]
				]
				]
			]
		]

		// ============================================================
		// 11. SHARED LIVE SETTINGS PANEL (SENSITIVITY / AUDIO MIX / GFX / ACCESSIBILITY)
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(SettingsOverlayRoot, SBorder)
			.BorderImage(&DimScrimBrush)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			.Visibility(EVisibility::Collapsed)
			[
				SNew(SBorder)
				.BorderImage(&ObsidianCardBrush)
				.Padding(FMargin(28.0f, 20.0f))
				[
					SNew(SBox)
					.WidthOverride(520.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Font(MakeATFont("Bold", 10.5f, 320))
						.ColorAndOpacity(ATCinematicPalette::BrassGold)
						.Text(FText::FromString(TEXT("S \u0130 S T E M   A Y A R L A R I")))
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 12.0f, 0.0f, 4.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ SNew(STextBlock).Font(MakeATFont("Regular", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("Fare Hassasiyeti"))) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ SAssignNew(SensValueText, STextBlock).Font(MakeATFont("Bold", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::KaelAccent).Text(FText::FromString(TEXT("1.00x"))) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustSensitivityClicked, -0.15f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("-"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SBox).HeightOverride(8.0f)
							[
								SAssignNew(SensProgressBar, SProgressBar)
								.Style(&ATProgressBarStyle)
								.FillColorAndOpacity(FLinearColor::White)
								.BorderPadding(FVector2D::ZeroVector)
								.Percent(0.32f)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustSensitivityClicked, 0.15f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("+"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 4.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ SNew(STextBlock).Font(MakeATFont("Regular", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("Ana Ses Seviyesi"))) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ SAssignNew(VolValueText, STextBlock).Font(MakeATFont("Bold", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::KaelAccent).Text(FText::FromString(TEXT("%85"))) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustVolumeClicked, -0.10f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("-"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SBox).HeightOverride(8.0f)
							[
								SAssignNew(VolProgressBar, SProgressBar)
								.Style(&ATProgressBarStyle)
								.FillColorAndOpacity(FLinearColor::White)
								.BorderPadding(FVector2D::ZeroVector)
								.Percent(0.85f)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustVolumeClicked, 0.10f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("+"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 4.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ SNew(STextBlock).Font(MakeATFont("Regular", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("M\u00fczik Seviyesi"))) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ SAssignNew(MusicVolValueText, STextBlock).Font(MakeATFont("Bold", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::KaelAccent).Text(FText::FromString(TEXT("%80"))) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustMusicVolumeClicked, -0.10f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("-"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SBox).HeightOverride(8.0f)
							[
								SAssignNew(MusicVolProgressBar, SProgressBar)
								.Style(&ATProgressBarStyle)
								.FillColorAndOpacity(FLinearColor::White)
								.BorderPadding(FVector2D::ZeroVector)
								.Percent(0.80f)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustMusicVolumeClicked, 0.10f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("+"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 4.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ SNew(STextBlock).Font(MakeATFont("Regular", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("Efekt (SFX) Seviyesi"))) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ SAssignNew(SFXVolValueText, STextBlock).Font(MakeATFont("Bold", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::KaelAccent).Text(FText::FromString(TEXT("%100"))) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustSFXVolumeClicked, -0.10f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("-"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SBox).HeightOverride(8.0f)
							[
								SAssignNew(SFXVolProgressBar, SProgressBar)
								.Style(&ATProgressBarStyle)
								.FillColorAndOpacity(FLinearColor::White)
								.BorderPadding(FVector2D::ZeroVector)
								.Percent(1.0f)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustSFXVolumeClicked, 0.10f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("+"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 4.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ SNew(STextBlock).Font(MakeATFont("Regular", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("Ortam (Ambient) Sesi"))) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ SAssignNew(AmbientVolValueText, STextBlock).Font(MakeATFont("Bold", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::KaelAccent).Text(FText::FromString(TEXT("%90"))) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustAmbientVolumeClicked, -0.10f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("-"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SBox).HeightOverride(8.0f)
							[
								SAssignNew(AmbientVolProgressBar, SProgressBar)
								.Style(&ATProgressBarStyle)
								.FillColorAndOpacity(FLinearColor::White)
								.BorderPadding(FVector2D::ZeroVector)
								.Percent(0.90f)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(8.0f, 0.0f, 0.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleAdjustAmbientVolumeClicked, 0.10f))
							[ SNew(STextBlock).Font(MakeATFont("Bold", 12.0f, 0)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("+"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 4.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ SNew(STextBlock).Font(MakeATFont("Regular", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("Bulmaca Zorlu\u011fu"))) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 8.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleSelectDifficultyClicked, 0))
							[ SAssignNew(DiffEasyText, STextBlock).Font(MakeATFont("Bold", 9.5f, 100)).ColorAndOpacity(ATCinematicPalette::MutedSilver).Text(FText::FromString(TEXT("KOLAY"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleSelectDifficultyClicked, 1))
							[ SAssignNew(DiffNormalText, STextBlock).Font(MakeATFont("Bold", 9.5f, 100)).ColorAndOpacity(ATCinematicPalette::KaelAccent).Text(FText::FromString(TEXT("NORMAL"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleSelectDifficultyClicked, 2))
							[ SAssignNew(DiffHardText, STextBlock).Font(MakeATFont("Bold", 9.5f, 100)).ColorAndOpacity(ATCinematicPalette::MutedSilver).Text(FText::FromString(TEXT("ZOR"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 4.0f, 0.0f, 6.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[ SNew(STextBlock).Font(MakeATFont("Regular", 11.0f, 40)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("Grafik Kalitesi"))) ]
						+ SHorizontalBox::Slot().AutoWidth()
						[ SAssignNew(GfxPresetText, STextBlock).Font(MakeATFont("Bold", 10.5f, 60)).ColorAndOpacity(ATCinematicPalette::EirenAccent).Text(FText::FromString(TEXT("ORTA (\u00d6NER\u0130LEN)"))) ]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleSelectGraphicsPresetClicked, 0))
							[ SAssignNew(GfxLowText, STextBlock).Font(MakeATFont("Bold", 9.5f, 100)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("D\u00dc\u015e\u00dcK"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleSelectGraphicsPresetClicked, 1))
							[ SAssignNew(GfxMedText, STextBlock).Font(MakeATFont("Bold", 9.5f, 100)).ColorAndOpacity(ATCinematicPalette::KaelAccent).Text(FText::FromString(TEXT("ORTA"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleSelectGraphicsPresetClicked, 2))
							[ SAssignNew(GfxHighText, STextBlock).Font(MakeATFont("Bold", 9.5f, 100)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("Y\u00dcKSEK"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 2.0f, 0.0f, 6.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleToggleReduceMotionClicked))
							[ SAssignNew(ReduceMotionValueText, STextBlock).Font(MakeATFont("Bold", 9.0f, 60)).ColorAndOpacity(ATCinematicPalette::MutedSilver).Text(FText::FromString(TEXT("HAREKET AZALT: KAPALI"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleToggleInvertYClicked))
							[ SAssignNew(InvertYValueText, STextBlock).Font(MakeATFont("Bold", 9.0f, 60)).ColorAndOpacity(ATCinematicPalette::MutedSilver).Text(FText::FromString(TEXT("Y-TERS: KAPALI"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0.0f, 0.0f, 8.0f, 0.0f))
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleToggleWalkieModeClicked))
							[ SAssignNew(WalkieModeValueText, STextBlock).Font(MakeATFont("Bold", 9.0f, 60)).ColorAndOpacity(ATCinematicPalette::MutedSilver).Text(FText::FromString(TEXT("TELS\u0130Z: BASILI TUT"))) ]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(SButton).ButtonStyle(&BrassOutlineButtonStyle).HAlign(HAlign_Center)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleToggleLargeSubtitlesClicked))
							[ SAssignNew(LargeSubValueText, STextBlock).Font(MakeATFont("Bold", 9.0f, 60)).ColorAndOpacity(ATCinematicPalette::MutedSilver).Text(FText::FromString(TEXT("ALTYAZI: STANDART"))) ]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SAssignNew(SettingsPrimaryButton, SButton).ButtonStyle(&BrassOutlineButtonStyle)
						.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleCloseSettingsClicked))
						[ SNew(STextBlock).Font(MakeATFont("Bold", 11.0f, 160)).ColorAndOpacity(ATCinematicPalette::WarmIvory).Text(FText::FromString(TEXT("GER\u0130 D\u00d6N"))) ]
					]
				]
				]
			]
		];
}

void UATCinematicUIWidget::InitializeForController(AATPlayerController* InController)
{
	if (!InController || (bBoundToController && OwningATController.Get() == InController))
	{
		return;
	}

	OwningATController = InController;
	bBoundToController = true;

	InController->OnActiveRoleChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleActiveRoleChanged);
	InController->OnWalkieTransmittingUI.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleWalkieTransmitting);
	InController->OnFocusedPromptUI.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleFocusedPrompt);
	InController->OnNotebookDataUI.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleNotebookData);

	if (const AATPlayerBase* ATPlayer = Cast<AATPlayerBase>(InController->GetPawn()))
	{
		HandleActiveRoleChanged(ATPlayer->GetPlayerRole());
		HandleNotebookData(ATPlayer->GetNotebookComponent());
	}

	if (InController->ShouldShowMainMenuOnStart())
	{
		OpenMainMenu();
	}
}

void UATCinematicUIWidget::NativeConstruct()
{
	Super::NativeConstruct();

	LoadUITexturesIfNeeded();
	DetectCurrentChapterIntro();
	TryBindGameState();
	RefreshRoleMedallion();
	RefreshSettingsDisplay();
	RefreshSubtitleStyle();

	if (bMainMenuVisible && MainMenuOverlayRoot.IsValid())
	{
		OpenMainMenu();
	}

	if (!bHoverAudioInitialized && !HasAnyFlags(RF_ClassDefaultObject))
	{
		if (USoundBase* HoverCue = UATAudioSubsystem::GetOrLoadSoundCached(this, TEXT("/Game/Free_Sounds_Pack/cue/Interface_1-1_Cue.Interface_1-1_Cue")))
		{
			bHoverAudioInitialized = true;
			FSlateSound HoverSlateSound;
			HoverSlateSound.SetResourceObject(HoverCue);
			BrassOutlineButtonStyle.SetHoveredSound(HoverSlateSound);
		}
	}

	if (UWorld* World = GetWorld())
	{
		if (UATGameInstance* GI = Cast<UATGameInstance>(World->GetGameInstance()))
		{
			NetworkErrorDelegateHandle = GI->OnNetworkErrorMessage().AddUObject(this, &UATCinematicUIWidget::HandleNetworkErrorMessage);
			if (!GI->GetLastNetworkErrorMessage().IsEmpty())
			{
				HandleNetworkErrorMessage(GI->GetLastNetworkErrorMessage());
			}
		}
	}
}

void UATCinematicUIWidget::NativeDestruct()
{
	if (NetworkErrorDelegateHandle.IsValid())
	{
		if (const UWorld* World = GetWorld())
		{
			if (UATGameInstance* GI = Cast<UATGameInstance>(World->GetGameInstance()))
			{
				GI->OnNetworkErrorMessage().Remove(NetworkErrorDelegateHandle);
			}
		}
		NetworkErrorDelegateHandle.Reset();
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BindGameStateTimerHandle);
	}

	if (AATGameState* GS = BoundGameState.Get())
	{
		GS->OnDialogueBroadcast.RemoveDynamic(this, &UATCinematicUIWidget::HandleDialogueBroadcast);
		GS->OnRadioSignalBroadcast.RemoveDynamic(this, &UATCinematicUIWidget::HandleRadioSignalBroadcast);
		GS->OnChapter1StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter1StageChanged);
		GS->OnChapter2StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter2StageChanged);
		GS->OnChapter3StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter3StageChanged);
		GS->OnChapter4StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter4StageChanged);
		GS->OnChapter5StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter5StageChanged);
		GS->OnCh05FinaleCreditsReady.RemoveDynamic(this, &UATCinematicUIWidget::HandleCh05FinaleCreditsReady);
		GS->OnInterludeReadyChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleInterludeReadyChanged);
	}
	BoundGameState.Reset();

	if (bBoundToController && OwningATController.IsValid())
	{
		AATPlayerController* PC = OwningATController.Get();
		PC->OnActiveRoleChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleActiveRoleChanged);
		PC->OnWalkieTransmittingUI.RemoveDynamic(this, &UATCinematicUIWidget::HandleWalkieTransmitting);
		PC->OnFocusedPromptUI.RemoveDynamic(this, &UATCinematicUIWidget::HandleFocusedPrompt);
		PC->OnNotebookDataUI.RemoveDynamic(this, &UATCinematicUIWidget::HandleNotebookData);
		bBoundToController = false;
	}

	Super::NativeDestruct();
}

void UATCinematicUIWidget::ReleaseSlateResources(bool bReleaseChildren)
{
	RoleCardBorder.Reset();
	RolePortraitBox.Reset();
	RoleNameText.Reset();
	RoleSubText.Reset();
	RoleStatusText.Reset();
	HUDExtraStatusText.Reset();
	StaminaProgressBar.Reset();
	KeyLegendText.Reset();
	IntroBannerContainer.Reset();
	IntroChapterEyebrowText.Reset();
	IntroChapterTitleText.Reset();
	ReticleDotImage.Reset();
	InteractPromptContainer.Reset();
	InteractPromptText.Reset();
	TensionContainer.Reset();
	TensionLabelText.Reset();
	TensionFillBar.Reset();
	SubtitleContainer.Reset();
	SpeakerAccentBar.Reset();
	SpeakerPortraitBox.Reset();
	SpeakerNameText.Reset();
	DialogueBodyText.Reset();
	NotebookOverlayRoot.Reset();
	NotebookListScroll.Reset();
	NotebookDetailTitleText.Reset();
	NotebookDetailSymbolText.Reset();
	NotebookDetailBodyText.Reset();
	NotebookShareButtonBox.Reset();
	CinematicOverlayRoot.Reset();
	CinematicArtworkImage.Reset();
	CinematicCurtainBorder.Reset();
	CinematicLetterboxTop.Reset();
	CinematicLetterboxBottom.Reset();
	EndEyebrowText.Reset();
	EndHeadingText.Reset();
	EndSubtitleText.Reset();
	EndEpigraphText.Reset();
	EndProgressTrackBox.Reset();
	EndProgressBar.Reset();
	InterludeReadyStatusText.Reset();
	NextBeatButtonBox.Reset();
	ContinueButtonBox.Reset();
	ContinuePrimaryButton.Reset();
	RetryButtonBox.Reset();
	RetryPrimaryButton.Reset();
	CreditsButtonBox.Reset();
	CreditsMenuButton.Reset();
	MainMenuOverlayRoot.Reset();
	MainMenuBackdropImage.Reset();
	MainMenuColumnBox.Reset();
	MainMenuNavBox.Reset();
	MainMenuPrimaryButton.Reset();
	MainMenuCoopBox.Reset();
	CoopStatusBannerText.Reset();
	MainMenuChaptersBox.Reset();
	for (TSharedPtr<STextBlock>& TextPtr : ChapterSelectTitleTexts)
	{
		TextPtr.Reset();
	}
	CoopIPTextBox.Reset();
	PauseMenuOverlayRoot.Reset();
	PausePrimaryButton.Reset();
	SettingsOverlayRoot.Reset();
	SettingsPrimaryButton.Reset();
	SensValueText.Reset();
	SensProgressBar.Reset();
	VolValueText.Reset();
	VolProgressBar.Reset();
	MusicVolValueText.Reset();
	MusicVolProgressBar.Reset();
	SFXVolValueText.Reset();
	SFXVolProgressBar.Reset();
	AmbientVolValueText.Reset();
	AmbientVolProgressBar.Reset();
	GfxPresetText.Reset();
	GfxLowText.Reset();
	GfxMedText.Reset();
	GfxHighText.Reset();
	DiffEasyText.Reset();
	DiffNormalText.Reset();
	DiffHardText.Reset();
	ReduceMotionValueText.Reset();
	InvertYValueText.Reset();
	WalkieModeValueText.Reset();
	LargeSubValueText.Reset();
	NotebookEntryButtons.Reset();
	NotebookEntryTexts.Reset();

	Super::ReleaseSlateResources(bReleaseChildren);
}

void UATCinematicUIWidget::TryBindGameState()
{
	CheckAndBindCurrentGameState();

	if (!BoundGameState.IsValid())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(BindGameStateTimerHandle, this, &UATCinematicUIWidget::TryBindGameState, 0.2f, false);
		}
	}
}

void UATCinematicUIWidget::CheckAndBindCurrentGameState()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	AATGameState* CurrentGS = World->GetGameState<AATGameState>();
	AATGameState* PrevGS = BoundGameState.Get();
	if (!CurrentGS || CurrentGS == PrevGS)
	{
		return;
	}

	const bool bSwitchedWorld = (PrevGS != nullptr) || BoundGameState.IsStale();
	if (PrevGS)
	{
		PrevGS->OnDialogueBroadcast.RemoveDynamic(this, &UATCinematicUIWidget::HandleDialogueBroadcast);
		PrevGS->OnRadioSignalBroadcast.RemoveDynamic(this, &UATCinematicUIWidget::HandleRadioSignalBroadcast);
		PrevGS->OnChapter1StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter1StageChanged);
		PrevGS->OnChapter2StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter2StageChanged);
		PrevGS->OnChapter3StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter3StageChanged);
		PrevGS->OnChapter4StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter4StageChanged);
		PrevGS->OnChapter5StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter5StageChanged);
		PrevGS->OnCh05FinaleCreditsReady.RemoveDynamic(this, &UATCinematicUIWidget::HandleCh05FinaleCreditsReady);
		PrevGS->OnInterludeReadyChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleInterludeReadyChanged);
	}

	BoundGameState = CurrentGS;
	CurrentGS->OnDialogueBroadcast.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleDialogueBroadcast);
	CurrentGS->OnRadioSignalBroadcast.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleRadioSignalBroadcast);
	CurrentGS->OnChapter1StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter1StageChanged);
	CurrentGS->OnChapter2StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter2StageChanged);
	CurrentGS->OnChapter3StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter3StageChanged);
	CurrentGS->OnChapter4StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter4StageChanged);
	CurrentGS->OnChapter5StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter5StageChanged);
	CurrentGS->OnCh05FinaleCreditsReady.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleCh05FinaleCreditsReady);
	CurrentGS->OnInterludeReadyChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleInterludeReadyChanged);

	if (bSwitchedWorld)
	{
		bChapterEndVisible = false;
		bBadEndingVisible = false;
		bCreditsVisible = false;
		bInterludeAutoTraveled = false;
		ActiveInterludeBeats.Reset();
		CinematicCurtainAlpha = 0.0f;
		SubtitleTimeRemaining = 0.0f;
		SubtitleAlpha = 0.0f;
		if (CinematicOverlayRoot.IsValid() && !bMainMenuVisible)
		{
			CinematicOverlayRoot->SetVisibility(EVisibility::Collapsed);
		}
		if (InterludeReadyStatusText.IsValid())
		{
			InterludeReadyStatusText->SetVisibility(EVisibility::Collapsed);
		}
		PurgeLegacyPrototypeWidgets();
		UpdateInputModeForOverlays();

		if (!bMainMenuVisible)
		{
			DetectCurrentChapterIntro();
		}
		if (AATPlayerController* PC = OwningATController.Get())
		{
			PC->RefreshChapterAmbientAudio();
		}
	}
}

void UATCinematicUIWidget::DetectCurrentChapterIntro()
{
	const UWorld* World = GetWorld();
	if (!World || !IntroBannerContainer.IsValid())
	{
		return;
	}

	const FString MapName = World->GetMapName();
	FString Eyebrow;
	FString Title;

	if (MapName.Contains(TEXT("Ch01")))
	{
		Eyebrow = TEXT("B\u00d6L\u00dcM   I");
		Title = TEXT("U Y A N I \u015e");
	}
	else if (MapName.Contains(TEXT("Ch02")))
	{
		Eyebrow = TEXT("B\u00d6L\u00dcM   II");
		Title = TEXT("D \u0130 \u015e L \u0130   S A L O N U");
	}
	else if (MapName.Contains(TEXT("Ch03")))
	{
		Eyebrow = TEXT("B\u00d6L\u00dcM   III");
		Title = TEXT("S E S L E R   L A B \u0130 R E N T \u0130");
	}
	else if (MapName.Contains(TEXT("Ch04")))
	{
		Eyebrow = TEXT("B\u00d6L\u00dcM   IV");
		Title = TEXT("A Y I R A N   M A K \u0130 N E");
	}
	else if (MapName.Contains(TEXT("Ch05")))
	{
		Eyebrow = TEXT("B\u00d6L\u00dcM   V");
		Title = TEXT("S O N   A K T A R I M");
	}
	else
	{
		IntroBannerContainer->SetVisibility(EVisibility::Collapsed);
		return;
	}

	if (IntroChapterEyebrowText.IsValid())
	{
		IntroChapterEyebrowText->SetText(FText::FromString(Eyebrow));
	}
	if (IntroChapterTitleText.IsValid())
	{
		IntroChapterTitleText->SetText(FText::FromString(Title));
	}

	IntroTimer = 0.0f;
	IntroBannerContainer->SetRenderOpacity(0.0f);
	IntroBannerContainer->SetVisibility(EVisibility::HitTestInvisible);
}

void UATCinematicUIWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	CheckAndBindCurrentGameState();

	// 1. Chapter Intro Banner Fade (0..1s in, 1..4s hold, 4..5.2s out)
	if (IntroTimer >= 0.0f && IntroBannerContainer.IsValid())
	{
		IntroTimer += InDeltaTime;
		float Alpha = 0.0f;
		if (IntroTimer < 1.0f)
		{
			Alpha = FMath::InterpEaseOut(0.0f, 1.0f, IntroTimer / 1.0f, 2.0f);
		}
		else if (IntroTimer < 4.0f)
		{
			Alpha = 1.0f;
		}
		else if (IntroTimer < IntroTotalDuration)
		{
			Alpha = FMath::InterpEaseIn(1.0f, 0.0f, (IntroTimer - 4.0f) / (IntroTotalDuration - 4.0f), 2.0f);
		}
		else
		{
			IntroTimer = -1.0f;
			IntroBannerContainer->SetVisibility(EVisibility::Collapsed);
		}

		if (IntroTimer >= 0.0f)
		{
			IntroBannerContainer->SetRenderOpacity(Alpha);
		}
	}

	// 2. Smooth Contextual Interaction Prompt Fade & Diegetic Reticle Focus Feedback
	if (InteractPromptContainer.IsValid())
	{
		const float TargetPromptAlpha = CurrentPromptText.IsEmpty() ? 0.0f : 1.0f;
		InteractPromptAlpha = FMath::FInterpTo(InteractPromptAlpha, TargetPromptAlpha, InDeltaTime, 14.0f);
		if (InteractPromptAlpha > 0.02f)
		{
			InteractPromptContainer->SetVisibility(EVisibility::HitTestInvisible);
			InteractPromptContainer->SetRenderOpacity(InteractPromptAlpha);
		}
		else
		{
			InteractPromptContainer->SetVisibility(EVisibility::Collapsed);
		}

		if (ReticleDotImage.IsValid())
		{
			const FLinearColor TargetReticleColor = FMath::Lerp(FLinearColor(0.95f, 0.93f, 0.88f, 0.72f), ATCinematicPalette::KaelAccent, InteractPromptAlpha);
			ReticleDotImage->SetColorAndOpacity(TargetReticleColor);
			ReticleDotImage->SetRenderTransform(FSlateRenderTransform(1.0f + 0.50f * InteractPromptAlpha));
		}
	}

	// 2b. Smooth 0.18s Overlay Fade-In (Pause / Settings / Notebook)
	const bool bAnyPanelOverlay = bPauseMenuVisible || bSettingsPanelVisible || bNotebookOpen;
	ModalOverlayFadeAlpha = bAnyPanelOverlay
		? FMath::Min(1.0f, ModalOverlayFadeAlpha + InDeltaTime * 5.6f)
		: 0.0f;
	if (bPauseMenuVisible && PauseMenuOverlayRoot.IsValid())
	{
		PauseMenuOverlayRoot->SetRenderOpacity(ModalOverlayFadeAlpha);
	}
	if (bSettingsPanelVisible && SettingsOverlayRoot.IsValid())
	{
		SettingsOverlayRoot->SetRenderOpacity(ModalOverlayFadeAlpha);
	}
	if (bNotebookOpen && NotebookOverlayRoot.IsValid())
	{
		NotebookOverlayRoot->SetRenderOpacity(ModalOverlayFadeAlpha);
	}

	// 3. Smooth Subtitle Fade + Queue Drain
	if (SubtitleContainer.IsValid())
	{
		if (SubtitleTimeRemaining > 0.0f)
		{
			SubtitleTimeRemaining = FMath::Max(0.0f, SubtitleTimeRemaining - InDeltaTime);
			SubtitleAlpha = FMath::Min(1.0f, SubtitleAlpha + InDeltaTime * 5.0f);
		}
		else if (!SubtitleQueue.IsEmpty())
		{
			const FATQueuedSubtitle NextSub = SubtitleQueue[0];
			SubtitleQueue.RemoveAt(0);
			DisplayDialogueImmediate(NextSub.SpeakerName, NextSub.DialogueLine, NextSub.Duration);
		}
		else
		{
			SubtitleAlpha = FMath::Max(0.0f, SubtitleAlpha - InDeltaTime * 2.2f);
		}

		if (SubtitleAlpha > 0.01f)
		{
			SubtitleContainer->SetVisibility(EVisibility::HitTestInvisible);
			SubtitleContainer->SetRenderOpacity(SubtitleAlpha);
		}
		else
		{
			SubtitleContainer->SetVisibility(EVisibility::Collapsed);
			LastSubtitleKey.Reset();
		}
	}

	// 4. Role Status Sync (Lantern state polling only when state flips)
	if (const AATPlayerController* PC = OwningATController.Get())
	{
		if (const AATPlayerBase* ATPlayer = Cast<AATPlayerBase>(PC->GetPawn()))
		{
			const bool bLantern = ATPlayer->IsLanternEnabled();
			if (bLantern != bLastLanternState)
			{
				bLastLanternState = bLantern;
				RefreshRoleMedallion();
			}

			// 5. Tension Bar (Ledge Hang / Steam Trap / Ch05 Overheat & Balance)
			if (TensionContainer.IsValid() && TensionLabelText.IsValid() && TensionFillBar.IsValid())
			{
				const AATGameState* GS = BoundGameState.IsValid()
					? BoundGameState.Get()
					: (GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr);

				if (ATPlayer->IsHangingOnLedge())
				{
					const float Ratio = FMath::Clamp(ATPlayer->GetLedgeRemainingRatio(), 0.0f, 1.0f);
					if (LastTensionDisplayMode != 1)
					{
						LastTensionDisplayMode = 1;
						TensionContainer->SetVisibility(EVisibility::HitTestInvisible);
						TensionLabelText->SetText(FText::FromString(TEXT("TUTUNMA G\u00dcC\u00dc   \u00b7   [SPACE / E: BIRAK]")));
					}
					TensionFillBar->SetPercent(Ratio);
				}
				else if (ATPlayer->IsInSteamTrap())
				{
					const float SteamRatio = FMath::Clamp(ATPlayer->GetSteamTrapRemainingRatio(), 0.0f, 1.0f);
					if (LastTensionDisplayMode != 2)
					{
						LastTensionDisplayMode = 2;
						TensionContainer->SetVisibility(EVisibility::HitTestInvisible);
						const bool bIsEiren = (ATPlayer->GetPlayerRole() == EATPlayerRole::Eiren);
						TensionLabelText->SetText(FText::FromString(bIsEiren
							? TEXT("BUHAR TUZA\u011eI AKT\u0130F   \u00b7   B\u00d6LME KODUNU KAEL'E \u0130LET")
							: TEXT("BUHAR TUZA\u011eI AKT\u0130F   \u00b7   TAHL\u0130YE VANASINI BULUN")));
					}
					TensionFillBar->SetPercent(SteamRatio);
				}
				else if (GS && GS->GetChapter5Stage() == EATChapter5Stage::FinalDecision)
				{
					const float RemSecs = GS->GetCh05RemainingOverheatSeconds();
					const int32 RemInt = FMath::Max(0, FMath::CeilToInt(RemSecs));
					const float BalFrac = FMath::Clamp(GS->GetCh05BalanceHoldProgress(), 0.0f, 1.0f);
					const int32 BalPct = FMath::RoundToInt(BalFrac * 100.0f);
					const int32 CombinedStateKey = 30000 + RemInt * 101 + BalPct;
					if (LastTensionDisplayMode != CombinedStateKey)
					{
						LastTensionDisplayMode = CombinedStateKey;
						TensionContainer->SetVisibility(EVisibility::HitTestInvisible);
						if (BalPct > 0)
						{
							TensionLabelText->SetText(FText::FromString(FString::Printf(
								TEXT("DENGE SENKRONU: %%%d   \u00b7   S\u00dcRE: %02d sn"),
								BalPct, RemInt)));
						}
						else
						{
							TensionLabelText->SetText(FText::FromString(FString::Printf(
								TEXT("\u00c7EK\u0130RDEK A\u015eIRI ISINMA: %02d sn"),
								RemInt)));
						}
					}
					TensionFillBar->SetPercent((BalPct > 0) ? BalFrac : FMath::Clamp(RemSecs / 90.0f, 0.0f, 1.0f));
				}
				else if (LastTensionDisplayMode != 0)
				{
					LastTensionDisplayMode = 0;
					TensionContainer->SetVisibility(EVisibility::Collapsed);
				}
			}

			// 5B. Stamina Bar, Battery, Carried Item & Lockout Status
			if (StaminaProgressBar.IsValid())
			{
				const float StaminaRatio = ATPlayer->GetStaminaRatio();
				StaminaProgressBar->SetPercent(StaminaRatio);
				StaminaProgressBar->SetVisibility(StaminaRatio < 0.99f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
			}
			if (HUDExtraStatusText.IsValid())
			{
				const AATGameState* GS = BoundGameState.IsValid()
					? BoundGameState.Get()
					: (GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr);

				TArray<FString> Parts;
				if (GS && GS->IsPuzzleLockedOut())
				{
					Parts.Add(FString::Printf(TEXT("K\u0130L\u0130TL\u0130: %d sn"),
						FMath::CeilToInt(GS->GetPuzzleLockoutRemainingSeconds())));
				}
				else if (GS && GS->GetActivePuzzleMistakes() > 0)
				{
					const FATDifficultyConfig DiffCfg = GS->GetDifficultyConfig();
					Parts.Add(FString::Printf(TEXT("HATA: %d/%d"),
						GS->GetActivePuzzleMistakes(), DiffCfg.MaxMistakesBeforeLockout));
				}

				if (ATPlayer->IsLanternBatteryDrainActive())
				{
					const int32 BatteryCells = FMath::CeilToInt(ATPlayer->GetLanternBattery());
					Parts.Add(FString::Printf(TEXT("P\u0130L: %d/3"), FMath::Clamp(BatteryCells, 0, 3)));
				}

				if (!ATPlayer->GetCarriedItemId().IsNone() && !ATPlayer->GetCarriedItemLabel().IsEmpty())
				{
					Parts.Add(FString::Printf(TEXT("E\u015eYA: %s"), *ATPlayer->GetCarriedItemLabel().ToString()));
				}

				const FString CombinedStatus = FString::Join(Parts, TEXT("  \u00b7  "));
				if (LastHUDExtraStatusKey != CombinedStatus)
				{
					LastHUDExtraStatusKey = CombinedStatus;
					if (CombinedStatus.IsEmpty())
					{
						HUDExtraStatusText->SetVisibility(EVisibility::Collapsed);
					}
					else
					{
						HUDExtraStatusText->SetText(FText::FromString(CombinedStatus));
						HUDExtraStatusText->SetVisibility(EVisibility::HitTestInvisible);
					}
				}
			}
		}
	}

	// 6. Chapter End Animated Film Interlude, Ken Burns & Progress
	if ((bChapterEndVisible || bBadEndingVisible || bCreditsVisible) && CinematicOverlayRoot.IsValid())
	{
		CinematicCurtainAlpha = FMath::Min(1.0f, CinematicCurtainAlpha + InDeltaTime * 2.4f);
		CinematicOverlayRoot->SetRenderOpacity(CinematicCurtainAlpha);

		if (CinematicCurtainBorder.IsValid())
		{
			const float CurtainBgAlpha = bCreditsVisible ? 0.50f : (bBadEndingVisible ? 0.86f : 0.24f);
			CinematicCurtainBorder->SetBorderBackgroundColor(FLinearColor(0.012f, 0.014f, 0.020f, CurtainBgAlpha));
		}

		if (bChapterEndVisible && ActiveInterludeBeats.IsValidIndex(CurrentInterludeBeatIndex))
		{
			CurrentBeatElapsed += InDeltaTime;
			ChapterEndAutoElapsed = FMath::Min(ChapterEndAutoTotal, ChapterEndAutoElapsed + InDeltaTime);

			const FATCinematicBeat& Beat = ActiveInterludeBeats[CurrentInterludeBeatIndex];
			const float BeatAlpha = FMath::Clamp(CurrentBeatElapsed / FMath::Max(0.1f, Beat.Duration), 0.0f, 1.0f);

			if (CinematicArtworkImage.IsValid())
			{
				const float Zoom = FMath::Lerp(Beat.ZoomStart, Beat.ZoomEnd, BeatAlpha);
				const FVector2D Pan = FMath::Lerp(Beat.PanStart, Beat.PanEnd, BeatAlpha);
				CinematicArtworkImage->SetRenderTransform(FSlateRenderTransform(Zoom, Pan));

				// Crisp entrance fade; hold full brightness for vivid animated scene clarity
				const float ImgFade = (CurrentBeatElapsed < 0.35f)
					? FMath::Lerp(0.35f, 1.0f, FMath::Clamp(CurrentBeatElapsed / 0.35f, 0.0f, 1.0f))
					: 1.0f;
				CinematicArtworkImage->SetRenderOpacity(ImgFade);
			}

			if (EndProgressBar.IsValid())
			{
				const float TotalFrac = FMath::Clamp(ChapterEndAutoElapsed / FMath::Max(0.1f, ChapterEndAutoTotal), 0.0f, 1.0f);
				EndProgressBar->SetPercent(TotalFrac);
			}

			if (CurrentBeatElapsed >= Beat.Duration)
			{
				if (CurrentInterludeBeatIndex + 1 < ActiveInterludeBeats.Num())
				{
					AdvanceInterludeBeat();
				}
				else if (!bInterludeAutoTraveled)
				{
					bInterludeAutoTraveled = true;
					if (AATPlayerController* PC = OwningATController.Get())
					{
						PC->RequestTravelToNextChapter();
					}
				}
			}
		}
		else if (bCreditsVisible && CinematicArtworkImage.IsValid())
		{
			MainMenuKenBurnsTime += InDeltaTime;
			const float Zoom = 1.05f + 0.05f * FMath::Sin(MainMenuKenBurnsTime * 0.22f);
			const FVector2D Pan(FMath::Sin(MainMenuKenBurnsTime * 0.15f) * 20.0f, FMath::Cos(MainMenuKenBurnsTime * 0.12f) * 10.0f);
			CinematicArtworkImage->SetRenderTransform(FSlateRenderTransform(Zoom, Pan));
			CinematicArtworkImage->SetRenderOpacity(0.95f);
		}
	}

	// 7. Main Menu Ambient Ken Burns Backdrop
	if (bMainMenuVisible && MainMenuBackdropImage.IsValid())
	{
		MainMenuKenBurnsTime += InDeltaTime;
		const float Zoom = 1.06f + 0.045f * FMath::Sin(MainMenuKenBurnsTime * 0.18f);
		const FVector2D Pan(FMath::Sin(MainMenuKenBurnsTime * 0.13f) * 26.0f, FMath::Cos(MainMenuKenBurnsTime * 0.10f) * 14.0f);
		MainMenuBackdropImage->SetRenderTransform(FSlateRenderTransform(Zoom, Pan));
	}
}

void UATCinematicUIWidget::RefreshRoleMedallion()
{
	if (!RoleNameText.IsValid() || !RoleSubText.IsValid() || !RoleStatusText.IsValid())
	{
		return;
	}

	if (CurrentRole == EATPlayerRole::Eiren)
	{
		RoleNameText->SetText(FText::FromString(TEXT("E I R E N")));
		RoleNameText->SetColorAndOpacity(ATCinematicPalette::EirenAccent);
		RoleSubText->SetText(FText::FromString(TEXT("ARKEOLOG")));
		ActiveRolePortraitBrush = EirenPortraitBrush;
		if (RolePortraitBox.IsValid())
		{
			RolePortraitBox->SetVisibility(EVisibility::Visible);
		}
		if (KeyLegendText.IsValid())
		{
#if !UE_BUILD_SHIPPING
			KeyLegendText->SetText(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [Tab / J] G\u00fcnl\u00fck   \u00b7   [F] Fener   \u00b7   [Q] Karakter   \u00b7   [P] Men\u00fc")));
#else
			KeyLegendText->SetText(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [Tab / J] G\u00fcnl\u00fck   \u00b7   [F] Fener   \u00b7   [ESC] Men\u00fc")));
#endif
		}
	}
	else if (CurrentRole == EATPlayerRole::Kael)
	{
		RoleNameText->SetText(FText::FromString(TEXT("K A E L")));
		RoleNameText->SetColorAndOpacity(ATCinematicPalette::KaelAccent);
		RoleSubText->SetText(FText::FromString(TEXT("M\u00dcHEND\u0130S")));
		ActiveRolePortraitBrush = KaelPortraitBrush;
		if (RolePortraitBox.IsValid())
		{
			RolePortraitBox->SetVisibility(EVisibility::Visible);
		}
		if (KeyLegendText.IsValid())
		{
#if !UE_BUILD_SHIPPING
			KeyLegendText->SetText(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [Q] Karakter   \u00b7   [P] Men\u00fc")));
#else
			KeyLegendText->SetText(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [ESC] Men\u00fc")));
#endif
		}
	}
	else
	{
		RoleNameText->SetText(FText::FromString(TEXT("YOLCU")));
		RoleSubText->SetText(FText::FromString(TEXT("BA\u011eLANIYOR")));
	}

	if (bIsWalkieTransmitting && bLastLanternState)
	{
		RoleStatusText->SetText(FText::FromString(TEXT("\u25cf TELS\u0130Z \u0130LET\u0130MDE   \u00b7   \u25cf FENER A\u00c7IK")));
		RoleStatusText->SetVisibility(EVisibility::Visible);
	}
	else if (bIsWalkieTransmitting)
	{
		RoleStatusText->SetText(FText::FromString(TEXT("\u25cf TELS\u0130Z \u0130LET\u0130MDE")));
		RoleStatusText->SetVisibility(EVisibility::Visible);
	}
	else if (bLastLanternState)
	{
		RoleStatusText->SetText(FText::FromString(TEXT("\u25cf FENER A\u00c7IK")));
		RoleStatusText->SetVisibility(EVisibility::Visible);
	}
	else
	{
		RoleStatusText->SetVisibility(EVisibility::Collapsed);
	}
}

void UATCinematicUIWidget::RefreshInteractPrompt()
{
	if (InteractPromptText.IsValid())
	{
		InteractPromptText->SetText(CurrentPromptText);
	}
}

void UATCinematicUIWidget::HandleActiveRoleChanged(EATPlayerRole NewRole)
{
	CurrentRole = NewRole;
	if (const AATPlayerController* PC = OwningATController.Get())
	{
		if (const AATPlayerBase* ATPlayer = Cast<AATPlayerBase>(PC->GetPawn()))
		{
			bLastLanternState = ATPlayer->IsLanternEnabled();
		}
	}
	RefreshRoleMedallion();
}

void UATCinematicUIWidget::HandleWalkieTransmitting(bool bIsTransmitting)
{
	bIsWalkieTransmitting = bIsTransmitting;
	RefreshRoleMedallion();
}

void UATCinematicUIWidget::HandleFocusedPrompt(AActor* FocusedActor, const FText& PromptText)
{
	CurrentPromptText = PromptText;
	RefreshInteractPrompt();
}

void UATCinematicUIWidget::HandleNotebookData(UATNotebookComponent* NotebookComp)
{
	const bool bSameComp = (CachedNotebookComp.Get() == NotebookComp) && (NotebookComp != nullptr);
	const int32 PrevCount = CachedEntries.Num();

	CachedNotebookComp = NotebookComp;
	if (NotebookComp)
	{
		CachedEntries = NotebookComp->GetEntries();
	}
	else
	{
		CachedEntries.Reset();
	}

	if (bSameComp && CachedEntries.Num() > PrevCount)
	{
		if (AATPlayerController* PC = OwningATController.Get())
		{
			PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Book_Page_1-2_Cue.Book_Page_1-2_Cue"), 0.42f, 1.0f);
		}
	}

	RefreshNotebookEntriesUI();
}

void UATCinematicUIWidget::ToggleNotebook()
{
	if (bChapterEndVisible || bCreditsVisible || bMainMenuVisible || bPauseMenuVisible)
	{
		return;
	}

	bNotebookOpen = !bNotebookOpen;
	if (NotebookOverlayRoot.IsValid())
	{
		NotebookOverlayRoot->SetVisibility(bNotebookOpen ? EVisibility::Visible : EVisibility::Collapsed);
	}

	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Book_Handle_1-5_Cue.Book_Handle_1-5_Cue"), 0.42f, bNotebookOpen ? 1.05f : 0.92f);
	}

	if (bNotebookOpen)
	{
		RefreshNotebookEntriesUI();
	}

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::CloseNotebook()
{
	if (!bNotebookOpen)
	{
		return;
	}

	bNotebookOpen = false;
	if (NotebookOverlayRoot.IsValid())
	{
		NotebookOverlayRoot->SetVisibility(EVisibility::Collapsed);
	}

	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Book_Handle_1-5_Cue.Book_Handle_1-5_Cue"), 0.36f, 0.90f);
	}

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::RefreshNotebookEntriesUI()
{
	if (!NotebookListScroll.IsValid())
	{
		return;
	}

	NotebookListScroll->ClearChildren();
	NotebookEntryButtons.Reset();
	NotebookEntryTexts.Reset();

	if (CachedEntries.IsEmpty())
	{
		NotebookListScroll->AddSlot()
		.Padding(FMargin(0.0f, 8.0f))
		[
			SNew(STextBlock)
			.Font(MakeATFont("Italic", 11.0f, 10))
			.ColorAndOpacity(ATCinematicPalette::SepiaMuted)
			.AutoWrapText(true)
			.Text(FText::FromString(TEXT("Hen\u00fcz incelenmi\u015f bir ipucu yok. Sembol plaketlerini ve duvar notlar\u0131n\u0131 inceleyin.")))
		];

		if (NotebookDetailSymbolText.IsValid())
		{
			NotebookDetailSymbolText->SetText(FText::FromString(TEXT("KAYIT BEKLEN\u0130YOR")));
		}
		if (NotebookDetailTitleText.IsValid())
		{
			NotebookDetailTitleText->SetText(FText::FromString(TEXT("Arkeoloji Saha G\u00fcnl\u00fc\u011f\u00fc")));
		}
		if (NotebookDetailBodyText.IsValid())
		{
			NotebookDetailBodyText->SetText(FText::FromString(TEXT("Kalede buldu\u011fun yaz\u0131tlar, semboller ve teknik \u015femalar burada toplan\u0131r. \u0130stersen bir kayd\u0131 telsizle Kael'e iletebilirsin.")));
		}
		if (NotebookShareButtonBox.IsValid())
		{
			NotebookShareButtonBox->SetVisibility(EVisibility::Collapsed);
		}
		return;
	}

	SelectedNotebookIndex = FMath::Clamp(SelectedNotebookIndex, 0, CachedEntries.Num() - 1);

	for (int32 Index = 0; Index < CachedEntries.Num(); ++Index)
	{
		const FATNotebookEntry& Entry = CachedEntries[Index];
		const bool bSelected = (Index == SelectedNotebookIndex);
		const FString DisplayTitle = Entry.Title.IsEmpty()
			? FString::Printf(TEXT("Kay\u0131t #%d"), Index + 1)
			: Entry.Title.ToString();

		TSharedPtr<SButton> EntryBtn;
		TSharedPtr<STextBlock> EntryTxt;

		NotebookListScroll->AddSlot()
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
		[
			SAssignNew(EntryBtn, SButton)
			.ButtonStyle(bSelected ? &ParchmentEntrySelectedStyle : &ParchmentEntryButtonStyle)
			.OnClicked(FOnClicked::CreateLambda([WeakThis = TWeakObjectPtr<UATCinematicUIWidget>(this), Index]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->SelectNotebookEntry(Index);
				}
				return FReply::Handled();
			}))
			[
				SAssignNew(EntryTxt, STextBlock)
				.Font(MakeATFont(bSelected ? "Bold" : "Regular", 11.0f, 20))
				.ColorAndOpacity(ATCinematicPalette::SepiaInk)
				.AutoWrapText(true)
				.Text(FText::FromString(DisplayTitle))
			]
		];

		NotebookEntryButtons.Add(EntryBtn);
		NotebookEntryTexts.Add(EntryTxt);
	}

	SelectNotebookEntry(SelectedNotebookIndex);
}

void UATCinematicUIWidget::SelectNotebookEntry(int32 Index)
{
	if (!CachedEntries.IsValidIndex(Index))
	{
		return;
	}

	const bool bSelectionChanged = (SelectedNotebookIndex != Index);
	SelectedNotebookIndex = Index;
	if (bSelectionChanged && bNotebookOpen)
	{
		if (AATPlayerController* PC = OwningATController.Get())
		{
			PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Book_Page_1-2_Cue.Book_Page_1-2_Cue"), 0.40f, FMath::FRandRange(0.95f, 1.06f));
		}
	}
	const FATNotebookEntry& Entry = CachedEntries[Index];

	if (NotebookDetailTitleText.IsValid())
	{
		NotebookDetailTitleText->SetText(Entry.Title);
	}
	if (NotebookDetailBodyText.IsValid())
	{
		NotebookDetailBodyText->SetText(Entry.Description);
	}
	if (NotebookDetailSymbolText.IsValid())
	{
		FString Badge;
		switch (Entry.RelatedSymbol)
		{
		case EATSymbolId::Gear:  Badge = TEXT("SEMBOL: D\u0130\u015eL\u0130"); break;
		case EATSymbolId::Steam: Badge = TEXT("SEMBOL: BUHAR"); break;
		case EATSymbolId::Scale: Badge = TEXT("SEMBOL: TERAZ\u0130"); break;
		case EATSymbolId::Key:   Badge = TEXT("SEMBOL: ANAHTAR"); break;
		default:                 Badge = TEXT("SAHA NOTU"); break;
		}
		if (Entry.SequenceIndex >= 0)
		{
			Badge += FString::Printf(TEXT("   \u00b7   SIRA #%d"), Entry.SequenceIndex + 1);
		}
		NotebookDetailSymbolText->SetText(FText::FromString(Badge));
	}
	if (NotebookShareButtonBox.IsValid())
	{
		NotebookShareButtonBox->SetVisibility(EVisibility::Visible);
	}

	// Update button styles & fonts in place without tearing down the SScrollBox.
	for (int32 i = 0; i < NotebookEntryButtons.Num(); ++i)
	{
		const bool bIsSelected = (i == SelectedNotebookIndex);
		if (NotebookEntryButtons[i].IsValid())
		{
			NotebookEntryButtons[i]->SetButtonStyle(bIsSelected ? &ParchmentEntrySelectedStyle : &ParchmentEntryButtonStyle);
		}
		if (NotebookEntryTexts.IsValidIndex(i) && NotebookEntryTexts[i].IsValid())
		{
			NotebookEntryTexts[i]->SetFont(MakeATFont(bIsSelected ? "Bold" : "Regular", 11.0f, 20));
		}
	}
}

void UATCinematicUIWidget::HandleDialogueBroadcast(const FText& SpeakerName, const FText& DialogueLine, float Duration)
{
	if (DialogueLine.IsEmpty())
	{
		return;
	}

	const FString Key = SpeakerName.ToString() + TEXT("|") + DialogueLine.ToString();
	if (SubtitleTimeRemaining > 0.35f)
	{
		if (Key != LastSubtitleKey && SubtitleQueue.Num() < 4)
		{
			SubtitleQueue.Add({ SpeakerName, DialogueLine, Duration });
		}
		return;
	}

	DisplayDialogueImmediate(SpeakerName, DialogueLine, Duration);
}

void UATCinematicUIWidget::PushLocalDialogueSubtitle(const FText& SpeakerName, const FText& DialogueLine, float Duration)
{
	HandleDialogueBroadcast(SpeakerName, DialogueLine, Duration);
}

void UATCinematicUIWidget::DisplayDialogueImmediate(const FText& SpeakerName, const FText& DialogueLine, float Duration)
{
	if (!SpeakerNameText.IsValid() || !DialogueBodyText.IsValid())
	{
		return;
	}

	LastSubtitleKey = SpeakerName.ToString() + TEXT("|") + DialogueLine.ToString();
	const FString SpeakerUpper = ToUpperTR(SpeakerName.ToString());
	SpeakerNameText->SetText(FText::FromString(SpeakerUpper));
	DialogueBodyText->SetText(DialogueLine);

	FLinearColor AccentColor = ATCinematicPalette::BrassGold;
	bool bShowPortrait = false;

	if (SpeakerUpper.Contains(TEXT("EIREN")))
	{
		AccentColor = ATCinematicPalette::EirenAccent;
		ActiveSpeakerPortraitBrush = EirenPortraitBrush;
		bShowPortrait = (EirenPortraitTex != nullptr);
	}
	else if (SpeakerUpper.Contains(TEXT("KAEL")))
	{
		AccentColor = ATCinematicPalette::KaelAccent;
		ActiveSpeakerPortraitBrush = KaelPortraitBrush;
		bShowPortrait = (KaelPortraitTex != nullptr);
	}
	else if (SpeakerUpper.Contains(TEXT("\u00c7EK\u0130RDEK")) || SpeakerUpper.Contains(TEXT("CEKIRDEK")))
	{
		AccentColor = ATCinematicPalette::CoreAccent;
	}
	else if (SpeakerUpper.Contains(TEXT("MAREN")) || SpeakerUpper.Contains(TEXT("ILYA")))
	{
		AccentColor = ATCinematicPalette::FoundersAccent;
	}

	SpeakerNameText->SetColorAndOpacity(AccentColor);
	if (SpeakerAccentBar.IsValid())
	{
		SpeakerAccentBar->SetBorderBackgroundColor(AccentColor);
	}
	if (SpeakerPortraitBox.IsValid())
	{
		SpeakerPortraitBox->SetVisibility(bShowPortrait ? EVisibility::Visible : EVisibility::Collapsed);
	}

	SubtitleTimeRemaining = FMath::Max(2.2f, Duration);
}

void UATCinematicUIWidget::HandleRadioSignalBroadcast(const FATWalkieSignal& Signal)
{
	const FText Speaker = (Signal.SenderRole == EATPlayerRole::Eiren)
		? FText::FromString(TEXT("EIREN (TELS\u0130Z)"))
		: FText::FromString(TEXT("KAEL (TELS\u0130Z)"));
	HandleDialogueBroadcast(Speaker, Signal.MessageText, 4.0f);
}

void UATCinematicUIWidget::HandleChapter1StageChanged(EATChapter1Stage NewStage)
{
	if (NewStage == EATChapter1Stage::Chapter1Complete)
	{
		ShowChapterEndScreen(1);
	}
}

void UATCinematicUIWidget::HandleChapter2StageChanged(EATChapter2Stage NewStage)
{
	if (NewStage == EATChapter2Stage::Chapter2Complete)
	{
		ShowChapterEndScreen(2);
	}
}

void UATCinematicUIWidget::HandleChapter3StageChanged(EATChapter3Stage NewStage)
{
	if (NewStage == EATChapter3Stage::Chapter3Complete)
	{
		ShowChapterEndScreen(3);
	}
}

void UATCinematicUIWidget::HandleChapter4StageChanged(EATChapter4Stage NewStage)
{
	if (NewStage == EATChapter4Stage::Chapter4Complete)
	{
		ShowChapterEndScreen(4);
	}
}

void UATCinematicUIWidget::HandleChapter5StageChanged(EATChapter5Stage NewStage)
{
	if (NewStage == EATChapter5Stage::BadEndingLocked)
	{
		if (const AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
		{
			ShowBadEndingScreen(GS->GetCh05Ending());
		}
		else
		{
			ShowBadEndingScreen(EATCh05EndingType::BadD_Timeout);
		}
	}
	else if (NewStage == EATChapter5Stage::FinalDecision && bBadEndingVisible)
	{
		bBadEndingVisible = false;
		if (CinematicOverlayRoot.IsValid())
		{
			CinematicOverlayRoot->SetVisibility(EVisibility::Collapsed);
		}
		UpdateInputModeForOverlays();
	}
}

void UATCinematicUIWidget::HandleCh05FinaleCreditsReady()
{
	ShowFinaleCreditsScreen();
}

void UATCinematicUIWidget::PurgeLegacyPrototypeWidgets()
{
	TArray<UUserWidget*> LegacyWidgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, LegacyWidgets, UUserWidget::StaticClass(), false);
	for (UUserWidget* Widget : LegacyWidgets)
	{
		if (!Widget || Widget == this)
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
}

void UATCinematicUIWidget::ShowChapterEndScreen(int32 CompletedChapterIndex)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->UnlockChapterProgress(FMath::Clamp(CompletedChapterIndex + 1, 1, 5), CompletedChapterIndex);
	}

	CloseNotebook();
	ClosePauseMenu();
	DismissMainMenu();
	PurgeLegacyPrototypeWidgets();

	bChapterEndVisible = true;
	bBadEndingVisible = false;
	bCreditsVisible = false;
	CinematicCurtainAlpha = 0.0f;
	ChapterEndAutoElapsed = 0.0f;
	CurrentInterludeBeatIndex = 0;
	CurrentBeatElapsed = 0.0f;
	bInterludeAutoTraveled = false;
	ActiveInterludeBeats.Reset();

	switch (CompletedChapterIndex)
	{
	case 1:
		ActiveCineBrush = CineCh01Brush;
		ActiveInterludeBeats.Add({
			TEXT("ARA SAHNE   \u00b7   B\u00d6L\u00dcM I  /  SAHNE 1 / 3"),
			TEXT("Y \u00dc K S E L \u0130 \u015e"),
			TEXT("\u201cKald\u0131ra\u00e7lar serbest kald\u0131; iki cam kabin karanl\u0131k \u015faftta ayr\u0131 raylara s\u00fcr\u00fcklendi.\u201d"),
			FVector2D(-26.0f, 18.0f), FVector2D(18.0f, -12.0f), 1.03f, 1.12f, 4.2f
		});
		ActiveInterludeBeats.Add({
			TEXT("ARA SAHNE   \u00b7   B\u00d6L\u00dcM I  /  SAHNE 2 / 3"),
			TEXT("K A R \u015e I   C A M"),
			TEXT("\u201cEiren feneriyle \u00fcst kat \u0131zgaras\u0131na y\u00fckselirken, Kael telsizdeki c\u0131z\u0131rt\u0131y\u0131 dinledi.\u201d"),
			FVector2D(28.0f, 8.0f), FVector2D(-16.0f, -16.0f), 1.10f, 1.18f, 4.2f
		});
		ActiveInterludeBeats.Add({
			TEXT("B \u00d6 L \u00dc M   I   T A M A M L A N D I"),
			TEXT("D \u0130 \u015e L \u0130   S A L O N U ' N A   D O \u011e R U"),
			TEXT("\u201cYukar\u0131da devasa saat \u00e7arklar\u0131 u\u011fulduyor. Art\u0131k g\u00f6zler de\u011fil, sesler yol g\u00f6sterecek.\u201d"),
			FVector2D(-10.0f, -24.0f), FVector2D(0.0f, 0.0f), 1.05f, 1.15f, 4.2f
		});
		break;

	case 2:
		ActiveCineBrush = CineCh02Brush;
		ActiveInterludeBeats.Add({
			TEXT("ARA SAHNE   \u00b7   B\u00d6L\u00dcM II  /  SAHNE 1 / 3"),
			TEXT("U \u00c7 U R U M U N   K I Y I S I"),
			TEXT("\u201c\u00c7\u00f6ken demir k\u00f6pr\u00fcn\u00fcn ard\u0131nda y\u0131llar\u0131n pas\u0131n\u0131 ta\u015f\u0131yan devasa di\u015fliler duruyordu.\u201d"),
			FVector2D(-30.0f, -10.0f), FVector2D(16.0f, 14.0f), 1.04f, 1.13f, 4.2f
		});
		ActiveInterludeBeats.Add({
			TEXT("ARA SAHNE   \u00b7   B\u00d6L\u00dcM II  /  SAHNE 2 / 3"),
			TEXT("K A R A N L I \u011e A   \u0130 N \u0130 \u015e"),
			TEXT("\u201cKurtarma platformundan ge\u00e7erken her saniye a\u015fa\u011f\u0131daki vanalar\u0131n ritmine ba\u011fl\u0131yd\u0131.\u201d"),
			FVector2D(24.0f, -18.0f), FVector2D(-20.0f, 20.0f), 1.08f, 1.17f, 4.2f
		});
		ActiveInterludeBeats.Add({
			TEXT("B \u00d6 L \u00dc M   II   T A M A M L A N D I"),
			TEXT("S E S L E R   L A B \u0130 R E N T \u0130"),
			TEXT("\u201cDerin ta\u015f merdivenler \u0131\u015f\u0131\u011f\u0131 yutan bir labirente a\u00e7\u0131l\u0131yor.\u201d"),
			FVector2D(0.0f, 18.0f), FVector2D(0.0f, -8.0f), 1.04f, 1.14f, 4.2f
		});
		break;

	case 3:
		ActiveCineBrush = CineCh03Brush;
		ActiveInterludeBeats.Add({
			TEXT("ARA SAHNE   \u00b7   B\u00d6L\u00dcM III  /  SAHNE 1 / 3"),
			TEXT("K I R I K   H A R \u0130 T A"),
			TEXT("\u201cDuvarlara kaz\u0131nm\u0131\u015f \u015femalar bizi yan\u0131ltmak i\u00e7in de\u011fi\u015ftirilmi\u015fti; bizi kurtaran ise dinlemek oldu.\u201d"),
			FVector2D(-22.0f, 14.0f), FVector2D(22.0f, -10.0f), 1.03f, 1.13f, 4.2f
		});
		ActiveInterludeBeats.Add({
			TEXT("ARA SAHNE   \u00b7   B\u00d6L\u00dcM III  /  SAHNE 2 / 3"),
			TEXT("C A M   T A V A N"),
			TEXT("\u201cTavan cam\u0131n\u0131n ard\u0131nda yeniden birbirinize bakt\u0131\u011f\u0131n\u0131zda, ger\u00e7ek art\u0131k \u00e7ok yak\u0131ndayd\u0131.\u201d"),
			FVector2D(18.0f, -12.0f), FVector2D(-18.0f, 12.0f), 1.10f, 1.19f, 4.2f
		});
		ActiveInterludeBeats.Add({
			TEXT("B \u00d6 L \u00dc M   III   T A M A M L A N D I"),
			TEXT("A Y I R A N   M A K \u0130 N E"),
			TEXT("\u201cArt\u0131k sadece tek bir engel kald\u0131: kurucular\u0131n ikiye b\u00f6ld\u00fc\u011f\u00fc merkez makine.\u201d"),
			FVector2D(-8.0f, -16.0f), FVector2D(8.0f, 0.0f), 1.05f, 1.15f, 4.2f
		});
		break;

	default:
		ActiveCineBrush = CineCh04Brush;
		ActiveInterludeBeats.Add({
			TEXT("ARA SAHNE   \u00b7   B\u00d6L\u00dcM IV  /  SAHNE 1 / 3"),
			TEXT("\u0130 K \u0130   K U T U P"),
			TEXT("\u201cS\u0131cak pirin\u00e7 borularla so\u011fuk ta\u015f surlar aras\u0131nda g\u00fc\u00e7 hatlar\u0131 s\u0131rayla uyand\u0131.\u201d"),
			FVector2D(-26.0f, 0.0f), FVector2D(22.0f, 0.0f), 1.04f, 1.13f, 4.2f
		});
		ActiveInterludeBeats.Add({
			TEXT("ARA SAHNE   \u00b7   B\u00d6L\u00dcM IV  /  SAHNE 2 / 3"),
			TEXT("B A N T   K A Y D I"),
			TEXT("\u201cMaren ve Ilya'n\u0131n kesilmi\u015f sesleri, bu deneyin iki ki\u015fi aras\u0131ndaki g\u00fcveni \u00f6l\u00e7t\u00fc\u011f\u00fcn\u00fc kan\u0131tlad\u0131.\u201d"),
			FVector2D(16.0f, 14.0f), FVector2D(-16.0f, -14.0f), 1.08f, 1.18f, 4.2f
		});
		ActiveInterludeBeats.Add({
			TEXT("B \u00d6 L \u00dc M   IV   T A M A M L A N D I"),
			TEXT("S O N   A K T A R I M"),
			TEXT("\u201c\u00c7ekirdek odas\u0131n\u0131n a\u011f\u0131r kap\u0131lar\u0131 aralan\u0131yor. Son karar ikinizin ellerinde.\u201d"),
			FVector2D(0.0f, -12.0f), FVector2D(0.0f, 0.0f), 1.04f, 1.14f, 4.2f
		});
		break;
	}

	ChapterEndAutoTotal = 0.0f;
	for (const FATCinematicBeat& Beat : ActiveInterludeBeats)
	{
		ChapterEndAutoTotal += Beat.Duration;
	}

	ApplyCurrentBeatVisuals();

	if (EndProgressTrackBox.IsValid()) { EndProgressTrackBox->SetVisibility(EVisibility::HitTestInvisible); }
	if (NextBeatButtonBox.IsValid())   { NextBeatButtonBox->SetVisibility(EVisibility::Visible); }
	if (ContinueButtonBox.IsValid())   { ContinueButtonBox->SetVisibility(EVisibility::Visible); }
	if (RetryButtonBox.IsValid())      { RetryButtonBox->SetVisibility(EVisibility::Collapsed); }
	if (CreditsButtonBox.IsValid())    { CreditsButtonBox->SetVisibility(EVisibility::Collapsed); }

	if (CinematicArtworkImage.IsValid())
	{
		CinematicArtworkImage->SetVisibility(EVisibility::HitTestInvisible);
	}

	if (CinematicOverlayRoot.IsValid())
	{
		CinematicOverlayRoot->SetRenderOpacity(0.0f);
		CinematicOverlayRoot->SetVisibility(EVisibility::Visible);
	}

	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Magical_Interface_5-1_Cue.Magical_Interface_5-1_Cue"), 0.48f, 0.92f);
	}

	RefreshInterludeReadyUI();
	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::HandleInterludeReadyChanged(int32 ReadyCount, int32 RequiredCount)
{
	RefreshInterludeReadyUI();
}

void UATCinematicUIWidget::RefreshInterludeReadyUI()
{
	if (!InterludeReadyStatusText.IsValid())
	{
		return;
	}

	const AATGameState* GS = BoundGameState.IsValid()
		? BoundGameState.Get()
		: (GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr);

	if (!bChapterEndVisible || !GS)
	{
		InterludeReadyStatusText->SetVisibility(EVisibility::Collapsed);
		return;
	}

	const int32 RequiredCount = GS->GetInterludeRequiredCount();
	if (RequiredCount < 2)
	{
		InterludeReadyStatusText->SetVisibility(EVisibility::Collapsed);
		return;
	}

	const int32 ReadyCount = GS->GetInterludeReadyCount();
	FString StatusStr;
	FLinearColor StatusColor = ATCinematicPalette::KaelAccent;

	if (ReadyCount >= RequiredCount)
	{
		StatusStr = TEXT("2/2 OYUNCU HAZIR  \u00b7  SONRAK\u0130 B\u00d6L\u00dcME GE\u00c7\u0130L\u0130YOR...");
		StatusColor = ATCinematicPalette::EirenAccent;
	}
	else if (ReadyCount == 1)
	{
		if (GS->IsRoleInterludeReady(CurrentRole))
		{
			StatusStr = TEXT("1/2 OYUNCU HAZIR  \u00b7  D\u0130\u011eER OYUNCU BEKLEN\u0130YOR...");
			StatusColor = ATCinematicPalette::KaelAccent;
		}
		else
		{
			StatusStr = TEXT("1/2 OYUNCU HAZIR  \u00b7  ORTA\u011eINIZ HAZIR \u2014 [ENTER] \u0130LE ONAYLAYIN");
			StatusColor = ATCinematicPalette::BrassGold;
		}
	}
	else
	{
		StatusStr = TEXT("CO-OP GE\u00c7\u0130\u015e\u0130  \u00b7  0/2 OYUNCU HAZIR (ATLAMAK \u0130\u00c7\u0130N \u0130K\u0130 OYUNCU ONAYI GEREK\u0130R)");
		StatusColor = ATCinematicPalette::MutedSilver;
	}

	InterludeReadyStatusText->SetColorAndOpacity(StatusColor);
	InterludeReadyStatusText->SetText(FText::FromString(StatusStr));
	InterludeReadyStatusText->SetVisibility(EVisibility::HitTestInvisible);
}

void UATCinematicUIWidget::ApplyCurrentBeatVisuals()
{
	if (!ActiveInterludeBeats.IsValidIndex(CurrentInterludeBeatIndex))
	{
		return;
	}

	const FATCinematicBeat& Beat = ActiveInterludeBeats[CurrentInterludeBeatIndex];
	if (CinematicArtworkImage.IsValid())
	{
		CinematicArtworkImage->SetRenderTransform(FSlateRenderTransform(Beat.ZoomStart, Beat.PanStart));
	}

	FString BeatDots;
	for (int32 i = 0; i < ActiveInterludeBeats.Num(); ++i)
	{
		if (i > 0)
		{
			BeatDots += TEXT("  ");
		}
		BeatDots += (i == CurrentInterludeBeatIndex) ? TEXT("\u25CF") : TEXT("\u25CB");
	}
	BeatDots += TEXT("   \u00B7   APART TOGETHER");

	if (EndEyebrowText.IsValid())  { EndEyebrowText->SetText(FText::FromString(Beat.SceneTag)); }
	if (EndHeadingText.IsValid())  { EndHeadingText->SetText(FText::FromString(Beat.Heading)); }
	if (EndSubtitleText.IsValid()) { EndSubtitleText->SetText(FText::FromString(BeatDots)); }
	if (EndEpigraphText.IsValid()) { EndEpigraphText->SetText(FText::FromString(Beat.Narration)); }
}

void UATCinematicUIWidget::AdvanceInterludeBeat()
{
	if (!bChapterEndVisible)
	{
		return;
	}

	if (CurrentInterludeBeatIndex + 1 < ActiveInterludeBeats.Num())
	{
		// Skip remainder of current beat in total elapsed timer
		if (ActiveInterludeBeats.IsValidIndex(CurrentInterludeBeatIndex))
		{
			const float Remaining = FMath::Max(0.0f, ActiveInterludeBeats[CurrentInterludeBeatIndex].Duration - CurrentBeatElapsed);
			ChapterEndAutoElapsed = FMath::Min(ChapterEndAutoTotal, ChapterEndAutoElapsed + Remaining);
		}
		++CurrentInterludeBeatIndex;
		CurrentBeatElapsed = 0.0f;
		ApplyCurrentBeatVisuals();

		if (AATPlayerController* PC = OwningATController.Get())
		{
			PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Whoosh_4-1_Cue.Whoosh_4-1_Cue"), 0.36f, 0.96f);
		}
	}
	else if (!bInterludeAutoTraveled)
	{
		bInterludeAutoTraveled = true;
		if (AATPlayerController* PC = OwningATController.Get())
		{
			PC->RequestTravelToNextChapter();
		}
	}
}

void UATCinematicUIWidget::ShowBadEndingScreen(EATCh05EndingType EndingType)
{
	CloseNotebook();
	ClosePauseMenu();
	PurgeLegacyPrototypeWidgets();

	bChapterEndVisible = false;
	bBadEndingVisible = true;
	bCreditsVisible = false;
	CinematicCurtainAlpha = 0.0f;
	ActiveCineBrush = CineCh04Brush;

	FString Epigraph;
	switch (EndingType)
	{
	case EATCh05EndingType::BadA_MutualSelfishness:
		Epigraph = TEXT("\u201c\u0130kiniz de yaln\u0131zca kendi kap\u0131n\u0131z\u0131 se\u00e7tiniz. G\u00fcvensizlik kale duvarlar\u0131n\u0131 yeniden m\u00fch\u00fcrledi.\u201d");
		break;
	case EATCh05EndingType::BadB_OneSidedBetrayal:
		Epigraph = TEXT("\u201cKale tek ki\u015fiyi reddeder. Biri dengeye uzan\u0131rken di\u011feri ka\u00e7\u0131\u015f\u0131 se\u00e7ti.\u201d");
		break;
	case EATCh05EndingType::BadC_Sacrifice:
		Epigraph = TEXT("\u201cTek tarafl\u0131 fedak\u00e2rl\u0131k e\u015fitsizliktir; Maren ve Ilya'n\u0131n dengesi b\u00f6yle kurulmaz.\u201d");
		break;
	default:
		Epigraph = TEXT("\u201cA\u015f\u0131r\u0131 \u0131s\u0131nma s\u00fcresi doldu. Karars\u0131zl\u0131k da bir karard\u0131r.\u201d");
		break;
	}

	if (EndEyebrowText.IsValid())  { EndEyebrowText->SetText(FText::FromString(TEXT("K A R A R   D E N G E S \u0130 Z L \u0130 \u011e \u0130"))); }
	if (EndHeadingText.IsValid())  { EndHeadingText->SetText(FText::FromString(TEXT("\u00c7 E K \u0130 R D E K   K \u0130 L \u0130 T L E N D \u0130"))); }
	if (EndSubtitleText.IsValid()) { EndSubtitleText->SetText(FText::FromString(TEXT("B \u00d6 L \u00dc M   V   \u00b7   S O N   A K T A R I M"))); }
	if (EndEpigraphText.IsValid()) { EndEpigraphText->SetText(FText::FromString(Epigraph)); }

	if (EndProgressTrackBox.IsValid())      { EndProgressTrackBox->SetVisibility(EVisibility::Collapsed); }
	if (InterludeReadyStatusText.IsValid()) { InterludeReadyStatusText->SetVisibility(EVisibility::Collapsed); }
	if (NextBeatButtonBox.IsValid())        { NextBeatButtonBox->SetVisibility(EVisibility::Collapsed); }
	if (ContinueButtonBox.IsValid())   { ContinueButtonBox->SetVisibility(EVisibility::Collapsed); }
	if (RetryButtonBox.IsValid())      { RetryButtonBox->SetVisibility(EVisibility::Visible); }
	if (CreditsButtonBox.IsValid())    { CreditsButtonBox->SetVisibility(EVisibility::Collapsed); }

	if (CinematicArtworkImage.IsValid())
	{
		CinematicArtworkImage->SetRenderTransform(FSlateRenderTransform(1.04f, FVector2D::ZeroVector));
		CinematicArtworkImage->SetRenderOpacity(0.35f);
		CinematicArtworkImage->SetVisibility(EVisibility::HitTestInvisible);
	}

	if (CinematicOverlayRoot.IsValid())
	{
		CinematicOverlayRoot->SetRenderOpacity(0.0f);
		CinematicOverlayRoot->SetVisibility(EVisibility::Visible);
	}

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::ShowFinaleCreditsScreen()
{
	CloseNotebook();
	ClosePauseMenu();
	PurgeLegacyPrototypeWidgets();

	bChapterEndVisible = false;
	bBadEndingVisible = false;
	bCreditsVisible = true;
	CinematicCurtainAlpha = 0.0f;
	MainMenuKenBurnsTime = 0.0f;
	ActiveCineBrush = CineCh05Brush;

	if (EndEyebrowText.IsValid())  { EndEyebrowText->SetText(FText::FromString(TEXT("G E R \u00c7 E K   S O N   \u00b7   D E N G E"))); }
	if (EndHeadingText.IsValid())  { EndHeadingText->SetText(FText::FromString(TEXT("A P A R T   T O G E T H E R"))); }
	if (EndSubtitleText.IsValid()) { EndSubtitleText->SetText(FText::FromString(TEXT("\u201c\u0130ki ayr\u0131 oda. Tek bir denge. G\u00fcne\u015f \u0131\u015f\u0131\u011f\u0131na birlikte \u00e7\u0131kt\u0131n\u0131z.\u201d"))); }
	if (EndEpigraphText.IsValid()) { EndEpigraphText->SetText(FText::FromString(TEXT("Oynad\u0131\u011f\u0131n\u0131z i\u00e7in te\u015fekk\u00fcrler."))); }

	if (EndProgressTrackBox.IsValid())      { EndProgressTrackBox->SetVisibility(EVisibility::Collapsed); }
	if (InterludeReadyStatusText.IsValid()) { InterludeReadyStatusText->SetVisibility(EVisibility::Collapsed); }
	if (NextBeatButtonBox.IsValid())        { NextBeatButtonBox->SetVisibility(EVisibility::Collapsed); }
	if (ContinueButtonBox.IsValid())   { ContinueButtonBox->SetVisibility(EVisibility::Collapsed); }
	if (RetryButtonBox.IsValid())      { RetryButtonBox->SetVisibility(EVisibility::Collapsed); }
	if (CreditsButtonBox.IsValid())    { CreditsButtonBox->SetVisibility(EVisibility::Visible); }

	if (CinematicArtworkImage.IsValid())
	{
		CinematicArtworkImage->SetRenderOpacity(0.95f);
		CinematicArtworkImage->SetVisibility(EVisibility::HitTestInvisible);
	}

	if (CinematicOverlayRoot.IsValid())
	{
		CinematicOverlayRoot->SetRenderOpacity(0.0f);
		CinematicOverlayRoot->SetVisibility(EVisibility::Visible);
	}

	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Magical_Interface_5-1_Cue.Magical_Interface_5-1_Cue"), 0.52f, 1.0f);
	}

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::OpenMainMenu()
{
	CloseNotebook();
	ClosePauseMenu();
	bSettingsPanelVisible = false;
	bMainMenuVisible = true;
	MainMenuKenBurnsTime = 0.0f;

	if (MainMenuColumnBox.IsValid())  { MainMenuColumnBox->SetVisibility(EVisibility::Visible); }
	if (MainMenuNavBox.IsValid())      { MainMenuNavBox->SetVisibility(EVisibility::Visible); }
	if (MainMenuCoopBox.IsValid())     { MainMenuCoopBox->SetVisibility(EVisibility::Collapsed); }
	if (MainMenuChaptersBox.IsValid()) { MainMenuChaptersBox->SetVisibility(EVisibility::Collapsed); }
	if (SettingsOverlayRoot.IsValid()) { SettingsOverlayRoot->SetVisibility(EVisibility::Collapsed); }

	RefreshChapterSelectLabels();

	if (MainMenuOverlayRoot.IsValid())
	{
		MainMenuOverlayRoot->SetVisibility(EVisibility::Visible);
	}
	if (IntroBannerContainer.IsValid())
	{
		IntroBannerContainer->SetVisibility(EVisibility::Collapsed);
		IntroTimer = -1.0f;
	}

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::DismissMainMenu()
{
	if (!bMainMenuVisible)
	{
		return;
	}

	bMainMenuVisible = false;
	bSettingsPanelVisible = false;
	AATPlayerController::MarkMainMenuDismissed();

	if (MainMenuOverlayRoot.IsValid())
	{
		MainMenuOverlayRoot->SetVisibility(EVisibility::Collapsed);
	}
	if (SettingsOverlayRoot.IsValid())
	{
		SettingsOverlayRoot->SetVisibility(EVisibility::Collapsed);
	}

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::TogglePauseMenu()
{
	if (bMainMenuVisible || bChapterEndVisible || bBadEndingVisible || bCreditsVisible)
	{
		return;
	}

	if (bPauseMenuVisible)
	{
		ClosePauseMenu();
	}
	else
	{
		CloseNotebook();
		bPauseMenuVisible = true;
		if (PauseMenuOverlayRoot.IsValid())
		{
			PauseMenuOverlayRoot->SetVisibility(EVisibility::Visible);
		}
		if (AATPlayerController* PC = OwningATController.Get())
		{
			PC->SetGameplayPaused(true);
			PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.38f, 0.94f);
		}
		UpdateInputModeForOverlays();
	}
}

void UATCinematicUIWidget::ClosePauseMenu()
{
	if (!bPauseMenuVisible && !bSettingsPanelVisible)
	{
		return;
	}

	bPauseMenuVisible = false;
	bSettingsPanelVisible = false;
	if (PauseMenuOverlayRoot.IsValid())
	{
		PauseMenuOverlayRoot->SetVisibility(EVisibility::Collapsed);
	}
	if (SettingsOverlayRoot.IsValid())
	{
		SettingsOverlayRoot->SetVisibility(EVisibility::Collapsed);
	}
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->SetGameplayPaused(false);
	}
	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::OpenSettingsPanel(bool bFromMainMenu)
{
	bSettingsPanelVisible = true;
	bSettingsOpenedFromMainMenu = bFromMainMenu;
	RefreshSettingsDisplay();

	if (!bFromMainMenu && PauseMenuOverlayRoot.IsValid())
	{
		PauseMenuOverlayRoot->SetVisibility(EVisibility::Collapsed);
	}
	if (bFromMainMenu && MainMenuColumnBox.IsValid())
	{
		MainMenuColumnBox->SetVisibility(EVisibility::Collapsed);
	}
	if (SettingsOverlayRoot.IsValid())
	{
		SettingsOverlayRoot->SetVisibility(EVisibility::Visible);
	}
	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::CloseSettingsPanel()
{
	if (!bSettingsPanelVisible)
	{
		return;
	}

	bSettingsPanelVisible = false;
	if (SettingsOverlayRoot.IsValid())
	{
		SettingsOverlayRoot->SetVisibility(EVisibility::Collapsed);
	}
	if (bSettingsOpenedFromMainMenu && bMainMenuVisible && MainMenuColumnBox.IsValid())
	{
		MainMenuColumnBox->SetVisibility(EVisibility::Visible);
	}
	if (!bSettingsOpenedFromMainMenu && bPauseMenuVisible && PauseMenuOverlayRoot.IsValid())
	{
		PauseMenuOverlayRoot->SetVisibility(EVisibility::Visible);
	}
	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::RefreshSettingsDisplay()
{
	const float Sens = AATPlayerController::GetGlobalMouseSensitivity();
	const float Vol = AATPlayerController::GetGlobalMasterVolume();
	const float MusicVol = AATPlayerController::GetGlobalMusicVolume();
	const float SFXVol = AATPlayerController::GetGlobalSFXVolume();
	const float AmbientVol = AATPlayerController::GetGlobalAmbientVolume();
	const int32 Preset = AATPlayerController::GetGlobalGraphicsPreset();

	if (SensValueText.IsValid())
	{
		SensValueText->SetText(FText::FromString(FString::Printf(TEXT("%.2fx"), Sens)));
	}
	if (SensProgressBar.IsValid())
	{
		SensProgressBar->SetPercent(FMath::Clamp((Sens - 0.3f) / 2.2f, 0.0f, 1.0f));
	}
	if (VolValueText.IsValid())
	{
		VolValueText->SetText(FText::FromString(FString::Printf(TEXT("%%%d"), FMath::RoundToInt(Vol * 100.0f))));
	}
	if (VolProgressBar.IsValid())
	{
		VolProgressBar->SetPercent(FMath::Clamp(Vol, 0.0f, 1.0f));
	}
	if (MusicVolValueText.IsValid())
	{
		MusicVolValueText->SetText(FText::FromString(FString::Printf(TEXT("%%%d"), FMath::RoundToInt(MusicVol * 100.0f))));
	}
	if (MusicVolProgressBar.IsValid())
	{
		MusicVolProgressBar->SetPercent(FMath::Clamp(MusicVol, 0.0f, 1.0f));
	}
	if (SFXVolValueText.IsValid())
	{
		SFXVolValueText->SetText(FText::FromString(FString::Printf(TEXT("%%%d"), FMath::RoundToInt(SFXVol * 100.0f))));
	}
	if (SFXVolProgressBar.IsValid())
	{
		SFXVolProgressBar->SetPercent(FMath::Clamp(SFXVol, 0.0f, 1.0f));
	}
	if (AmbientVolValueText.IsValid())
	{
		AmbientVolValueText->SetText(FText::FromString(FString::Printf(TEXT("%%%d"), FMath::RoundToInt(AmbientVol * 100.0f))));
	}
	if (AmbientVolProgressBar.IsValid())
	{
		AmbientVolProgressBar->SetPercent(FMath::Clamp(AmbientVol, 0.0f, 1.0f));
	}
	if (GfxPresetText.IsValid())
	{
		const TCHAR* PresetLabel = (Preset == 0) ? TEXT("D\u00dc\u015e\u00dcK (Y\u00dcKSEK FPS)") : (Preset == 1 ? TEXT("ORTA (\u00d6NER\u0130LEN)") : TEXT("Y\u00dcKSEK"));
		GfxPresetText->SetText(FText::FromString(PresetLabel));
	}
	if (GfxLowText.IsValid())
	{
		GfxLowText->SetColorAndOpacity(Preset == 0 ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	if (GfxMedText.IsValid())
	{
		GfxMedText->SetColorAndOpacity(Preset == 1 ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	if (GfxHighText.IsValid())
	{
		GfxHighText->SetColorAndOpacity(Preset == 2 ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	const int32 DiffIdx = AATPlayerController::GetGlobalDifficultyIndex();
	if (DiffEasyText.IsValid())
	{
		DiffEasyText->SetColorAndOpacity(DiffIdx == 0 ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	if (DiffNormalText.IsValid())
	{
		DiffNormalText->SetColorAndOpacity(DiffIdx == 1 ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	if (DiffHardText.IsValid())
	{
		DiffHardText->SetColorAndOpacity(DiffIdx == 2 ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	if (ReduceMotionValueText.IsValid())
	{
		const bool bVal = AATPlayerController::GetGlobalReduceMotion();
		ReduceMotionValueText->SetText(FText::FromString(bVal ? TEXT("HAREKET AZALT: A\u00c7IK") : TEXT("HAREKET AZALT: KAPALI")));
		ReduceMotionValueText->SetColorAndOpacity(bVal ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	if (InvertYValueText.IsValid())
	{
		const bool bVal = AATPlayerController::GetGlobalInvertY();
		InvertYValueText->SetText(FText::FromString(bVal ? TEXT("Y-TERS: A\u00c7IK") : TEXT("Y-TERS: KAPALI")));
		InvertYValueText->SetColorAndOpacity(bVal ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	if (WalkieModeValueText.IsValid())
	{
		const bool bVal = AATPlayerController::GetGlobalToggleWalkie();
		WalkieModeValueText->SetText(FText::FromString(bVal ? TEXT("TELS\u0130Z: A\u00c7/KAPA") : TEXT("TELS\u0130Z: BASILI TUT")));
		WalkieModeValueText->SetColorAndOpacity(bVal ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
	if (LargeSubValueText.IsValid())
	{
		const bool bVal = AATPlayerController::GetGlobalLargeSubtitles();
		LargeSubValueText->SetText(FText::FromString(bVal ? TEXT("ALTYAZI: B\u00dcY\u00dcK") : TEXT("ALTYAZI: STANDART")));
		LargeSubValueText->SetColorAndOpacity(bVal ? ATCinematicPalette::KaelAccent : ATCinematicPalette::MutedSilver);
	}
}

void UATCinematicUIWidget::RefreshSubtitleStyle()
{
	if (DialogueBodyText.IsValid())
	{
		const float FontSize = AATPlayerController::GetGlobalLargeSubtitles() ? 18.5f : 14.5f;
		DialogueBodyText->SetFont(MakeATFont("Regular", FontSize, 15));
	}
}

void UATCinematicUIWidget::RefreshChapterSelectLabels()
{
	static const TCHAR* ChapterBaseTitles[5] = {
		TEXT("I  \u00b7  UYANI\u015e"),
		TEXT("II  \u00b7  D\u0130\u015eL\u0130 SALONU"),
		TEXT("III  \u00b7  SESLER LAB\u0130RENT\u0130"),
		TEXT("IV  \u00b7  AYIRAN MAK\u0130NE"),
		TEXT("V  \u00b7  SON AKTARIM")
	};

	const int32 HighestUnlocked = AATPlayerController::GetGlobalHighestUnlockedChapter();
	const int32 LastPlayed = AATPlayerController::GetGlobalLastPlayedChapter();

	for (int32 i = 0; i < 5; ++i)
	{
		if (!ChapterSelectTitleTexts[i].IsValid())
		{
			continue;
		}
		const int32 ChapterNum = i + 1;
		FString Label = ChapterBaseTitles[i];
		FLinearColor Color = ATCinematicPalette::WarmIvory;

		if (ChapterNum < HighestUnlocked)
		{
			Label += TEXT("   \u2713");
			Color = ATCinematicPalette::BrassGold;
		}
		else if (ChapterNum == LastPlayed && HighestUnlocked > 1)
		{
			Label += TEXT("   \u00b7   DEVAM");
			Color = ATCinematicPalette::KaelAccent;
		}

		ChapterSelectTitleTexts[i]->SetText(FText::FromString(Label));
		ChapterSelectTitleTexts[i]->SetColorAndOpacity(Color);
	}
}

void UATCinematicUIWidget::HandleNetworkErrorMessage(const FText& ErrorMsg)
{
	if (!CoopStatusBannerText.IsValid())
	{
		return;
	}

	if (ErrorMsg.IsEmpty())
	{
		CoopStatusBannerText->SetVisibility(EVisibility::Collapsed);
		return;
	}

	CoopStatusBannerText->SetText(ErrorMsg);
	CoopStatusBannerText->SetVisibility(EVisibility::HitTestInvisible);
	OpenMainMenu();
	if (MainMenuNavBox.IsValid())  { MainMenuNavBox->SetVisibility(EVisibility::Collapsed); }
	if (MainMenuCoopBox.IsValid()) { MainMenuCoopBox->SetVisibility(EVisibility::Visible); }
}

void UATCinematicUIWidget::UpdateInputModeForOverlays()
{
	AATPlayerController* PC = OwningATController.Get();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	const bool bNeedCursor =
		bMainMenuVisible ||
		bPauseMenuVisible ||
		bSettingsPanelVisible ||
		bNotebookOpen ||
		bChapterEndVisible ||
		bBadEndingVisible ||
		bCreditsVisible;

	PC->SetGameplayInputSuppressed(bNeedCursor);

	if (bNeedCursor)
	{
		TSharedPtr<SWidget> FocusTarget;
		if (bSettingsPanelVisible && SettingsPrimaryButton.IsValid())
		{
			FocusTarget = SettingsPrimaryButton;
		}
		else if (bPauseMenuVisible && PausePrimaryButton.IsValid())
		{
			FocusTarget = PausePrimaryButton;
		}
		else if (bMainMenuVisible && MainMenuPrimaryButton.IsValid())
		{
			FocusTarget = MainMenuPrimaryButton;
		}
		else if (bCreditsVisible && CreditsMenuButton.IsValid())
		{
			FocusTarget = CreditsMenuButton;
		}
		else if (bBadEndingVisible && RetryPrimaryButton.IsValid())
		{
			FocusTarget = RetryPrimaryButton;
		}
		else if (bChapterEndVisible && ContinuePrimaryButton.IsValid())
		{
			FocusTarget = ContinuePrimaryButton;
		}

		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		if (FocusTarget.IsValid())
		{
			Mode.SetWidgetToFocus(FocusTarget);
		}
		PC->SetInputMode(Mode);
		PC->SetShowMouseCursor(true);

		if (FocusTarget.IsValid() && FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetKeyboardFocus(FocusTarget, EFocusCause::SetDirectly);
		}
	}
	else
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
		if (FSlateApplication::IsInitialized())
		{
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
	}
}

FReply UATCinematicUIWidget::HandleContinueChapterClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.42f, 1.05f);
		PC->RequestTravelToNextChapter();
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleNextBeatClicked()
{
	AdvanceInterludeBeat();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleRetryDecisionClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.42f, 1.0f);
		PC->RequestRetryCh05Decision();
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleCloseNotebookClicked()
{
	CloseNotebook();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleShareEntryClicked()
{
	if (UATNotebookComponent* Notebook = CachedNotebookComp.Get())
	{
		if (CachedEntries.IsValidIndex(SelectedNotebookIndex))
		{
			Notebook->ShareEntryOverRadio(CachedEntries[SelectedNotebookIndex].EntryId);
		}
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleStartSoloClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.48f, 1.05f);
	}
	DismissMainMenu();
	DetectCurrentChapterIntro();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleOpenCoopClicked()
{
	if (MainMenuNavBox.IsValid())      { MainMenuNavBox->SetVisibility(EVisibility::Collapsed); }
	if (MainMenuCoopBox.IsValid())     { MainMenuCoopBox->SetVisibility(EVisibility::Visible); }
	if (MainMenuChaptersBox.IsValid()) { MainMenuChaptersBox->SetVisibility(EVisibility::Collapsed); }
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.40f, 1.02f);
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleOpenChaptersClicked()
{
	if (MainMenuNavBox.IsValid())      { MainMenuNavBox->SetVisibility(EVisibility::Collapsed); }
	if (MainMenuCoopBox.IsValid())     { MainMenuCoopBox->SetVisibility(EVisibility::Collapsed); }
	if (MainMenuChaptersBox.IsValid()) { MainMenuChaptersBox->SetVisibility(EVisibility::Visible); }
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.40f, 1.02f);
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleBackToMainNavClicked()
{
	if (MainMenuNavBox.IsValid())      { MainMenuNavBox->SetVisibility(EVisibility::Visible); }
	if (MainMenuCoopBox.IsValid())     { MainMenuCoopBox->SetVisibility(EVisibility::Collapsed); }
	if (MainMenuChaptersBox.IsValid()) { MainMenuChaptersBox->SetVisibility(EVisibility::Collapsed); }
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.36f, 0.94f);
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleHostCoopClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.48f, 1.05f);
		DismissMainMenu();
		PC->HostCoopSession();
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleJoinCoopClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.48f, 1.05f);
		const FString IP = CoopIPTextBox.IsValid() ? CoopIPTextBox->GetText().ToString() : TEXT("127.0.0.1");
		if (CoopStatusBannerText.IsValid())
		{
			CoopStatusBannerText->SetVisibility(EVisibility::Collapsed);
		}
		if (UATGameInstance* GI = GetWorld() ? Cast<UATGameInstance>(GetWorld()->GetGameInstance()) : nullptr)
		{
			GI->ClearLastNetworkErrorMessage();
		}
		DismissMainMenu();
		PC->JoinCoopSession(IP);
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleChapterSelectClicked(int32 ChapterIndex)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.48f, 1.05f);
		DismissMainMenu();
		if (ChapterIndex == 1)
		{
			DetectCurrentChapterIntro();
		}
		else
		{
			PC->TravelToChapterByIndex(ChapterIndex);
		}
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleOpenSettingsFromMainClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.40f, 1.0f);
	}
	OpenSettingsPanel(true);
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleOpenSettingsFromPauseClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.40f, 1.0f);
	}
	OpenSettingsPanel(false);
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleCloseSettingsClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.36f, 0.94f);
	}
	CloseSettingsPanel();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleResumeClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.40f, 1.05f);
	}
	ClosePauseMenu();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleRestartChapterClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.45f, 0.95f);
		ClosePauseMenu();
		PC->RestartCurrentChapter();
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleReturnToMainMenuClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.42f, 0.92f);
		ClosePauseMenu();
		PC->ReturnToMainMenu();
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleQuitClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->QuitGameRequested();
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleAdjustSensitivityClicked(float Delta)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyMouseSensitivity(AATPlayerController::GetGlobalMouseSensitivity() + Delta);
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.34f, 1.05f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleAdjustVolumeClicked(float Delta)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyMasterVolume(AATPlayerController::GetGlobalMasterVolume() + Delta);
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.42f, 1.0f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleAdjustMusicVolumeClicked(float Delta)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyMusicVolume(AATPlayerController::GetGlobalMusicVolume() + Delta);
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.38f, 1.02f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleAdjustSFXVolumeClicked(float Delta)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplySFXVolume(AATPlayerController::GetGlobalSFXVolume() + Delta);
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.44f, 1.04f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleAdjustAmbientVolumeClicked(float Delta)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyAmbientVolume(AATPlayerController::GetGlobalAmbientVolume() + Delta);
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.38f, 0.96f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleSelectGraphicsPresetClicked(int32 PresetIndex)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyGraphicsPreset(PresetIndex);
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.42f, 1.02f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleToggleReduceMotionClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyReduceMotion(!AATPlayerController::GetGlobalReduceMotion());
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.36f, 1.04f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleToggleInvertYClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyInvertY(!AATPlayerController::GetGlobalInvertY());
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.36f, 1.04f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleToggleWalkieModeClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyToggleWalkie(!AATPlayerController::GetGlobalToggleWalkie());
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.36f, 1.04f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleToggleLargeSubtitlesClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyLargeSubtitles(!AATPlayerController::GetGlobalLargeSubtitles());
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.36f, 1.04f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleSelectDifficultyClicked(int32 DifficultyIndex)
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->ApplyDifficulty(DifficultyIndex);
		PC->PlayUISound(TEXT("/Game/Free_Sounds_Pack/cue/Interface_3-3_Cue.Interface_3-3_Cue"), 0.40f, 1.04f);
	}
	RefreshSettingsDisplay();
	return FReply::Handled();
}
