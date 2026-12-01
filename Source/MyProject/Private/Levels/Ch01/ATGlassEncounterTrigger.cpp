// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATGlassEncounterTrigger.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "TimerManager.h"

AATGlassEncounterTrigger::AATGlassEncounterTrigger()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	EirenZone = CreateDefaultSubobject<UBoxComponent>(TEXT("EirenZone"));
	EirenZone->SetupAttachment(SceneRoot);
	EirenZone->SetBoxExtent(FVector(140.f, 180.f, 140.f));
	EirenZone->SetRelativeLocation(FVector(0.f, 170.f, 100.f));
	EirenZone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	KaelZone = CreateDefaultSubobject<UBoxComponent>(TEXT("KaelZone"));
	KaelZone->SetupAttachment(SceneRoot);
	KaelZone->SetBoxExtent(FVector(140.f, 180.f, 140.f));
	KaelZone->SetRelativeLocation(FVector(0.f, -170.f, 100.f));
	KaelZone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void AATGlassEncounterTrigger::BeginPlay()
{
	Super::BeginPlay();

	if (EirenZone)
	{
		EirenZone->OnComponentBeginOverlap.AddDynamic(this, &AATGlassEncounterTrigger::OnEirenZoneBeginOverlap);
	}
	if (KaelZone)
	{
		KaelZone->OnComponentBeginOverlap.AddDynamic(this, &AATGlassEncounterTrigger::OnKaelZoneBeginOverlap);
	}
}

void AATGlassEncounterTrigger::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(Line2TimerHandle);
		World->GetTimerManager().ClearTimer(Line3TimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void AATGlassEncounterTrigger::OnEirenZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || bEncounterTriggered)
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (PlayerCharacter && PlayerCharacter->GetPlayerRole() == EATPlayerRole::Eiren)
	{
		bEirenArrived = true;
		TryTriggerEncounterAuthority();
	}
}

void AATGlassEncounterTrigger::OnKaelZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || bEncounterTriggered)
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (PlayerCharacter && PlayerCharacter->GetPlayerRole() == EATPlayerRole::Kael)
	{
		bKaelArrived = true;
		TryTriggerEncounterAuthority();
	}
}

void AATGlassEncounterTrigger::TryTriggerEncounterAuthority()
{
	if (!HasAuthority() || bEncounterTriggered || !bEirenArrived || !bKaelArrived)
	{
		return;
	}

	bEncounterTriggered = true;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AATGameState* GS = World->GetGameState<AATGameState>())
	{
		if (GS->GetChapter1Stage() == EATChapter1Stage::Awakening ||
			GS->GetChapter1Stage() == EATChapter1Stage::CellsUnlocked)
		{
			GS->SetChapter1Stage(EATChapter1Stage::GlassEncounter);
		}
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("EIREN")),
			FText::FromString(TEXT("Kael... buradas\u0131n. Cam kal\u0131n ama seni g\u00F6rebiliyorum.")),
			4.0f);
	}

	World->GetTimerManager().SetTimer(Line2TimerHandle, this, &AATGlassEncounterTrigger::PlayLine2, 4.2f, false);
	World->GetTimerManager().SetTimer(Line3TimerHandle, this, &AATGlassEncounterTrigger::PlayLine3, 8.9f, false);
}

void AATGlassEncounterTrigger::PlayLine2()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("\u0130ki tarafta da ayn\u0131 pirin\u00E7 kol var. Ayn\u0131 anda \u00E7ekersek bu cam kap\u0131y\u0131 a\u00E7ar\u0131z san\u0131r\u0131m.")),
			4.5f);
	}
}

void AATGlassEncounterTrigger::PlayLine3()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("EIREN")),
			FText::FromString(TEXT("Haz\u0131r oldu\u011Funda s\u00F6yle. Ayn\u0131 anda \u00E7ekelim.")),
			3.5f);
	}
}
