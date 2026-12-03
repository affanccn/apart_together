// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch02/ATCheckpointVolume.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"

AATCheckpointVolume::AATCheckpointVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(140.f, 140.f, 140.f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	RespawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("RespawnPoint"));
	RespawnPoint->SetupAttachment(SceneRoot);
}

void AATCheckpointVolume::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AATCheckpointVolume::OnTriggerBeginOverlap);
	}
}

void AATCheckpointVolume::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (!PlayerCharacter || (TriggerRole != EATPlayerRole::None && PlayerCharacter->GetPlayerRole() != TriggerRole))
	{
		return;
	}

	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		const FTransform RespawnXform = RespawnPoint ? RespawnPoint->GetComponentTransform() : GetActorTransform();
		const EATPlayerRole ResolvedRole = (TriggerRole != EATPlayerRole::None) ? TriggerRole : PlayerCharacter->GetPlayerRole();
		GS->SetCheckpointForRoleAuthority(ResolvedRole, CheckpointTag, RespawnXform.GetLocation(), RespawnXform.Rotator());
	}
}
