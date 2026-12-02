// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch04/ATPoweredBarrier.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

AATPoweredBarrier::AATPoweredBarrier()
{
	PrimaryActorTick.bCanEverTick = false;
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
		BarrierMesh->SetCollisionEnabled(bBlocking ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		BarrierMesh->SetVisibility(bBlocking);
	}

	if (PoweredLight)
	{
		PoweredLight->SetIntensity(bIsPowered ? PoweredLightIntensity : UnpoweredLightIntensity);
	}

	if (bPlayAudio)
	{
		USoundBase* Sound = PowerStateSound
			? PowerStateSound.Get()
			: LoadObject<USoundBase>(nullptr, TEXT("/Game/Free_Sounds_Pack/cue/Door_Open_4-1_Cue.Door_Open_4-1_Cue"));
		if (Sound)
		{
			UGameplayStatics::PlaySound2D(
				this,
				Sound,
				0.78f * AATPlayerController::GetGlobalMasterVolume(),
				bIsPowered ? 1.08f : 0.82f);
		}
	}
}
