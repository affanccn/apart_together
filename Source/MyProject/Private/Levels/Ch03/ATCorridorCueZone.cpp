// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch03/ATCorridorCueZone.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch03/ATMazeMapConsole.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATCorridorCueZone::AATCorridorCueZone()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(150.0f, 150.0f, 140.0f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void AATCorridorCueZone::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AATCorridorCueZone::OnTriggerBeginOverlap);
	}
}

void AATCorridorCueZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Line2TimerHandle);
		World->GetTimerManager().ClearTimer(Line3TimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void AATCorridorCueZone::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (!PlayerCharacter || (TriggerRole != EATPlayerRole::None && PlayerCharacter->GetPlayerRole() != TriggerRole))
	{
		return;
	}

	if (ProximityCueSound)
	{
		const UWorld* World = GetWorld();
		const double Now = World ? World->GetTimeSeconds() : 0.0;
		if ((Now - LastCuePlayTime) >= 3.0)
		{
			LastCuePlayTime = Now;
			bool bTrustBonusActive = false;
			if (World)
			{
				for (TActorIterator<AATMazeMapConsole> It(World); It; ++It)
				{
					if (*It && (*It)->IsMapShutDown())
					{
						bTrustBonusActive = true;
						break;
					}
				}
			}
			UATAudioSubsystem::PlayWorldSFX(
				this,
				ProximityCueSound,
				GetActorLocation(),
				bTrustBonusActive ? 1.15f : 0.90f,
				bTrustBonusActive ? 1.04f : 1.0f);

			if (AATPlayerController* LocalATPC = Cast<AATPlayerController>(PlayerCharacter->GetController()))
			{
				const FText CueText = AudioCueSubtitle.IsEmpty()
					? FText::FromString(TEXT("[Yak\u0131nda mekanik ray / buhar sesi yank\u0131lan\u0131yor]"))
					: AudioCueSubtitle;
				LocalATPC->ShowLocalAudioCueSubtitle(FText::FromString(TEXT("SES \u0130PUCU")), CueText, 3.0f);
			}
		}
	}

	if (!HasAuthority())
	{
		return;
	}

	if (bOneShotDialogue && bHasPlayedDialogue)
	{
		return;
	}

	bHasPlayedDialogue = true;

	UWorld* World = GetWorld();
	if (AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr)
	{
		if (bAdvanceToMazeNavigationStage && GS->GetChapter3Stage() == EATChapter3Stage::Intro)
		{
			GS->SetChapter3Stage(EATChapter3Stage::MazeNavigation);
		}

		if (!FirstLine.IsEmpty())
		{
			GS->Multicast_BroadcastDialogue(FirstSpeaker, FirstLine, FirstDuration);
		}
	}

	if (World && !SecondLine.IsEmpty())
	{
		World->GetTimerManager().ClearTimer(Line2TimerHandle);
		World->GetTimerManager().SetTimer(Line2TimerHandle, this, &AATCorridorCueZone::PlaySecondLine, FMath::Max(0.1f, SecondDelay), false);
	}

	if (World && !ThirdLine.IsEmpty())
	{
		World->GetTimerManager().ClearTimer(Line3TimerHandle);
		World->GetTimerManager().SetTimer(Line3TimerHandle, this, &AATCorridorCueZone::PlayThirdLine, FMath::Max(0.2f, ThirdDelay), false);
	}
}

void AATCorridorCueZone::PlaySecondLine()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(SecondSpeaker, SecondLine, SecondDuration);
	}
}

void AATCorridorCueZone::PlayThirdLine()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(ThirdSpeaker, ThirdLine, ThirdDuration);
	}
}
