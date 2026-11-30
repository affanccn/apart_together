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

void AATGameState::OnRep_Chapter1Stage()
{
	OnChapter1StageChanged.Broadcast(Chapter1Stage);
}

void AATGameState::Multicast_BroadcastRadioSignal_Implementation(const FATWalkieSignal& Signal)
{
	OnRadioSignalBroadcast.Broadcast(Signal);
}

void AATGameState::Multicast_BroadcastDialogue_Implementation(const FText& SpeakerName, const FText& DialogueLine, float Duration)
{
	OnDialogueBroadcast.Broadcast(SpeakerName, DialogueLine, Duration);
}
