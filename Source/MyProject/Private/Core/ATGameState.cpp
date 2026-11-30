// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATGameState.h"
#include "Net/UnrealNetwork.h"

AATGameState::AATGameState()
{
	bReplicates = true;
}

void AATGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATGameState, Chapter1Stage);
	DOREPLIFETIME(AATGameState, Chapter2Stage);
	DOREPLIFETIME(AATGameState, Chapter3Stage);
	DOREPLIFETIME(AATGameState, bHasActiveCheckpoint);
	DOREPLIFETIME(AATGameState, CurrentCheckpointTag);
	DOREPLIFETIME(AATGameState, CurrentCheckpointLocation);
	DOREPLIFETIME(AATGameState, CurrentCheckpointRotation);
}

void AATGameState::SetChapter1Stage(EATChapter1Stage NewStage)
{
	if (!HasAuthority() || Chapter1Stage == NewStage)
	{
		return;
	}

	Chapter1Stage = NewStage;
	OnRep_Chapter1Stage();
}

void AATGameState::SetChapter2Stage(EATChapter2Stage NewStage)
{
	if (!HasAuthority() || Chapter2Stage == NewStage)
	{
		return;
	}

	Chapter2Stage = NewStage;
	OnRep_Chapter2Stage();
}

void AATGameState::SetChapter3Stage(EATChapter3Stage NewStage)
{
	if (!HasAuthority() || Chapter3Stage == NewStage)
	{
		return;
	}

	Chapter3Stage = NewStage;
	OnRep_Chapter3Stage();
}

void AATGameState::SetCheckpointAuthority(FName InTag, const FVector& InLocation, const FRotator& InRotation)
{
	if (!HasAuthority())
	{
		return;
	}

	bHasActiveCheckpoint = true;
	CurrentCheckpointTag = InTag;
	CurrentCheckpointLocation = InLocation;
	CurrentCheckpointRotation = InRotation;
}

void AATGameState::OnRep_Chapter1Stage()
{
	OnChapter1StageChanged.Broadcast(Chapter1Stage);
}

void AATGameState::OnRep_Chapter2Stage()
{
	OnChapter2StageChanged.Broadcast(Chapter2Stage);
}

void AATGameState::OnRep_Chapter3Stage()
{
	OnChapter3StageChanged.Broadcast(Chapter3Stage);
}

void AATGameState::Multicast_BroadcastRadioSignal_Implementation(const FATWalkieSignal& Signal)
{
	OnRadioSignalBroadcast.Broadcast(Signal);
}

void AATGameState::Multicast_BroadcastDialogue_Implementation(const FText& SpeakerName, const FText& DialogueLine, float Duration)
{
	OnDialogueBroadcast.Broadcast(SpeakerName, DialogueLine, Duration);
}
