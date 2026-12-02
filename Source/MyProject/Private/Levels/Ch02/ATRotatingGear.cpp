// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch02/ATRotatingGear.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AATRotatingGear::AATRotatingGear()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(false);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	RotatingPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RotatingPivot"));
	RotatingPivot->SetupAttachment(SceneRoot);

	GearMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GearMesh"));
	GearMesh->SetupAttachment(RotatingPivot);
	GearMesh->SetCollisionProfileName(TEXT("NoCollision"));

	BridgeDeckMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BridgeDeckMesh"));
	BridgeDeckMesh->SetupAttachment(RotatingPivot);
	BridgeDeckMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AATRotatingGear::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && RotationStartServerTime <= 0.0)
	{
		const UWorld* World = GetWorld();
		const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
		RotationStartServerTime = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
	}

	OnRep_RotationState();
}

void AATRotatingGear::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATRotatingGear, RotationStartServerTime);
	DOREPLIFETIME(AATRotatingGear, BaseAngleDeg);
	DOREPLIFETIME(AATRotatingGear, AngularSpeedDegPerSec);
}

float AATRotatingGear::ComputeDeterministicAngleAtTime(double ServerTime) const
{
	const double Elapsed = FMath::Max(0.0, ServerTime - RotationStartServerTime);
	const double RawAngle = static_cast<double>(BaseAngleDeg) + Elapsed * static_cast<double>(AngularSpeedDegPerSec);
	float Wrapped = static_cast<float>(FMath::Fmod(RawAngle, 360.0));
	if (Wrapped < 0.0f)
	{
		Wrapped += 360.0f;
	}
	return Wrapped;
}

float AATRotatingGear::GetCurrentAngleDeg() const
{
	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : RotationStartServerTime);
	return ComputeDeterministicAngleAtTime(Now);
}

bool AATRotatingGear::IsWithinSafeWindow() const
{
	const float Current = GetCurrentAngleDeg();
	const float Delta = FMath::Abs(FMath::FindDeltaAngleDegrees(Current, SafeWindowCenterDeg));
	return Delta <= TimingToleranceDeg;
}

void AATRotatingGear::SetAngularSpeedAuthority(float NewSpeedDegPerSec)
{
	if (!HasAuthority())
	{
		return;
	}

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);

	BaseAngleDeg = ComputeDeterministicAngleAtTime(Now);
	RotationStartServerTime = Now;
	AngularSpeedDegPerSec = NewSpeedDegPerSec;
	OnRep_RotationState();
}

void AATRotatingGear::OnRep_RotationState()
{
	SetActorTickEnabled(!FMath::IsNearlyZero(AngularSpeedDegPerSec));

	if (RotatingPivot)
	{
		const float Angle = GetCurrentAngleDeg();
		const FQuat RotQuat(RotationAxis.GetSafeNormal(), FMath::DegreesToRadians(Angle));
		RotatingPivot->SetRelativeRotation(RotQuat);
	}
}

void AATRotatingGear::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (RotatingPivot)
	{
		const float Angle = GetCurrentAngleDeg();
		const FQuat RotQuat(RotationAxis.GetSafeNormal(), FMath::DegreesToRadians(Angle));
		RotatingPivot->SetRelativeRotation(RotQuat);
	}
}
