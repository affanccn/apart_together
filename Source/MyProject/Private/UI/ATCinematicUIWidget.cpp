// Copyright Epic Games, Inc. All Rights Reserved.

#include "UI/ATCinematicUIWidget.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Characters/ATPlayerBase.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Styling/CoreStyle.h"
#include "Systems/Notebook/ATNotebookComponent.h"
#include "TimerManager.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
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

	EirenPortraitTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Textures/T_Portrait_Eiren.T_Portrait_Eiren"));
	KaelPortraitTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/ApartTogether/UI/Textures/T_Portrait_Kael.T_Portrait_Kael"));

	auto SetupPortraitBrush = [](FSlateBrush& Brush, UTexture2D* Tex, float Size)
	{
		Brush = FSlateBrush();
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.ImageType = ESlateBrushImageType::FullColor;
		Brush.Tiling = ESlateBrushTileType::NoTile;
		Brush.SetImageSize(FVector2f(Size, Size));
		Brush.SetResourceObject(Tex);
	};

	SetupPortraitBrush(EirenPortraitBrush, EirenPortraitTex, 56.0f);
	SetupPortraitBrush(KaelPortraitBrush, KaelPortraitTex, 56.0f);
	ActiveRolePortraitBrush = EirenPortraitBrush;
	ActiveSpeakerPortraitBrush = EirenPortraitBrush;

	BrassOutlineButtonStyle = FButtonStyle()
		.SetNormal(FSlateRoundedBoxBrush(FLinearColor(0.05f, 0.06f, 0.08f, 0.90f), 2.0f, ATCinematicPalette::BrassGold, 1.2f))
		.SetHovered(FSlateRoundedBoxBrush(FLinearColor(0.16f, 0.13f, 0.07f, 0.96f), 2.0f, ATCinematicPalette::KaelAccent, 1.5f))
		.SetPressed(FSlateRoundedBoxBrush(FLinearColor(0.24f, 0.19f, 0.09f, 1.0f), 2.0f, ATCinematicPalette::WarmIvory, 1.5f))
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
}

