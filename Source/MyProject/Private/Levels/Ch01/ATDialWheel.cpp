// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATDialWheel.h"
#include "Characters/ATPlayerBase.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch01/ATDialPanel.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

AATDialWheel::AATDialWheel()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RequiredRole = EATPlayerRole::Kael;
	CycleOrder = {
		EATSymbolId::Gear,
		EATSymbolId::Steam,
		EATSymbolId::Scale,
		EATSymbolId::Key
	};
}

void AATDialWheel::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshVisualState(false);
}

void AATDialWheel::BeginPlay()
{
	Super::BeginPlay();
	bBeginPlayInitialized = true;
	CurrentRollDeg = CurrentSymbolIndex * 90.0f;
	TargetRollDeg = CurrentRollDeg;
	RefreshVisualState(false);
}

void AATDialWheel::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATDialWheel, CurrentSymbolIndex);
	DOREPLIFETIME(AATDialWheel, bIsLocked);
}

EATSymbolId AATDialWheel::GetCurrentSymbol() const
{
	if (CycleOrder.IsEmpty())
	{
		return EATSymbolId::None;
	}

	const int32 SafeIndex = FMath::Clamp(CurrentSymbolIndex, 0, CycleOrder.Num() - 1);
	return CycleOrder[SafeIndex];
}

FText AATDialWheel::GetMechanicalLabelForSymbol(EATSymbolId SymbolId)
{
	switch (SymbolId)
	{
	case EATSymbolId::Gear:
		return FText::FromString(TEXT("Di\u015Fli G\u00F6bek"));
	case EATSymbolId::Steam:
		return FText::FromString(TEXT("Bas\u0131n\u00E7 Vanas\u0131"));
	case EATSymbolId::Scale:
		return FText::FromString(TEXT("Tart\u0131 Kolu"));
	case EATSymbolId::Key:
		return FText::FromString(TEXT("Kilit Pimi"));
	default:
		return FText::FromString(TEXT("Bo\u015F Konum"));
	}
}

bool AATDialWheel::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (bIsLocked || !Super::CanInteract_Implementation(InstigatorPawn))
	{
		return false;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	return PlayerCharacter && PlayerCharacter->CanOperateMechanicalPanels();
}

FText AATDialWheel::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	return FText::Format(
		FText::FromString(TEXT("Kadran #{0}: {1} [E: \u00C7evir]")),
		FText::AsNumber(WheelIndex + 1),
		GetMechanicalLabelForSymbol(GetCurrentSymbol()));
}

void AATDialWheel::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || bIsLocked || CycleOrder.IsEmpty() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	CurrentSymbolIndex = (CurrentSymbolIndex + 1) % CycleOrder.Num();
	OnRep_CurrentSymbolIndex();

	if (OwningPanel)
	{
		OwningPanel->EvaluateCombinationAuthority();
	}
}

void AATDialWheel::SetLockedAuthority(bool bNewLocked)
{
	if (!HasAuthority())
	{
		return;
	}

	bIsLocked = bNewLocked;
}

void AATDialWheel::OnRep_CurrentSymbolIndex()
{
	RefreshVisualState(true);
}

void AATDialWheel::RefreshVisualState(bool bPlayTurnSound)
{
	TargetRollDeg = CurrentSymbolIndex * 90.0f;

	if (MeshComponent)
	{
		if (DialMaterials.IsValidIndex(CurrentSymbolIndex) && DialMaterials[CurrentSymbolIndex])
		{
			MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
			MeshComponent->SetMaterial(0, DialMaterials[CurrentSymbolIndex]);
			if (bBeginPlayInitialized && bPlayTurnSound)
			{
				DetentPulseAlpha = 1.0f;
				SetActorTickEnabled(true);
			}
		}
		else if (!bBeginPlayInitialized || !bPlayTurnSound)
		{
			CurrentRollDeg = TargetRollDeg;
			MeshComponent->SetRelativeRotation(FRotator(0.f, 0.f, CurrentRollDeg));
		}
		else
		{
			SetActorTickEnabled(true);
		}
	}

	if (bPlayTurnSound && TurnSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, TurnSound, GetActorLocation());
	}
}

void AATDialWheel::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!MeshComponent)
	{
		SetActorTickEnabled(false);
		return;
	}

	bool bKeepTicking = false;

	if (DialMaterials.IsValidIndex(CurrentSymbolIndex) && DialMaterials[CurrentSymbolIndex])
	{
		DetentPulseAlpha = FMath::FInterpTo(DetentPulseAlpha, 0.0f, DeltaTime, 16.0f);
		const float DetentRollDeg = -18.0f * DetentPulseAlpha;
		MeshComponent->SetRelativeRotation(FRotator(0.0f, 0.0f, DetentRollDeg));
		if (DetentPulseAlpha > 0.01f)
		{
			bKeepTicking = true;
		}
		else
		{
			DetentPulseAlpha = 0.0f;
			MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
		}
	}
	else
	{
		CurrentRollDeg = FMath::FInterpTo(CurrentRollDeg, TargetRollDeg, DeltaTime, 12.0f);
		MeshComponent->SetRelativeRotation(FRotator(0.f, 0.f, CurrentRollDeg));
		if (!FMath::IsNearlyEqual(CurrentRollDeg, TargetRollDeg, 0.1f))
		{
			bKeepTicking = true;
		}
		else
		{
			CurrentRollDeg = TargetRollDeg;
			MeshComponent->SetRelativeRotation(FRotator(0.f, 0.f, CurrentRollDeg));
		}
	}

	if (!bKeepTicking)
	{
		SetActorTickEnabled(false);
	}
}
