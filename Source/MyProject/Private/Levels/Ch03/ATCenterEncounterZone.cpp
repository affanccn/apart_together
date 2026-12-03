// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch03/ATCenterEncounterZone.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

AATCenterEncounterZone::AATCenterEncounterZone()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(220.0f, 220.0f, 140.0f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void AATCenterEncounterZone::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AATCenterEncounterZone::OnTriggerBeginOverlap);
	}
}

void AATCenterEncounterZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReplyTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void AATCenterEncounterZone::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || bTriggered)
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (!PlayerCharacter || PlayerCharacter->GetPlayerRole() != EATPlayerRole::Eiren)
	{
		return;
	}

	UWorld* World = GetWorld();
	AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	// Verify in 2-player co-op that Kael has actually reached the upper observation gallery above the glass floor.
	if (GS->PlayerArray.Num() > 1)
	{
		bool bKaelAtUpperGallery = false;
		const FVector ZoneLoc = GetActorLocation();
		for (TActorIterator<AATPlayerBase> It(World); It; ++It)
		{
			const AATPlayerBase* OtherPlayer = *It;
			if (OtherPlayer && OtherPlayer->GetPlayerRole() == EATPlayerRole::Kael)
			{
				const FVector KaelLoc = OtherPlayer->GetActorLocation();
				if (KaelLoc.Z >= (ZoneLoc.Z + 200.0f) && FVector::Dist2D(KaelLoc, ZoneLoc) <= 1600.0f)
				{
					bKaelAtUpperGallery = true;
					break;
				}
			}
		}

		if (!bKaelAtUpperGallery)
		{
			return;
		}
	}

	bTriggered = true;

	{
		GS->SetChapter3Stage(EATChapter3Stage::CenterEncounter);
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("EIREN")),
			FText::FromString(TEXT("Sanki kale bizimle dalga ge\u00E7iyor gibi\u2026")),
			3.8f);
	}

	if (World)
	{
		World->GetTimerManager().SetTimer(ReplyTimerHandle, this, &AATCenterEncounterZone::PlayKaelReply, 4.0f, false);
	}
}

void AATCenterEncounterZone::PlayKaelReply()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("Hay\u0131r. Bence bir \u015Fey \u00F6\u011Fretiyor. Birbirimizi g\u00F6rsek bile, her seferinde araya bir \u015Fey koyuyor. Bizi pes ettirmeye \u00E7al\u0131\u015F\u0131yor olabilir.")),
			6.0f);
	}
}
