// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATRailCabin.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"

AATRailCabin::AATRailCabin()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicateMovement(false);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	FloorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FloorMesh"));
	FloorMesh->SetupAttachment(SceneRoot);
	FloorMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	FrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrameMesh"));
	FrameMesh->SetupAttachment(SceneRoot);
	FrameMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AATRailCabin::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		StartLocation = GetActorLocation();
	}
}

void AATRailCabin::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATRailCabin, bIsMoving);
	DOREPLIFETIME(AATRailCabin, MoveStartServerTime);
	DOREPLIFETIME(AATRailCabin, MoveDirection);
	DOREPLIFETIME(AATRailCabin, TravelDistance);
	DOREPLIFETIME(AATRailCabin, TravelDuration);
	DOREPLIFETIME(AATRailCabin, StartLocation);
}

void AATRailCabin::StartMovementAuthority(double AuthoritativeStartTime)
{
	if (!HasAuthority() || bIsMoving || bReachedDestination)
	{
		return;
	}

	StartLocation = GetActorLocation();
	MoveStartServerTime = AuthoritativeStartTime;
	bIsMoving = true;
	OnRep_MovementState();
}

void AATRailCabin::OnRep_MovementState()
{
	if (bIsMoving && CabinMoveSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CabinMoveSound, GetActorLocation());
	}
}

void AATRailCabin::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsMoving || MoveStartServerTime < 0.0)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : MoveStartServerTime);

	const float SafeDuration = FMath::Max(0.1f, TravelDuration);
	const double RawAlpha = FMath::Clamp((Now - MoveStartServerTime) / static_cast<double>(SafeDuration), 0.0, 1.0);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, static_cast<float>(RawAlpha), 2.0f);

	const FVector DesiredLocation = StartLocation + MoveDirection.GetSafeNormal() * TravelDistance * SmoothAlpha;
	SetActorLocation(DesiredLocation, false);

	if (RawAlpha >= 1.0 && !bReachedDestination)
	{
		bReachedDestination = true;
		bIsMoving = false;

		if (HasAuthority() && bTriggersChapter1Complete)
		{
			if (AATGameState* AuthGS = World ? World->GetGameState<AATGameState>() : nullptr)
			{
				AuthGS->SetChapter1Stage(EATChapter1Stage::Chapter1Complete);
				AuthGS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("B\u00D6L\u00DCM 1 TAMAMLANDI")),
					FText::FromString(TEXT("Ayr\u0131 katlara \u00E7ekildiniz. Ba\u011Flant\u0131n\u0131z yaln\u0131zca telsiz.")),
					6.0f);
			}
		}
	}
}
