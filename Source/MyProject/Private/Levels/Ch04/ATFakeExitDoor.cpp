// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch04/ATFakeExitDoor.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATFakeExitDoor::AATFakeExitDoor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	DoorFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorFrameMesh"));
	DoorFrameMesh->SetupAttachment(SceneRoot);
	DoorFrameMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	TrapTriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TrapTriggerBox"));
	TrapTriggerBox->SetupAttachment(SceneRoot);
	TrapTriggerBox->SetBoxExtent(FVector(110.0f, 140.0f, 140.0f));
	TrapTriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	SignText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SignText"));
	SignText->SetupAttachment(SceneRoot);
	SignText->SetRelativeLocation(FVector(0.0f, 0.0f, 175.0f));
	SignText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	SignText->SetHorizontalAlignment(EHTA_Center);
	SignText->SetVerticalAlignment(EVRTA_TextCenter);
	SignText->SetWorldSize(28.0f);
	SignText->SetTextRenderColor(FColor(120, 240, 140, 255));
	SignText->SetText(FText::FromString(TEXT("CIKIS")));
}

void AATFakeExitDoor::BeginPlay()
{
	Super::BeginPlay();

	if (TrapTriggerBox)
	{
		TrapTriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AATFakeExitDoor::OnTrapBeginOverlap);
	}
}

void AATFakeExitDoor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		for (TPair<TWeakObjectPtr<AATPlayerBase>, FTimerHandle>& Pair : PendingRespawns)
		{
			World->GetTimerManager().ClearTimer(Pair.Value);
		}
	}
	PendingRespawns.Empty();
	Super::EndPlay(EndPlayReason);
}

void AATFakeExitDoor::OnTrapBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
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

	const TWeakObjectPtr<AATPlayerBase> WeakPlayer(PlayerCharacter);
	if (PendingRespawns.Contains(WeakPlayer))
	{
		return;
	}

	if (RejectSound)
	{
		Multicast_PlayRejectSound();
	}

	UWorld* World = GetWorld();
	if (AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("\u00c7EK\u0130RDEK")),
			FText::FromString(TEXT("Kale, tek ki\u015fiyi reddeder. Tek ba\u015f\u0131na \u00e7\u0131k\u0131\u015f yoktur.")),
			4.5f);
	}

	if (World)
	{
		FTimerHandle& PlayerTimer = PendingRespawns.FindOrAdd(WeakPlayer);
		World->GetTimerManager().SetTimer(
			PlayerTimer,
			FTimerDelegate::CreateUObject(this, &AATFakeExitDoor::ExecuteRejectionRespawnForPlayer, WeakPlayer),
			0.45f,
			false);
	}
}

void AATFakeExitDoor::ExecuteRejectionRespawnForPlayer(TWeakObjectPtr<AATPlayerBase> WeakPlayer)
{
	PendingRespawns.Remove(WeakPlayer);

	if (!HasAuthority())
	{
		return;
	}

	if (AATPlayerBase* PlayerCharacter = WeakPlayer.Get())
	{
		if (AATGameMode* ATGM = GetWorld() ? GetWorld()->GetAuthGameMode<AATGameMode>() : nullptr)
		{
			ATGM->HandlePlayerFallRespawn(PlayerCharacter);
		}
	}
}

void AATFakeExitDoor::Multicast_PlayRejectSound_Implementation()
{
	if (RejectSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, RejectSound, GetActorLocation());
	}
}
