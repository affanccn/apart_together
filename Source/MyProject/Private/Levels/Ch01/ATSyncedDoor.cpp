// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATSyncedDoor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

AATSyncedDoor::AATSyncedDoor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
	DoorMesh->SetupAttachment(SceneRoot);
	DoorMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AATSyncedDoor::BeginPlay()
{
	Super::BeginPlay();

	if (DoorMesh)
	{
		ClosedRelativeLocation = DoorMesh->GetRelativeLocation();
		if (bIsOpen)
		{
			DoorMesh->SetRelativeLocation(ClosedRelativeLocation + OpenRelativeOffset);
		}
	}
}

void AATSyncedDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATSyncedDoor, bIsOpen);
}

void AATSyncedDoor::SetDoorOpenAuthority(bool bNewOpen)
{
	if (!HasAuthority() || bIsOpen == bNewOpen)
	{
		return;
	}

	bIsOpen = bNewOpen;
	OnRep_IsOpen();
}

void AATSyncedDoor::OnRep_IsOpen()
{
	SetActorTickEnabled(true);

	USoundBase* Sound = DoorMoveSound
		? DoorMoveSound.Get()
		: UATAudioSubsystem::GetOrLoadSoundCached(this, TEXT("/Game/Free_Sounds_Pack/cue/Door_Open_4-1_Cue.Door_Open_4-1_Cue"));
	if (Sound)
	{
		UATAudioSubsystem::PlayWorldSFX(
			this,
			Sound,
			GetActorLocation(),
			0.85f,
			bIsOpen ? 1.0f : 0.85f);
	}
}

void AATSyncedDoor::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!DoorMesh)
	{
		return;
	}

	const FVector TargetRelativeLocation = bIsOpen
		? (ClosedRelativeLocation + OpenRelativeOffset)
		: ClosedRelativeLocation;

	const FVector CurrentRelativeLocation = DoorMesh->GetRelativeLocation();
	if (!CurrentRelativeLocation.Equals(TargetRelativeLocation, 0.25f))
	{
		const FVector NextLocation = FMath::VInterpConstantTo(
			CurrentRelativeLocation,
			TargetRelativeLocation,
			DeltaTime,
			SlideSpeed);
		DoorMesh->SetRelativeLocation(NextLocation);
	}
	else
	{
		DoorMesh->SetRelativeLocation(TargetRelativeLocation);
		SetActorTickEnabled(false);
	}
}
