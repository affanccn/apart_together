// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch02/ATSteamValve.h"
#include "Characters/ATPlayerBase.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch02/ATPressureGauge.h"
#include "Levels/Ch02/ATRescuePlatform.h"
#include "Levels/Ch02/ATRotatingGear.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

AATSteamValve::AATSteamValve()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RequiredRole = EATPlayerRole::Kael;
	SpeedStepsDegPerSec = { 90.0f, 55.0f, 22.0f, 0.0f };

	WheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelMesh"));
	WheelMesh->SetupAttachment(MeshComponent);
	WheelMesh->SetRelativeLocation(FVector(0.f, 0.f, 45.f));
	WheelMesh->SetCollisionProfileName(TEXT("NoCollision"));
}

void AATSteamValve::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshValveVisual(false);
}

void AATSteamValve::BeginPlay()
{
	Super::BeginPlay();
	bBeginPlayInitialized = true;
	InitialStepIndex = CurrentStepIndex;
	CurrentWheelYaw = CurrentStepIndex * 75.0f;
	TargetWheelYaw = CurrentWheelYaw;
	RefreshValveVisual(false);

	if (HasAuthority())
	{
		ApplyEffectAuthority();
	}
}

void AATSteamValve::ResetValveAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentStepIndex = InitialStepIndex;
	RefreshValveVisual(false);
	ApplyEffectAuthority();
}

void AATSteamValve::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATSteamValve, CurrentStepIndex);
}

EATLockDirection AATSteamValve::GetCurrentLockDirection() const
{
	switch (CurrentStepIndex % 3)
	{
	case 0:
		return EATLockDirection::Left;
	case 1:
		return EATLockDirection::Center;
	default:
		return EATLockDirection::Right;
	}
}

FText AATSteamValve::GetLockDirectionLabel(EATLockDirection Direction)
{
	switch (Direction)
	{
	case EATLockDirection::Left:
		return FText::FromString(TEXT("SOL"));
	case EATLockDirection::Center:
		return FText::FromString(TEXT("ORTA"));
	default:
		return FText::FromString(TEXT("SA\u011E"));
	}
}

bool AATSteamValve::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (!Super::CanInteract_Implementation(InstigatorPawn))
	{
		return false;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	return PlayerCharacter && PlayerCharacter->CanOperateMechanicalPanels();
}

FText AATSteamValve::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	if (ValveMode == EATValveMode::GearSpeedControl)
	{
		const int32 MaxStep = FMath::Max(1, SpeedStepsDegPerSec.Num() - 1);
		return FText::Format(
			FText::FromString(TEXT("Buhar Vanas\u0131 #{0}: Bas\u0131n\u00E7 Kademe {1}/{2} [E: Ayarla]")),
			FText::AsNumber(ValveIndex + 1),
			FText::AsNumber(CurrentStepIndex),
			FText::AsNumber(MaxStep));
	}

	return FText::Format(
		FText::FromString(TEXT("Ray Kilidi #{0}: {1} [E: \u00C7evir]")),
		FText::AsNumber(ValveIndex + 1),
		GetLockDirectionLabel(GetCurrentLockDirection()));
}

void AATSteamValve::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	const int32 StepCount = (ValveMode == EATValveMode::GearSpeedControl)
		? FMath::Max(1, SpeedStepsDegPerSec.Num())
		: 3;

	CurrentStepIndex = (CurrentStepIndex + 1) % StepCount;
	OnRep_CurrentStepIndex();
	ApplyEffectAuthority();
}

void AATSteamValve::ApplyEffectAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	if (ValveMode == EATValveMode::GearSpeedControl)
	{
		const float NewSpeed = SpeedStepsDegPerSec.IsValidIndex(CurrentStepIndex) ? SpeedStepsDegPerSec[CurrentStepIndex] : 30.0f;
		for (AATRotatingGear* Gear : ControlledGears)
		{
			if (Gear)
			{
				Gear->SetAngularSpeedAuthority(NewSpeed);
			}
		}

		if (LinkedGauge)
		{
			LinkedGauge->UpdatePressureAuthority(CurrentStepIndex);
		}
	}
	else if (LinkedGauge)
	{
		LinkedGauge->UpdateLockDirectionAuthority(ValveIndex, GetCurrentLockDirection());
	}

	if (LinkedRescuePlatform)
	{
		LinkedRescuePlatform->EvaluateRescueConditionsAuthority();
	}
}

void AATSteamValve::OnRep_CurrentStepIndex()
{
	RefreshValveVisual(true);
}

void AATSteamValve::RefreshValveVisual(bool bPlaySound)
{
	TargetWheelYaw = CurrentStepIndex * 75.0f;
	if (WheelMesh)
	{
		if (!bBeginPlayInitialized || !bPlaySound)
		{
			CurrentWheelYaw = TargetWheelYaw;
			WheelMesh->SetRelativeRotation(FRotator(0.f, CurrentWheelYaw, 0.f));
		}
		else
		{
			SetActorTickEnabled(true);
		}
	}

	if (bPlaySound && ValveTurnSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, ValveTurnSound, GetActorLocation());
	}
}

void AATSteamValve::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!WheelMesh)
	{
		SetActorTickEnabled(false);
		return;
	}

	CurrentWheelYaw = FMath::FInterpTo(CurrentWheelYaw, TargetWheelYaw, DeltaTime, 10.0f);
	WheelMesh->SetRelativeRotation(FRotator(0.f, CurrentWheelYaw, 0.f));
	if (FMath::IsNearlyEqual(CurrentWheelYaw, TargetWheelYaw, 0.1f))
	{
		CurrentWheelYaw = TargetWheelYaw;
		WheelMesh->SetRelativeRotation(FRotator(0.f, CurrentWheelYaw, 0.f));
		SetActorTickEnabled(false);
	}
}
