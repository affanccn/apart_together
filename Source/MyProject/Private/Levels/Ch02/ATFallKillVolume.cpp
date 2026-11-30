// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch02/ATFallKillVolume.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"

AATFallKillVolume::AATFallKillVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	KillBox = CreateDefaultSubobject<UBoxComponent>(TEXT("KillBox"));
	KillBox->SetupAttachment(SceneRoot);
	KillBox->SetBoxExtent(FVector(2500.f, 2500.f, 100.f));
	KillBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
}

void AATFallKillVolume::BeginPlay()
{
	Super::BeginPlay();

	if (KillBox)
	{
		KillBox->OnComponentBeginOverlap.AddDynamic(this, &AATFallKillVolume::OnKillBoxBeginOverlap);
	}
}

void AATFallKillVolume::OnKillBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (!PlayerCharacter)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->HandlePlayerFallRespawn(PlayerCharacter);
		}
		if (AATGameState* GS = World->GetGameState<AATGameState>())
		{
			GS->Multicast_BroadcastDialogue(
				FText::FromString(TEXT("D\u00DC\u015E\u00DC\u015E")),
				FText::FromString(TEXT("Son kontrol noktas\u0131ndan devam ediliyor\u2026")),
				2.5f);
		}
	}
}
