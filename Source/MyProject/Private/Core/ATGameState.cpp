// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

AATGameState::AATGameState()
{
	bReplicates = true;
}

void AATGameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Ch04PactTimer1);
		World->GetTimerManager().ClearTimer(Ch04PactTimer2);
	}
	Super::EndPlay(EndPlayReason);
}

void AATGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATGameState, Chapter1Stage);
	DOREPLIFETIME(AATGameState, Chapter2Stage);
	DOREPLIFETIME(AATGameState, Chapter3Stage);
	DOREPLIFETIME(AATGameState, Chapter4Stage);
	DOREPLIFETIME(AATGameState, CurrentPowerAllocation);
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

void AATGameState::SetChapter4Stage(EATChapter4Stage NewStage)
{
	if (!HasAuthority() || Chapter4Stage == NewStage)
	{
		return;
	}

	Chapter4Stage = NewStage;
	OnRep_Chapter4Stage();
}

void AATGameState::SetPowerAllocationAuthority(EATPowerAllocation NewAllocation)
{
	if (!HasAuthority() || CurrentPowerAllocation == NewAllocation)
	{
		return;
	}

	CurrentPowerAllocation = NewAllocation;
	OnRep_PowerAllocation();
}

void AATGameState::MarkCh04TapeHeardAuthority(EATPlayerRole ListenerRole)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ListenerRole == EATPlayerRole::Kael)
	{
		bCh04KaelTapeHeard = true;
	}
	else if (ListenerRole == EATPlayerRole::Eiren)
	{
		bCh04EirenTapeHeard = true;
	}

	if (!bCh04PactPlayed && bCh04KaelTapeHeard && bCh04EirenTapeHeard)
	{
		bCh04PactPlayed = true;
		SetChapter4Stage(EATChapter4Stage::TapesDiscovered);

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(Ch04PactTimer1, this, &AATGameState::PlayCh04PactLine1, 5.5f, false);
			World->GetTimerManager().SetTimer(Ch04PactTimer2, this, &AATGameState::PlayCh04PactLine2, 11.2f, false);
		}
	}
}

void AATGameState::PlayCh04PactLine1()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("KAEL")),
		FText::FromString(TEXT("Eiren. Ben\u2026 hi\u00e7bir yere tek ba\u015f\u0131ma gitmeyece\u011fim. \u00c7\u0131k\u0131\u015f varsa, ikimiz i\u00e7in var. Yoksa, ikimize de yok.")),
		5.5f);
}

void AATGameState::PlayCh04PactLine2()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("EIREN")),
		FText::FromString(TEXT("\u2026O zaman bu kale yanl\u0131\u015f ki\u015fileri se\u00e7ti. \u00c7\u00fcnk\u00fc biz birbirimizi satmay\u0131z.")),
		5.0f);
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

void AATGameState::OnRep_Chapter4Stage()
{
	OnChapter4StageChanged.Broadcast(Chapter4Stage);
}

void AATGameState::OnRep_PowerAllocation()
{
	OnPowerAllocationChanged.Broadcast(CurrentPowerAllocation);
}

void AATGameState::Multicast_BroadcastRadioSignal_Implementation(const FATWalkieSignal& Signal)
{
	OnRadioSignalBroadcast.Broadcast(Signal);
}

void AATGameState::Multicast_BroadcastDialogue_Implementation(const FText& SpeakerName, const FText& DialogueLine, float Duration)
{
	OnDialogueBroadcast.Broadcast(SpeakerName, DialogueLine, Duration);
}
