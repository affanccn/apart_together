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
	if (MeshComponent)
	{
		if (DialMaterials.IsValidIndex(CurrentSymbolIndex) && DialMaterials[CurrentSymbolIndex])
		{
			MeshComponent->SetRelativeRotation(FRotator::ZeroRotator);
			MeshComponent->SetMaterial(0, DialMaterials[CurrentSymbolIndex]);
		}
		else
		{
			MeshComponent->SetRelativeRotation(FRotator(0.f, 0.f, CurrentSymbolIndex * 90.0f));
		}
	}

	if (bPlayTurnSound && TurnSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, TurnSound, GetActorLocation());
	}
}