TSharedRef<SWidget> UATCinematicUIWidget::RebuildWidget()
{
	return SNew(SOverlay)

		// ============================================================
		// 1. TOP-LEFT: ATMOSPHERIC CHARACTER ROLE MEDALLION
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(32.0f, 26.0f, 0.0f, 0.0f))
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
				SNew(SImage)
				.Image(&ReticleDotBrush)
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
			SAssignNew(KeyLegendText, STextBlock)
			.Font(MakeATFont("Regular", 9.5f, 60))
			.ColorAndOpacity(FLinearColor(0.86f, 0.84f, 0.78f, 0.50f))
			.ShadowOffset(FVector2D(1.0f, 1.0f))
			.ShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f))
			.Text(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [J] G\u00fcnl\u00fck   \u00b7   [F] Fener")))
		]

		// ============================================================
		// 5. BOTTOM-CENTER: LEDGE / STEAM TENSION BAR
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 182.0f))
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
						SNew(SBorder)
						.BorderImage(&TensionTrackBrush)
						.Padding(FMargin(1.0f))
						.HAlign(HAlign_Left)
						[
							SAssignNew(TensionFillBox, SBox)
							.WidthOverride(278.0f)
							[
								SNew(SBorder)
								.BorderImage(&TensionFillBrush)
							]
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
									.Text(FText::FromString(TEXT("EIREN'IN G\u00dcNL\u00dc\u011e\u00dc")))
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
									.Text(FText::FromString(TEXT("[J / ESC] G\u00fcnl\u00fc\u011f\u00fc Kapat")))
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
		// 8. FULLSCREEN: CINEMATIC CHAPTER END / BAD ENDING / CREDITS
		// ============================================================
		+ SOverlay::Slot()
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(CinematicOverlayRoot, SOverlay)
			.Visibility(EVisibility::Collapsed)
			// Dark curtain backdrop
			+ SOverlay::Slot()
			[
				SAssignNew(CinematicCurtainBorder, SBorder)
				.BorderImage(&CurtainBrush)
				.BorderBackgroundColor(FLinearColor(0.014f, 0.016f, 0.022f, 0.86f))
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
					.HeightOverride(84.0f)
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
					.HeightOverride(84.0f)
				]
			]
			// Centered editorial card
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox)
				.MaxDesiredWidth(780.0f)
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
					.Padding(FMargin(0.0f, 14.0f, 0.0f, 14.0f))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SBox)
							.WidthOverride(130.0f)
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
							.Font(MakeATFont("Regular", 11.0f, 0))
							.ColorAndOpacity(ATCinematicPalette::BrassGold)
							.Text(FText::FromString(TEXT("\u25c6")))
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SBox)
							.WidthOverride(130.0f)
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
						.Font(MakeATFont("Light", 28.0f, 240))
						.ColorAndOpacity(ATCinematicPalette::WarmIvory)
						.Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 10.0f, 0.0f, 0.0f))
					[
						SAssignNew(EndSubtitleText, STextBlock)
						.Font(MakeATFont("Regular", 14.0f, 40))
						.ColorAndOpacity(ATCinematicPalette::MutedSilver)
						.AutoWrapText(true)
						.Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 18.0f, 0.0f, 26.0f))
					[
						SAssignNew(EndEpigraphText, STextBlock)
						.Font(MakeATFont("Italic", 13.0f, 20))
						.ColorAndOpacity(FLinearColor(0.84f, 0.78f, 0.64f, 0.90f))
						.AutoWrapText(true)
						.Justification(ETextJustify::Center)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 0.0f, 0.0f, 22.0f))
					[
						SAssignNew(EndProgressTrackBox, SBox)
						.WidthOverride(260.0f)
						.HeightOverride(2.5f)
						.Visibility(EVisibility::Collapsed)
						[
							SNew(SBorder)
							.BorderImage(&TensionTrackBrush)
							.Padding(FMargin(0.0f))
							.HAlign(HAlign_Left)
							[
								SAssignNew(EndProgressFillBox, SBox)
								.WidthOverride(260.0f)
								[
									SNew(SImage)
									.Image(&BrassHairlineBrush)
								]
							]
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					[
						SAssignNew(ContinueButtonBox, SBox)
						.Visibility(EVisibility::Collapsed)
						[
							SNew(SButton)
							.ButtonStyle(&BrassOutlineButtonStyle)
							.OnClicked(FOnClicked::CreateUObject(this, &UATCinematicUIWidget::HandleContinueChapterClicked))
							[
								SNew(STextBlock)
								.Font(MakeATFont("Bold", 11.0f, 180))
								.ColorAndOpacity(ATCinematicPalette::WarmIvory)
								.Text(FText::FromString(TEXT("SONRAK\u0130 B\u00d6L\u00dcME GE\u00c7   \u2192   [ENTER]")))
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
							SNew(SButton)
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
}

void UATCinematicUIWidget::NativeConstruct()
{
	Super::NativeConstruct();

	DetectCurrentChapterIntro();
	TryBindGameState();
	RefreshRoleMedallion();
}

void UATCinematicUIWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BindGameStateTimerHandle);

		if (bBoundToGameState)
		{
			if (AATGameState* GS = World->GetGameState<AATGameState>())
			{
				GS->OnDialogueBroadcast.RemoveDynamic(this, &UATCinematicUIWidget::HandleDialogueBroadcast);
				GS->OnRadioSignalBroadcast.RemoveDynamic(this, &UATCinematicUIWidget::HandleRadioSignalBroadcast);
				GS->OnChapter1StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter1StageChanged);
				GS->OnChapter2StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter2StageChanged);
				GS->OnChapter3StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter3StageChanged);
				GS->OnChapter4StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter4StageChanged);
				GS->OnChapter5StageChanged.RemoveDynamic(this, &UATCinematicUIWidget::HandleChapter5StageChanged);
				GS->OnCh05FinaleCreditsReady.RemoveDynamic(this, &UATCinematicUIWidget::HandleCh05FinaleCreditsReady);
			}
			bBoundToGameState = false;
		}
	}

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
	KeyLegendText.Reset();
	IntroBannerContainer.Reset();
	IntroChapterEyebrowText.Reset();
	IntroChapterTitleText.Reset();
	InteractPromptContainer.Reset();
	InteractPromptText.Reset();
	TensionContainer.Reset();
	TensionLabelText.Reset();
	TensionFillBox.Reset();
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
	CinematicCurtainBorder.Reset();
	CinematicLetterboxTop.Reset();
	CinematicLetterboxBottom.Reset();
	EndEyebrowText.Reset();
	EndHeadingText.Reset();
	EndSubtitleText.Reset();
	EndEpigraphText.Reset();
	EndProgressTrackBox.Reset();
	EndProgressFillBox.Reset();
	ContinueButtonBox.Reset();
	RetryButtonBox.Reset();

	Super::ReleaseSlateResources(bReleaseChildren);
}

