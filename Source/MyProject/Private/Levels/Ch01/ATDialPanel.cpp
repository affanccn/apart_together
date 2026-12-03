// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATDialPanel.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch01/ATDialWheel.h"
#include "Levels/Ch01/ATSyncedDoor.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

AATDialPanel::AATDialPanel()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	TargetSequence = {
		EATSymbolId::Gear,
		EATSymbolId::Steam,
		EATSymbolId::Scale,
		EATSymbolId::Key
	};
}

void AATDialPanel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATDialPanel, bSolved);
}

void AATDialPanel::EvaluateCombinationAuthority()
{
	if (!HasAuthority() || bSolved || Wheels.Num() != TargetSequence.Num() || Wheels.IsEmpty())
	{
		return;
	}

	for (int32 Index = 0; Index < TargetSequence.Num(); ++Index)
	{
		const AATDialWheel* Wheel = Wheels[Index];
		if (!Wheel || Wheel->GetCurrentSymbol() != TargetSequence[Index])
		{
			return;
		}
	}

	bSolved = true;
	OnRep_Solved();

	for (AATDialWheel* Wheel : Wheels)
	{
		if (Wheel)
		{
			Wheel->SetLockedAuthority(true);
		}
	}

	for (AATSyncedDoor* Door : LinkedDoors)
	{
		if (Door)
		{
			Door->SetDoorOpenAuthority(true);
		}
	}

	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->SetChapter1Stage(EATChapter1Stage::CellsUnlocked);
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("Mekanizma a\u00E7\u0131ld\u0131! \u0130ki h\u00FCcre kap\u0131s\u0131 birden kalk\u0131yor \u2014 koridordan ilerleyelim.")),
			4.5f);
	}
}

void AATDialPanel::OnRep_Solved()
{
	if (bSolved)
	{
		USoundBase* Sound = SolvedSound
			? SolvedSound.Get()
			: UATAudioSubsystem::GetOrLoadSoundCached(this, TEXT("/Game/Free_Sounds_Pack/cue/Magical_Interface_8-1_Cue.Magical_Interface_8-1_Cue"));
		if (Sound)
		{
			UATAudioSubsystem::PlayWorldSFX(
				this,
				Sound,
				GetActorLocation(),
				0.85f,
				1.0f);
		}
	}
}
