// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch02/ATPressureGauge.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Net/UnrealNetwork.h"

AATPressureGauge::AATPressureGauge()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	FaceMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FaceMesh"));
	FaceMesh->SetupAttachment(SceneRoot);
	FaceMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	NeedleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NeedleMesh"));
	NeedleMesh->SetupAttachment(SceneRoot);
	NeedleMesh->SetRelativeLocation(FVector(-8.f, 0.f, 0.f));
	NeedleMesh->SetCollisionProfileName(TEXT("NoCollision"));

	ReadoutText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ReadoutText"));
	ReadoutText->SetupAttachment(SceneRoot);
	ReadoutText->SetRelativeLocation(FVector(-12.f, 0.f, -55.f));
	ReadoutText->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	ReadoutText->SetHorizontalAlignment(EHTA_Center);
	ReadoutText->SetVerticalAlignment(EVRTA_TextCenter);
	ReadoutText->SetWorldSize(18.0f);
	ReadoutText->SetTextRenderColor(FColor(240, 185, 70, 255));

	CurrentLockDirections = { EATLockDirection::Center, EATLockDirection::Center, EATLockDirection::Center };
	RequiredLockDirections = { EATLockDirection::Left, EATLockDirection::Right, EATLockDirection::Center };
}

void AATPressureGauge::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshGaugeDisplay();
}

void AATPressureGauge::BeginPlay()
{
	Super::BeginPlay();
	bBeginPlayInitialized = true;
	CurrentNeedleRoll = -60.0f + FMath::Clamp(CurrentPressureLevel, 0, 3) * 40.0f;
	TargetNeedleRoll = CurrentNeedleRoll;
	RefreshGaugeDisplay();
}

void AATPressureGauge::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATPressureGauge, CurrentPressureLevel);
	DOREPLIFETIME(AATPressureGauge, CurrentLockDirections);
}

void AATPressureGauge::UpdatePressureAuthority(int32 NewPressure)
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentPressureLevel = NewPressure;
	OnRep_GaugeState();
}

void AATPressureGauge::UpdateLockDirectionAuthority(int32 SlotIndex, EATLockDirection NewDirection)
{
	if (!HasAuthority() || SlotIndex < 0)
	{
		return;
	}

	if (CurrentLockDirections.Num() <= SlotIndex)
	{
		CurrentLockDirections.SetNum(SlotIndex + 1);
	}

	CurrentLockDirections[SlotIndex] = NewDirection;
	OnRep_GaugeState();
}

void AATPressureGauge::OnRep_GaugeState()
{
	RefreshGaugeDisplay();
}

FString AATPressureGauge::LockDirToAscii(EATLockDirection Dir)
{
	switch (Dir)
	{
	case EATLockDirection::Left:
		return TEXT("SOL");
	case EATLockDirection::Center:
		return TEXT("ORTA");
	default:
		return TEXT("SAG");
	}
}

void AATPressureGauge::RefreshGaugeDisplay()
{
	TargetNeedleRoll = -60.0f + FMath::Clamp(CurrentPressureLevel, 0, 3) * 40.0f;
	if (NeedleMesh)
	{
		if (!bBeginPlayInitialized)
		{
			CurrentNeedleRoll = TargetNeedleRoll;
			NeedleMesh->SetRelativeRotation(FRotator(0.f, 0.f, CurrentNeedleRoll));
		}
		else
		{
			SetActorTickEnabled(true);
		}
	}

	if (ReadoutText)
	{
		FString RequiredLocksStr;
		for (int32 i = 0; i < RequiredLockDirections.Num(); ++i)
		{
			if (i > 0) RequiredLocksStr += TEXT(" | ");
			RequiredLocksStr += LockDirToAscii(RequiredLockDirections[i]);
		}

		FString CurrentLocksStr;
		for (int32 i = 0; i < CurrentLockDirections.Num(); ++i)
		{
			if (i > 0) CurrentLocksStr += TEXT(" | ");
			CurrentLocksStr += LockDirToAscii(CurrentLockDirections[i]);
		}

		const FString Display = FString::Printf(
			TEXT("BASINC: %d / HEDEF: %d\nHEDEF KILIT: %s\nSU AN: %s"),
			CurrentPressureLevel,
			TargetPressureLevel,
			*RequiredLocksStr,
			*CurrentLocksStr);

		ReadoutText->SetText(FText::FromString(Display));
	}
}

void AATPressureGauge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!NeedleMesh)
	{
		SetActorTickEnabled(false);
		return;
	}

	CurrentNeedleRoll = FMath::FInterpTo(CurrentNeedleRoll, TargetNeedleRoll, DeltaTime, 8.0f);
	NeedleMesh->SetRelativeRotation(FRotator(0.f, 0.f, CurrentNeedleRoll));
	if (FMath::IsNearlyEqual(CurrentNeedleRoll, TargetNeedleRoll, 0.1f))
	{
		CurrentNeedleRoll = TargetNeedleRoll;
		NeedleMesh->SetRelativeRotation(FRotator(0.f, 0.f, CurrentNeedleRoll));
		SetActorTickEnabled(false);
	}
}
