// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch05/ATCoreMechanismRing.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch05/ATCoreController.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

AATCoreMechanismRing::AATCoreMechanismRing()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RequiredRole = EATPlayerRole::None;
	DefaultPromptText = FText::FromString(TEXT("\u00c7ekirdek Mekanizmas\u0131n\u0131 Hizala [E]"));

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
	StatusText->SetupAttachment(SceneRoot);
	StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 88.0f));
	StatusText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetVerticalAlignment(EVRTA_TextCenter);
	StatusText->SetWorldSize(18.0f);
	StatusText->SetTextRenderColor(FColor(140, 210, 255, 255));
}

void AATCoreMechanismRing::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshDisplay();
}

void AATCoreMechanismRing::BeginPlay()
{
	Super::BeginPlay();
	if (MeshComponent)
	{
		BaseMeshZ = MeshComponent->GetRelativeLocation().Z;
	}
	RefreshDisplay();
	if (CurrentStepIndex != 0)
	{
		SetActorTickEnabled(true);
	}
}

void AATCoreMechanismRing::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATCoreMechanismRing, CurrentStepIndex);
	DOREPLIFETIME(AATCoreMechanismRing, bIsLocked);
}

bool AATCoreMechanismRing::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return !bIsLocked && Super::CanInteract_Implementation(InstigatorPawn);
}

FText AATCoreMechanismRing::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	return FText::Format(
		FText::FromString(TEXT("{0} ({1}/{2}) [E]")),
		FText::FromString(MechanismLabelASCII),
		FText::AsNumber(CurrentStepIndex),
		FText::AsNumber(TargetStepIndex));
}

void AATCoreMechanismRing::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	const int32 SafeSteps = FMath::Max(2, StepCount);
	CurrentStepIndex = (CurrentStepIndex + 1) % SafeSteps;
	OnRep_StepIndex();

	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		if (GS->GetChapter5Stage() == EATChapter5Stage::Intro)
		{
			GS->SetChapter5Stage(EATChapter5Stage::CoreAlignment);
		}
	}

	if (CoreController)
	{
		CoreController->NotifyMechanismUpdatedAuthority();
	}
}

void AATCoreMechanismRing::SetLockedAuthority(bool bNewLocked)
{
	if (!HasAuthority() || bIsLocked == bNewLocked)
	{
		return;
	}

	bIsLocked = bNewLocked;
	OnRep_IsLocked();
}

void AATCoreMechanismRing::OnRep_IsLocked()
{
	RefreshDisplay();
}

void AATCoreMechanismRing::OnRep_StepIndex()
{
	SetActorTickEnabled(true);
	RefreshDisplay();

	if (ActivateSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, ActivateSound, GetActorLocation());
	}
}

void AATCoreMechanismRing::RefreshDisplay()
{
	if (!StatusText)
	{
		return;
	}

	const bool bAligned = IsAligned();
	StatusText->SetTextRenderColor(bAligned ? FColor(120, 240, 140, 255) : FColor(240, 185, 70, 255));
	const TCHAR* StateLabel = bIsLocked ? TEXT("KILITLI") : (bAligned ? TEXT("HIZALI") : TEXT("AYARLA"));
	const FString TextStr = FString::Printf(
		TEXT("%s: %d/%d\n%s"),
		*MechanismLabelASCII,
		CurrentStepIndex,
		TargetStepIndex,
		StateLabel);
	StatusText->SetText(FText::FromString(TextStr));
}

void AATCoreMechanismRing::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!MeshComponent)
	{
		return;
	}

	if (bIsPistonMode)
	{
		FVector Loc = MeshComponent->GetRelativeLocation();
		const float TargetZ = BaseMeshZ + static_cast<float>(CurrentStepIndex) * 20.0f;
		Loc.Z = FMath::FInterpTo(Loc.Z, TargetZ, DeltaTime, 8.0f);
		if (FMath::IsNearlyEqual(Loc.Z, TargetZ, 0.05f))
		{
			Loc.Z = TargetZ;
			SetActorTickEnabled(false);
		}
		MeshComponent->SetRelativeLocation(Loc);
	}
	else
	{
		FRotator Rot = MeshComponent->GetRelativeRotation();
		const float TargetYaw = static_cast<float>(CurrentStepIndex) * (360.0f / FMath::Max(2, StepCount));
		Rot.Yaw = FMath::FInterpTo(Rot.Yaw, TargetYaw, DeltaTime, 8.0f);
		if (FMath::IsNearlyEqual(FMath::FindDeltaAngleDegrees(Rot.Yaw, TargetYaw), 0.0f, 0.1f))
		{
			Rot.Yaw = TargetYaw;
			SetActorTickEnabled(false);
		}
		MeshComponent->SetRelativeRotation(Rot);
	}
}
