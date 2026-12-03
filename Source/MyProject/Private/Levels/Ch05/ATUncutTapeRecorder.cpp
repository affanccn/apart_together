// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch05/ATUncutTapeRecorder.h"
#include "Characters/ATPlayerBase.h"
#include "Components/TextRenderComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "Systems/Notebook/ATNotebookComponent.h"
#include "TimerManager.h"

AATUncutTapeRecorder::AATUncutTapeRecorder()
{
	RequiredRole = EATPlayerRole::None;
	DefaultPromptText = FText::FromString(TEXT("Tam Ses Kayd\u0131 ve Gizli Not [E]"));

	LabelText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LabelText"));
	LabelText->SetupAttachment(SceneRoot);
	LabelText->SetRelativeLocation(FVector(0.0f, 0.0f, 76.0f));
	LabelText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	LabelText->SetHorizontalAlignment(EHTA_Center);
	LabelText->SetVerticalAlignment(EVRTA_TextCenter);
	LabelText->SetWorldSize(18.0f);
	LabelText->SetTextRenderColor(FColor(140, 235, 175, 255));
	LabelText->SetText(FText::FromString(TEXT("USTANIN \u00c7\u0130FT\u0130 - TAM KAYIT")));
}

void AATUncutTapeRecorder::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DecisionStartTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void AATUncutTapeRecorder::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATUncutTapeRecorder, bHasBeenPlayed);
}

FText AATUncutTapeRecorder::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	return bHasBeenPlayed
		? FText::FromString(TEXT("Tam Kayd\u0131 Tekrar Dinle [E]"))
		: DefaultPromptText;
}

void AATUncutTapeRecorder::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	bHasBeenPlayed = true;

	if (TapePlaySound)
	{
		Multicast_PlayTapeSound();
	}

	if (AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn))
	{
		if (PlayerCharacter->HasNotebookAccess())
		{
			if (UATNotebookComponent* Notebook = PlayerCharacter->GetNotebookComponent())
			{
				for (const FATNotebookEntry& Entry : OptionalNotebookEntries)
				{
					Notebook->AddEntryAuthority(Entry);
				}
			}
		}
	}

	UWorld* World = GetWorld();
	if (AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr)
	{
		if (!TapeTranscript.IsEmpty())
		{
			const FText Speaker = TapeSpeaker.IsEmpty()
				? FText::FromString(TEXT("KIRPILMAMI\u015e KAYIT (MAREN & ILYA)"))
				: TapeSpeaker;
			GS->Multicast_BroadcastDialogue(Speaker, TapeTranscript, TranscriptDuration);
		}
	}

	if (bStartsFinalDecisionAfterPlay && World)
	{
		World->GetTimerManager().ClearTimer(DecisionStartTimerHandle);
		World->GetTimerManager().SetTimer(
			DecisionStartTimerHandle,
			this,
			&AATUncutTapeRecorder::OnDecisionStartTimer,
			FMath::Max(1.5f, TranscriptDuration + 0.8f),
			false);
	}
}

void AATUncutTapeRecorder::OnDecisionStartTimer()
{
	if (!HasAuthority())
	{
		return;
	}

	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		if (GS->GetChapter5Stage() == EATChapter5Stage::SecretBayOpen)
		{
			GS->StartCh05FinalDecisionAuthority();
		}
	}
}

void AATUncutTapeRecorder::Multicast_PlayTapeSound_Implementation()
{
	if (TapePlaySound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, TapePlaySound, GetActorLocation());
	}
}