void UATCinematicUIWidget::TryBindGameState()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AATGameState* GS = World->GetGameState<AATGameState>())
	{
		if (!bBoundToGameState)
		{
			bBoundToGameState = true;
			GS->OnDialogueBroadcast.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleDialogueBroadcast);
			GS->OnRadioSignalBroadcast.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleRadioSignalBroadcast);
			GS->OnChapter1StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter1StageChanged);
			GS->OnChapter2StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter2StageChanged);
			GS->OnChapter3StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter3StageChanged);
			GS->OnChapter4StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter4StageChanged);
			GS->OnChapter5StageChanged.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleChapter5StageChanged);
			GS->OnCh05FinaleCreditsReady.AddUniqueDynamic(this, &UATCinematicUIWidget::HandleCh05FinaleCreditsReady);
		}
	}
	else
	{
		World->GetTimerManager().SetTimer(BindGameStateTimerHandle, this, &UATCinematicUIWidget::TryBindGameState, 0.2f, false);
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

	// 2. Smooth Contextual Interaction Prompt Fade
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
	}

	// 3. Smooth Subtitle Fade
	if (SubtitleContainer.IsValid())
	{
		if (SubtitleTimeRemaining > 0.0f)
		{
			SubtitleTimeRemaining = FMath::Max(0.0f, SubtitleTimeRemaining - InDeltaTime);
			SubtitleAlpha = FMath::Min(1.0f, SubtitleAlpha + InDeltaTime * 5.0f);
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

			// 5. Tension Bar (Ledge Hang / Steam Trap)
			if (TensionContainer.IsValid() && TensionLabelText.IsValid() && TensionFillBox.IsValid())
			{
				if (ATPlayer->IsHangingOnLedge())
				{
					const float Ratio = FMath::Clamp(ATPlayer->GetLedgeRemainingRatio(), 0.0f, 1.0f);
					TensionContainer->SetVisibility(EVisibility::HitTestInvisible);
					TensionLabelText->SetText(FText::FromString(TEXT("TUTUNMA G\u00dcC\u00dc   \u00b7   [SPACE / E: BIRAK]")));
					TensionFillBox->SetWidthOverride(278.0f * Ratio);
				}
				else if (ATPlayer->IsInSteamTrap())
				{
					TensionContainer->SetVisibility(EVisibility::HitTestInvisible);
					TensionLabelText->SetText(FText::FromString(TEXT("BUHAR TUZA\u011eI AKT\u0130F   \u00b7   TAHL\u0130YE VANASINI BULUN")));
					TensionFillBox->SetWidthOverride(278.0f);
				}
				else
				{
					TensionContainer->SetVisibility(EVisibility::Collapsed);
				}
			}
		}
	}

	// 6. Chapter End Curtain Fade + Auto-Transition Progress Bar
	if ((bChapterEndVisible || bBadEndingVisible || bCreditsVisible) && CinematicOverlayRoot.IsValid())
	{
		CinematicCurtainAlpha = FMath::Min(1.0f, CinematicCurtainAlpha + InDeltaTime * 1.4f);
		CinematicOverlayRoot->SetRenderOpacity(CinematicCurtainAlpha);

		if (CinematicCurtainBorder.IsValid())
		{
			const float CurtainBgAlpha = bCreditsVisible ? 0.96f : (bBadEndingVisible ? 0.90f : 0.86f);
			CinematicCurtainBorder->SetBorderBackgroundColor(FLinearColor(0.014f, 0.016f, 0.022f, CurtainBgAlpha));
		}

		if (bChapterEndVisible && EndProgressFillBox.IsValid())
		{
			ChapterEndAutoElapsed = FMath::Min(ChapterEndAutoTotal, ChapterEndAutoElapsed + InDeltaTime);
			const float RemainingFrac = FMath::Clamp(1.0f - (ChapterEndAutoElapsed / FMath::Max(0.1f, ChapterEndAutoTotal)), 0.0f, 1.0f);
			EndProgressFillBox->SetWidthOverride(260.0f * RemainingFrac);
		}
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
			KeyLegendText->SetText(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [Tab] G\u00fcnl\u00fck   \u00b7   [F] Fener   \u00b7   [Q] Karakter")));
#else
			KeyLegendText->SetText(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [Tab] G\u00fcnl\u00fck   \u00b7   [F] Fener")));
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
			KeyLegendText->SetText(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz   \u00b7   [Q] Karakter")));
#else
			KeyLegendText->SetText(FText::FromString(TEXT("[E] Etkile\u015fim   \u00b7   [V] Telsiz")));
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
	CachedNotebookComp = NotebookComp;
	if (NotebookComp)
	{
		CachedEntries = NotebookComp->GetEntries();
	}
	else
	{
		CachedEntries.Reset();
	}

	RefreshNotebookEntriesUI();
}

void UATCinematicUIWidget::ToggleNotebook()
{
	if (bChapterEndVisible || bCreditsVisible)
	{
		return;
	}

	bNotebookOpen = !bNotebookOpen;
	if (NotebookOverlayRoot.IsValid())
	{
		NotebookOverlayRoot->SetVisibility(bNotebookOpen ? EVisibility::Visible : EVisibility::Collapsed);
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

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::RefreshNotebookEntriesUI()
{
	if (!NotebookListScroll.IsValid())
	{
		return;
	}

	NotebookListScroll->ClearChildren();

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

		NotebookListScroll->AddSlot()
		.Padding(FMargin(0.0f, 0.0f, 0.0f, 6.0f))
		[
			SNew(SButton)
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
				SNew(STextBlock)
				.Font(MakeATFont(bSelected ? "Bold" : "Regular", 11.0f, 20))
				.ColorAndOpacity(ATCinematicPalette::SepiaInk)
				.AutoWrapText(true)
				.Text(FText::FromString(DisplayTitle))
			]
		];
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

	if (bSelectionChanged)
	{
		RefreshNotebookEntriesUI();
	}
}

void UATCinematicUIWidget::HandleDialogueBroadcast(const FText& SpeakerName, const FText& DialogueLine, float Duration)
{
	if (!SpeakerNameText.IsValid() || !DialogueBodyText.IsValid())
	{
		return;
	}

	const FString SpeakerUpper = SpeakerName.ToString().ToUpper();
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

void UATCinematicUIWidget::ShowChapterEndScreen(int32 CompletedChapterIndex)
{
	CloseNotebook();

	bChapterEndVisible = true;
	bBadEndingVisible = false;
	bCreditsVisible = false;
	CinematicCurtainAlpha = 0.0f;
	ChapterEndAutoElapsed = 0.0f;

	FString Heading;
	FString Subtitle;
	FString Epigraph;

	switch (CompletedChapterIndex)
	{
	case 1:
		Heading = TEXT("B \u00d6 L \u00dc M   I   T A M A M L A N D I");
		Subtitle = TEXT("U Y A N I \u015e");
		Epigraph = TEXT("\u201cAyr\u0131 katlara \u00e7ekildiniz. Art\u0131k aran\u0131zdaki tek ba\u011f telsizdeki ses.\u201d");
		break;
	case 2:
		Heading = TEXT("B \u00d6 L \u00dc M   II   T A M A M L A N D I");
		Subtitle = TEXT("D \u0130 \u015e L \u0130   S A L O N U");
		Epigraph = TEXT("\u201cU\u00e7urumun k\u0131y\u0131s\u0131nda g\u00fcven, demir raylardan daha sa\u011flamd\u0131.\u201d");
		break;
	case 3:
		Heading = TEXT("B \u00d6 L \u00dc M   III   T A M A M L A N D I");
		Subtitle = TEXT("S E S L E R   L A B \u0130 R E N T \u0130");
		Epigraph = TEXT("\u201cHarita yalan s\u00f6yledi\u011finde, ger\u00e7e\u011fi yaln\u0131zca dinleyenler duydu.\u201d");
		break;
	default:
		Heading = TEXT("B \u00d6 L \u00dc M   IV   T A M A M L A N D I");
		Subtitle = TEXT("A Y I R A N   M A K \u0130 N E");
		Epigraph = TEXT("\u201c\u00dc\u00e7 y\u0131l sonra ilk kez, ikisi de ayn\u0131 kap\u0131dan \u00e7\u0131kmak i\u00e7in yola koyuldu.\u201d");
		break;
	}

	if (EndEyebrowText.IsValid())  { EndEyebrowText->SetText(FText::FromString(TEXT("A P A R T   T O G E T H E R"))); }
	if (EndHeadingText.IsValid())  { EndHeadingText->SetText(FText::FromString(Heading)); }
	if (EndSubtitleText.IsValid()) { EndSubtitleText->SetText(FText::FromString(Subtitle)); }
	if (EndEpigraphText.IsValid()) { EndEpigraphText->SetText(FText::FromString(Epigraph)); }

	if (EndProgressTrackBox.IsValid()) { EndProgressTrackBox->SetVisibility(EVisibility::HitTestInvisible); }
	if (ContinueButtonBox.IsValid())   { ContinueButtonBox->SetVisibility(EVisibility::Visible); }
	if (RetryButtonBox.IsValid())      { RetryButtonBox->SetVisibility(EVisibility::Collapsed); }

	if (CinematicOverlayRoot.IsValid())
	{
		CinematicOverlayRoot->SetRenderOpacity(0.0f);
		CinematicOverlayRoot->SetVisibility(EVisibility::Visible);
	}

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::ShowBadEndingScreen(EATCh05EndingType EndingType)
{
	CloseNotebook();

	bChapterEndVisible = false;
	bBadEndingVisible = true;
	bCreditsVisible = false;
	CinematicCurtainAlpha = 0.0f;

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

	if (EndProgressTrackBox.IsValid()) { EndProgressTrackBox->SetVisibility(EVisibility::Collapsed); }
	if (ContinueButtonBox.IsValid())   { ContinueButtonBox->SetVisibility(EVisibility::Collapsed); }
	if (RetryButtonBox.IsValid())      { RetryButtonBox->SetVisibility(EVisibility::Visible); }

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

	bChapterEndVisible = false;
	bBadEndingVisible = false;
	bCreditsVisible = true;
	CinematicCurtainAlpha = 0.0f;

	if (EndEyebrowText.IsValid())  { EndEyebrowText->SetText(FText::FromString(TEXT("G E R \u00c7 E K   S O N   \u00b7   D E N G E"))); }
	if (EndHeadingText.IsValid())  { EndHeadingText->SetText(FText::FromString(TEXT("A P A R T   T O G E T H E R"))); }
	if (EndSubtitleText.IsValid()) { EndSubtitleText->SetText(FText::FromString(TEXT("\u201c\u0130ki ayr\u0131 oda. Tek bir denge. G\u00fcne\u015f \u0131\u015f\u0131\u011f\u0131na birlikte \u00e7\u0131kt\u0131n\u0131z.\u201d"))); }
	if (EndEpigraphText.IsValid()) { EndEpigraphText->SetText(FText::FromString(TEXT("Oynad\u0131\u011f\u0131n\u0131z i\u00e7in te\u015fekk\u00fcrler."))); }

	if (EndProgressTrackBox.IsValid()) { EndProgressTrackBox->SetVisibility(EVisibility::Collapsed); }
	if (ContinueButtonBox.IsValid())   { ContinueButtonBox->SetVisibility(EVisibility::Collapsed); }
	if (RetryButtonBox.IsValid())      { RetryButtonBox->SetVisibility(EVisibility::Collapsed); }

	if (CinematicOverlayRoot.IsValid())
	{
		CinematicOverlayRoot->SetRenderOpacity(0.0f);
		CinematicOverlayRoot->SetVisibility(EVisibility::Visible);
	}

	UpdateInputModeForOverlays();
}

void UATCinematicUIWidget::UpdateInputModeForOverlays()
{
	AATPlayerController* PC = OwningATController.Get();
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	const bool bNeedCursor = bNotebookOpen || bChapterEndVisible || bBadEndingVisible;
	if (bNeedCursor)
	{
		FInputModeGameAndUI Mode;
		Mode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(Mode);
		PC->SetShowMouseCursor(true);
	}
	else
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}
}

FReply UATCinematicUIWidget::HandleContinueChapterClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
		PC->RequestTravelToNextChapter();
	}
	return FReply::Handled();
}

FReply UATCinematicUIWidget::HandleRetryDecisionClicked()
{
	if (AATPlayerController* PC = OwningATController.Get())
	{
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
