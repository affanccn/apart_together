// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch04/ATPoweredBarrier.h"
#include "Characters/ATPlayerBase.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATPoweredBarrier::AATPoweredBarrier()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	BarrierMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BarrierMesh"));
	BarrierMesh->SetupAttachment(SceneRoot);
	BarrierMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	PoweredLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("PoweredLight"));
	PoweredLight->SetupAttachment(SceneRoot);
	PoweredLight->SetRelativeLocation(FVector(0.0f, 0.0f, 180.0f));
	PoweredLight->AttenuationRadius = 550.0f;
	PoweredLight->Intensity = 1200.0f;
}

void AATPoweredBarrier::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyPowerState(EATPowerAllocation::EirenFull, false);
}

void AATPoweredBarrier::BeginPlay()
{
	Super::BeginPlay();
	if (BarrierMesh)
	{
		BarrierRestRelLoc = BarrierMesh->GetRelativeLocation();
	}
	bBeginPlayInitialized = true;
	TryBindGameState();
}

void AATPoweredBarrier::TryBindGameState()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AATGameState* GS = World->GetGameState<AATGameState>())
	{
		if (!bBoundToGameState)
		{
			bBoundToGameState = true;
			GS->OnPowerAllocationChanged.AddDynamic(this, &AATPoweredBarrier::HandlePowerAllocationChanged);
		}
		ApplyPowerState(GS->GetPowerAllocation(), false);
	}
	else
	{
		ApplyPowerState(EATPowerAllocation::EirenFull, false);
		World->GetTimerManager().SetTimer(BindRetryTimerHandle, this, &AATPoweredBarrier::TryBindGameState, 0.2f, false);
	}
}

void AATPoweredBarrier::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BindRetryTimerHandle);
		if (bBoundToGameState)
		{
			if (AATGameState* GS = World->GetGameState<AATGameState>())
			{
				GS->OnPowerAllocationChanged.RemoveDynamic(this, &AATPoweredBarrier::HandlePowerAllocationChanged);
			}
			bBoundToGameState = false;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AATPoweredBarrier::HandlePowerAllocationChanged(EATPowerAllocation NewAllocation)
{
	ApplyPowerState(NewAllocation, true);
}

void AATPoweredBarrier::ApplyPowerState(EATPowerAllocation Allocation, bool bPlayAudio)
{
	const bool bIsPowered = (Allocation == ActiveAllocation);

	if (BarrierMesh)
	{
		const bool bBlocking = bSolidWhenPowered ? bIsPowered : !bIsPowered;
		if (!bWasBlocking && bBlocking && HasAuthority())
		{
			if (UWorld* World = GetWorld(); World && World->IsGameWorld())
			{
				BarrierMesh->UpdateComponentToWorld();
				const FBox BarrierBox = BarrierMesh->Bounds.GetBox();
				if (BarrierBox.IsValid)
				{
					const FBox ExpandedBox = BarrierBox.ExpandBy(FVector(45.0f, 45.0f, 40.0f));
					const FVector BoxCenter = BarrierBox.GetCenter();
					const FVector BoxExtent = BarrierBox.GetExtent();
					for (TActorIterator<AATPlayerBase> It(World); It; ++It)
					{
						AATPlayerBase* Player = *It;
						if (!Player)
						{
							continue;
						}
						const FVector PlayerLoc = Player->GetActorLocation();
						if (ExpandedBox.IsInsideOrOn(PlayerLoc))
						{
							FVector SafeLoc = PlayerLoc;
							if (BoxExtent.X <= BoxExtent.Y)
							{
								const float Sign = (PlayerLoc.X >= BoxCenter.X) ? 1.0f : -1.0f;
								SafeLoc.X = BoxCenter.X + Sign * (BoxExtent.X + 60.0f);
							}
							else
							{
								const float Sign = (PlayerLoc.Y >= BoxCenter.Y) ? 1.0f : -1.0f;
								SafeLoc.Y = BoxCenter.Y + Sign * (BoxExtent.Y + 60.0f);
							}
							Player->TeleportTo(SafeLoc, Player->GetActorRotation(), false, true);
						}
					}
				}
			}
		}
		bWasBlocking = bBlocking;
		TargetBarrierAlpha = bBlocking ? 1.0f : 0.0f;
		BarrierMesh->SetCollisionEnabled(bBlocking ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		if (!bBeginPlayInitialized || !bPlayAudio)
		{
			BarrierActiveAlpha = TargetBarrierAlpha;
			BarrierMesh->SetRelativeLocation(BarrierRestRelLoc + FVector(0.0f, 0.0f, (1.0f - BarrierActiveAlpha) * -220.0f));
			BarrierMesh->SetVisibility(bBlocking);
		}
		else
		{
			BarrierMesh->SetVisibility(true);
			SetActorTickEnabled(true);
		}
	}

	if (PoweredLight)
	{
		PoweredLight->SetIntensity(bIsPowered ? PoweredLightIntensity : UnpoweredLightIntensity);
	}

	if (bPlayAudio)
	{
		USoundBase* Sound = PowerStateSound
			? PowerStateSound.Get()
			: UATAudioSubsystem::GetOrLoadSoundCached(this, TEXT("/Game/Free_Sounds_Pack/cue/Door_Open_4-1_Cue.Door_Open_4-1_Cue"));
		if (Sound)
		{
			UATAudioSubsystem::PlayWorldSFX(
				this,
				Sound,
				GetActorLocation(),
				0.78f,
				bIsPowered ? 1.08f : 0.82f);
		}
	}
}

void AATPoweredBarrier::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!BarrierMesh || !bBeginPlayInitialized)
	{
		SetActorTickEnabled(false);
		return;
	}

	BarrierActiveAlpha = FMath::FInterpConstantTo(BarrierActiveAlpha, TargetBarrierAlpha, DeltaTime, 1.0f / 0.35f);
	BarrierMesh->SetRelativeLocation(BarrierRestRelLoc + FVector(0.0f, 0.0f, (1.0f - BarrierActiveAlpha) * -220.0f));
	BarrierMesh->SetVisibility(BarrierActiveAlpha > 0.02f);

	if (FMath::IsNearlyEqual(BarrierActiveAlpha, TargetBarrierAlpha, KINDA_SMALL_NUMBER))
	{
		BarrierActiveAlpha = TargetBarrierAlpha;
		BarrierMesh->SetRelativeLocation(BarrierRestRelLoc + FVector(0.0f, 0.0f, (1.0f - BarrierActiveAlpha) * -220.0f));
		BarrierMesh->SetVisibility(bWasBlocking);
		SetActorTickEnabled(false);
	}
}
