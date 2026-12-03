// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch05/ATFinalDecisionConsole.h"
#include "Characters/ATPlayerBase.h"
#include "Components/TextRenderComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATFinalDecisionConsole::AATFinalDecisionConsole()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickInterval = 0.2f;
	RequiredRole = EATPlayerRole::None;
	DefaultPromptText = FText::FromString(TEXT("Son Karar\u0131 Se\u00e7 [E]"));

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
	StatusText->SetupAttachment(SceneRoot);
	StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 88.0f));
	StatusText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetVerticalAlignment(EVRTA_TextCenter);
	StatusText->SetWorldSize(17.0f);
	StatusText->SetTextRenderColor(FColor(240, 200, 90, 255));
}

void AATFinalDecisionConsole::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	bHasCachedDisplay = false;
	RefreshDisplay(EATChapter5Stage::Intro, 90.0f, 0.0f);
}

void AATFinalDecisionConsole::BeginPlay()
{
	Super::BeginPlay();
	bHasCachedDisplay = false;
	TryBindGameState();
}

void AATFinalDecisionConsole::TryBindGameState()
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
			GS->OnChapter5StageChanged.AddDynamic(this, &AATFinalDecisionConsole::HandleChapter5StageChanged);
		}
		HandleChapter5StageChanged(GS->GetChapter5Stage());
	}
	else
	{
		RefreshDisplay(EATChapter5Stage::Intro, 90.0f, 0.0f);
		World->GetTimerManager().SetTimer(BindRetryTimerHandle, this, &AATFinalDecisionConsole::TryBindGameState, 0.2f, false);
	}
}

void AATFinalDecisionConsole::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BindRetryTimerHandle);
		if (bBoundToGameState)
		{
			if (AATGameState* GS = World->GetGameState<AATGameState>())
			{
				GS->OnChapter5StageChanged.RemoveDynamic(this, &AATFinalDecisionConsole::HandleChapter5StageChanged);
			}
			bBoundToGameState = false;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AATFinalDecisionConsole::HandleChapter5StageChanged(EATChapter5Stage NewStage)
{
	SetActorTickEnabled(NewStage == EATChapter5Stage::FinalDecision);

	if (const AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		RefreshDisplay(NewStage, GS->GetCh05RemainingOverheatSeconds(), GS->GetCh05BalanceHoldProgress());
	}
	else
	{
		RefreshDisplay(NewStage, 90.0f, 0.0f);
	}
}

bool AATFinalDecisionConsole::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (!Super::CanInteract_Implementation(InstigatorPawn))
	{
		return false;
	}

	if (const AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		const EATChapter5Stage Stage = GS->GetChapter5Stage();
		if (Stage == EATChapter5Stage::BalanceAchieved || Stage == EATChapter5Stage::ReunionFinale)
		{
			return false;
		}
	}

	return true;
}

FText AATFinalDecisionConsole::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	const AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr;
	if (GS)
	{
		const EATChapter5Stage Stage = GS->GetChapter5Stage();
		if (Stage == EATChapter5Stage::Intro || Stage == EATChapter5Stage::CoreAlignment)
		{
			return FText::FromString(TEXT("\u00d6nce \u00c7ekirdek Halkalar\u0131n\u0131 ve Pistonlar\u0131 Hizalay\u0131n"));
		}
		if (Stage == EATChapter5Stage::BadEndingLocked)
		{
			return FText::FromString(TEXT("Son Kontrol Noktas\u0131ndan Tekrar Dene [E]"));
		}
	}

	if (!ConsoleActionDescription.IsEmpty())
	{
		return ConsoleActionDescription;
	}

	return DefaultPromptText;
}

void AATFinalDecisionConsole::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	if (!PlayerCharacter)
	{
		return;
	}

	if (PressSound)
	{
		Multicast_PlayPressSound();
	}

	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->SubmitCh05FinalChoiceAuthority(PlayerCharacter->GetPlayerRole(), ConsoleChoice);
	}
}

void AATFinalDecisionConsole::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (const AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		RefreshDisplay(
			GS->GetChapter5Stage(),
			GS->GetCh05RemainingOverheatSeconds(),
			GS->GetCh05BalanceHoldProgress());
	}
}

void AATFinalDecisionConsole::RefreshDisplay(EATChapter5Stage Stage, float RemainingSeconds, float BalanceProgress)
{
	if (!StatusText)
	{
		return;
	}

	const int32 Secs = FMath::CeilToInt(RemainingSeconds);
	const int32 Pct = (ConsoleChoice == EATFinalChoice::Balance && BalanceProgress > 0.0f)
		? FMath::RoundToInt(BalanceProgress * 100.0f)
		: -1;

	if (bHasCachedDisplay && Stage == LastDisplayedStage &&
		(Stage != EATChapter5Stage::FinalDecision || (Secs == LastDisplayedSecs && Pct == LastDisplayedPct)))
	{
		return;
	}

	bHasCachedDisplay = true;
	LastDisplayedStage = Stage;
	LastDisplayedSecs = Secs;
	LastDisplayedPct = Pct;

	if (Stage == EATChapter5Stage::BadEndingLocked)
	{
		StatusText->SetTextRenderColor(FColor(255, 90, 90, 255));
		StatusText->SetText(FText::FromString(TEXT("KILITLI\nTEKRAR DENE [E]")));
		return;
	}

	if (Stage == EATChapter5Stage::BalanceAchieved || Stage == EATChapter5Stage::ReunionFinale)
	{
		StatusText->SetTextRenderColor(FColor(120, 245, 145, 255));
		StatusText->SetText(FText::FromString(TEXT("DENGE KURULDU")));
		return;
	}

	if (Stage == EATChapter5Stage::FinalDecision)
	{
		if (Pct >= 0)
		{
			StatusText->SetTextRenderColor(FColor(120, 245, 145, 255));
			StatusText->SetText(FText::FromString(FString::Printf(TEXT("%s\nDENGE: %%%d (%ds)"), *ConsoleTitleASCII, Pct, Secs)));
		}
		else
		{
			StatusText->SetTextRenderColor(FColor(255, 170, 75, 255));
			StatusText->SetText(FText::FromString(FString::Printf(TEXT("%s\nSURE: %ds"), *ConsoleTitleASCII, Secs)));
		}
		return;
	}

	if (Stage == EATChapter5Stage::Intro || Stage == EATChapter5Stage::CoreAlignment)
	{
		StatusText->SetTextRenderColor(FColor(210, 175, 110, 255));
		StatusText->SetText(FText::FromString(TEXT("CEKIRDEK\nHIZALANMADI")));
		return;
	}

	StatusText->SetTextRenderColor(FColor(200, 220, 240, 255));
	StatusText->SetText(FText::FromString(ConsoleTitleASCII));
}

void AATFinalDecisionConsole::Multicast_PlayPressSound_Implementation()
{
	if (PressSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, PressSound, GetActorLocation());
	}
}
