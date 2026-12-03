// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch04/ATAudioTapeRecorder.h"
#include "Characters/ATPlayerBase.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "Systems/Notebook/ATNotebookComponent.h"

AATAudioTapeRecorder::AATAudioTapeRecorder()
{
	RequiredRole = EATPlayerRole::None;
	DefaultPromptText = FText::FromString(TEXT("Mekanik Ses Kayd\u0131n\u0131 Dinle [E]"));
}

void AATAudioTapeRecorder::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATAudioTapeRecorder, bHasBeenPlayed);
}

FText AATAudioTapeRecorder::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	return bHasBeenPlayed
		? FText::FromString(TEXT("Ses Kayd\u0131n\u0131 Tekrar Dinle [E]"))
		: DefaultPromptText;
}

void AATAudioTapeRecorder::Interact_Implementation(APawn* InstigatorPawn)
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

	AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	if (PlayerCharacter && PlayerCharacter->HasNotebookAccess())
	{
		if (UATNotebookComponent* Notebook = PlayerCharacter->GetNotebookComponent())
		{
			for (const FATNotebookEntry& Entry : OptionalNotebookEntries)
			{
				Notebook->AddEntryAuthority(Entry);
			}
		}
	}

	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		if (!TapeTranscript.IsEmpty())
		{
			const FText Speaker = TapeSpeaker.IsEmpty() ? FText::FromString(TEXT("SES KAYDI")) : TapeSpeaker;
			GS->Multicast_BroadcastDialogue(Speaker, TapeTranscript, TranscriptDuration);
		}

		if (PlayerCharacter)
		{
			GS->MarkCh04TapeHeardAuthority(PlayerCharacter->GetPlayerRole());
		}
	}
}

void AATAudioTapeRecorder::Multicast_PlayTapeSound_Implementation()
{
	if (TapePlaySound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, TapePlaySound, GetActorLocation());
	}
}
