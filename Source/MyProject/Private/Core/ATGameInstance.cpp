// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATGameInstance.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Fonts/SlateFontInfo.h"
#include "Styling/CoreStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"

void UATGameInstance::Init()
{
	Super::Init();

	if (!IsDedicatedServerInstance())
	{
		PreLoadMapHandle = FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UATGameInstance::HandlePreLoadMap);
		PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UATGameInstance::HandlePostLoadMapWithWorld);
		if (GEngine)
		{
			NetworkFailureHandle = GEngine->OnNetworkFailure().AddUObject(this, &UATGameInstance::HandleNetworkFailure);
		}
	}
}

void UATGameInstance::Shutdown()
{
	if (NetworkFailureHandle.IsValid() && GEngine)
	{
		GEngine->OnNetworkFailure().Remove(NetworkFailureHandle);
		NetworkFailureHandle.Reset();
	}
	if (PreLoadMapHandle.IsValid())
	{
		FCoreUObjectDelegates::PreLoadMap.Remove(PreLoadMapHandle);
		PreLoadMapHandle.Reset();
	}
	if (PostLoadMapHandle.IsValid())
	{
		FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
		PostLoadMapHandle.Reset();
	}

	RemoveLoadingOverlayImmediate();
	Super::Shutdown();
}

void UATGameInstance::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString)
{
	RemoveLoadingOverlayImmediate();
	const FString Reason = ErrorString.IsEmpty()
		? TEXT("Sunucu ile ba\u011flant\u0131 kurulamad\u0131 veya ba\u011flant\u0131 koptu.")
		: ErrorString;
	LastNetworkErrorMessage = FText::FromString(FString::Printf(
		TEXT("BA\u011eLANTI HATASI: %s"),
		*Reason));
	NetworkErrorMessageDelegate.Broadcast(LastNetworkErrorMessage);
}

void UATGameInstance::HandlePreLoadMap(const FString& MapName)
{
	ShowLoadingOverlay(MapName);
}

void UATGameInstance::HandlePostLoadMapWithWorld(UWorld* LoadedWorld)
{
	if (LoadedWorld && LoadingOverlayWidget.IsValid())
	{
		BeginFadeOutOverlay();
	}
}

void UATGameInstance::ShowLoadingOverlay(const FString& MapName)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}

	RemoveLoadingOverlayImmediate();

	FText EyebrowText;
	FText TitleText;
	FText SubtitleText;
	ResolveChapterLoadingMetadata(MapName, EyebrowText, TitleText, SubtitleText);

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FSlateFontInfo EyebrowFont = FCoreStyle::GetDefaultFontStyle("Bold", 11);
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 26);
	const FSlateFontInfo SubtitleFont = FCoreStyle::GetDefaultFontStyle("Regular", 13);
	const FSlateFontInfo StatusFont = FCoreStyle::GetDefaultFontStyle("Bold", 10);

	const FLinearColor ObsidianBg(0.025f, 0.030f, 0.042f, 1.0f);
	const FLinearColor WarmBrass(0.84f, 0.67f, 0.36f, 1.0f);
	const FLinearColor WarmIvory(0.95f, 0.93f, 0.88f, 1.0f);
	const FLinearColor MutedSilver(0.65f, 0.69f, 0.75f, 1.0f);

	LoadingOverlayWidget =
		SNew(SBorder)
		.BorderImage(WhiteBrush)
		.BorderBackgroundColor(ObsidianBg)
		.Padding(FMargin(64.0f, 48.0f))
		[
			SNew(SOverlay)
			+ SOverlay::Slot()
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(FMargin(0.0f, 0.0f, 0.0f, 10.0f))
				[
					SNew(STextBlock)
					.Text(EyebrowText)
					.Font(EyebrowFont)
					.ColorAndOpacity(WarmBrass)
					.Justification(ETextJustify::Center)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(FMargin(0.0f, 0.0f, 0.0f, 14.0f))
				[
					SNew(SBox)
					.WidthOverride(220.0f)
					.HeightOverride(2.0f)
					[
						SNew(SImage)
						.Image(WhiteBrush)
						.ColorAndOpacity(WarmBrass)
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(FMargin(0.0f, 0.0f, 0.0f, 12.0f))
				[
					SNew(STextBlock)
					.Text(TitleText)
					.Font(TitleFont)
					.ColorAndOpacity(WarmIvory)
					.Justification(ETextJustify::Center)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				[
					SNew(STextBlock)
					.Text(SubtitleText)
					.Font(SubtitleFont)
					.ColorAndOpacity(MutedSilver)
					.Justification(ETextJustify::Center)
				]
			]
			+ SOverlay::Slot()
			.HAlign(HAlign_Right)
			.VAlign(VAlign_Bottom)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("HELYRION KALES\u0130   \u00b7   B\u00d6L\u00dcM Y\u00dcKLEN\u0130YOR...")))
				.Font(StatusFont)
				.ColorAndOpacity(WarmBrass)
			]
		];

	CurrentOverlayAlpha = 1.0f;
	bFadingOut = false;
	LoadingOverlayWidget->SetRenderOpacity(1.0f);
	GEngine->GameViewport->AddViewportWidgetContent(LoadingOverlayWidget.ToSharedRef(), 999);
}

void UATGameInstance::BeginFadeOutOverlay()
{
	if (!LoadingOverlayWidget.IsValid() || bFadingOut)
	{
		return;
	}

	bFadingOut = true;
	FadeTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
		FTickerDelegate::CreateUObject(this, &UATGameInstance::HandleFadeTicker));
}

bool UATGameInstance::HandleFadeTicker(float DeltaTime)
{
	if (!LoadingOverlayWidget.IsValid())
	{
		return false;
	}

	CurrentOverlayAlpha = FMath::Max(0.0f, CurrentOverlayAlpha - (DeltaTime / FadeOutDurationSeconds));
	LoadingOverlayWidget->SetRenderOpacity(CurrentOverlayAlpha);

	if (CurrentOverlayAlpha <= KINDA_SMALL_NUMBER)
	{
		RemoveLoadingOverlayImmediate();
		return false;
	}

	return true;
}

void UATGameInstance::RemoveLoadingOverlayImmediate()
{
	if (FadeTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(FadeTickerHandle);
		FadeTickerHandle.Reset();
	}

	if (LoadingOverlayWidget.IsValid())
	{
		if (GEngine && GEngine->GameViewport)
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(LoadingOverlayWidget.ToSharedRef());
		}
		LoadingOverlayWidget.Reset();
	}

	CurrentOverlayAlpha = 0.0f;
	bFadingOut = false;
}

void UATGameInstance::ResolveChapterLoadingMetadata(
	const FString& MapName,
	FText& OutEyebrow,
	FText& OutTitle,
	FText& OutSubtitle)
{
	if (MapName.Contains(TEXT("Ch05")))
	{
		OutEyebrow = FText::FromString(TEXT("B \u00d6 L \u00dc M   V"));
		OutTitle = FText::FromString(TEXT("S O N   A K T A R I M"));
		OutSubtitle = FText::FromString(TEXT("\u201c\u00c7ekirdek odas\u0131nda iki m\u00fch\u00fcr ve tek bir denge se\u00e7imi bekliyor.\u201d"));
	}
	else if (MapName.Contains(TEXT("Ch04")))
	{
		OutEyebrow = FText::FromString(TEXT("B \u00d6 L \u00dc M   I V"));
		OutTitle = FText::FromString(TEXT("A Y I R A N   M A K \u0130 N E"));
		OutSubtitle = FText::FromString(TEXT("\u201cEnerji hatlar\u0131 tek bir bedene y\u00fcklenemez; fedak\u00e2rl\u0131k de\u011fil payla\u015f\u0131m gerekir.\u201d"));
	}
	else if (MapName.Contains(TEXT("Ch03")))
	{
		OutEyebrow = FText::FromString(TEXT("B \u00d6 L \u00dc M   I I I"));
		OutTitle = FText::FromString(TEXT("S E S L E R   L A B \u0130 R E N T \u0130"));
		OutSubtitle = FText::FromString(TEXT("\u201cKaranl\u0131k koridorlarda yaln\u0131z sesler ve \u015femalar yolunu ayd\u0131nlat\u0131r.\u201d"));
	}
	else if (MapName.Contains(TEXT("Ch02")))
	{
		OutEyebrow = FText::FromString(TEXT("B \u00d6 L \u00dc M   I I"));
		OutTitle = FText::FromString(TEXT("D \u0130 \u015e L \u0130   S A L O N U"));
		OutSubtitle = FText::FromString(TEXT("\u201cPasl\u0131 k\u00f6pr\u00fcler ve buhar vanalar\u0131 yukar\u0131 t\u0131rman\u0131\u015f\u0131 bekliyor.\u201d"));
	}
	else if (MapName.Contains(TEXT("Transition")))
	{
		OutEyebrow = FText::FromString(TEXT("H E L Y R I O N   K A L E S \u0130"));
		OutTitle = FText::FromString(TEXT("S O N R A K \u0130   B \u00d6 L \u00dc M E   G E \u00c7 \u0130 L \u0130 Y O R"));
		OutSubtitle = FText::FromString(TEXT("\u201cBa\u011flant\u0131 korunuyor; yeni oda haz\u0131rlan\u0131yor\u2026\u201d"));
	}
	else
	{
		OutEyebrow = FText::FromString(TEXT("A P A R T   T O G E T H E R"));
		OutTitle = FText::FromString(TEXT("U Y A N I \u015e   O D A L A R I"));
		OutSubtitle = FText::FromString(TEXT("\u201c\u0130ki ayr\u0131 cam kabin, tek bir telsiz frekans\u0131.\u201d"));
	}
}
