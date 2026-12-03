// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch03/ATExhaustValve.h"
#include "Characters/ATPlayerBase.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch03/ATSteamTrapRoom.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

AATExhaustValve::AATExhaustValve()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RequiredRole = EATPlayerRole::Kael;

	WheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WheelMesh"));
	WheelMesh->SetupAttachment(MeshComponent);
	WheelMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 58.0f));
	WheelMesh->SetCollisionProfileName(TEXT("NoCollision"));
}

void AATExhaustValve::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshValveVisual(false);
}

void AATExhaustValve::BeginPlay()
{
	Super::BeginPlay();
	bBeginPlayInitialized = true;
	CurrentWheelYaw = TurnCount * 90.0f;
	TargetWheelYaw = CurrentWheelYaw;
	RefreshValveVisual(false);
}

void AATExhaustValve::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATExhaustValve, TurnCount);
}

bool AATExhaustValve::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (!Super::CanInteract_Implementation(InstigatorPawn))
	{
		return false;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	return PlayerCharacter && PlayerCharacter->CanOperateMechanicalPanels();
}

FText AATExhaustValve::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	return FText::Format(
		FText::FromString(TEXT("Tahliye Vanas\u0131 ({0}) [E: Kapat]")),
		FText::FromName(ChamberCode));
}

void AATExhaustValve::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	if (TargetTrapRoom && TargetTrapRoom->IsTrapActive())
	{
		if (TargetTrapRoom->IsExhaustLockedOut())
		{
			if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
			{
				GS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("KAEL")),
					FText::FromString(TEXT("Vana bas\u0131n\u00e7la kilitlendi \u2014 3 saniye bekle!")),
					2.5f);
			}
			return;
		}

		++TurnCount;
		OnRep_TurnCount();

		if (bIsCorrectValve)
		{
			TargetTrapRoom->DisarmAuthority();
		}
		else
		{
			TargetTrapRoom->TriggerWrongValveLockoutAuthority(3.0f);
			if (WrongValveSound)
			{
				Multicast_PlayWrongValveSound();
			}
			if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
			{
				GS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("KAEL")),
					FText::FromString(TEXT("Bu hat bo\u015F! Yanl\u0131\u015F tahliye vanas\u0131 \u2014 3 sn kilitlenme! B\u00F6lme kodunu tekrar kontrol et!")),
					4.0f);
			}
		}
		return;
	}

	++TurnCount;
	OnRep_TurnCount();
}

void AATExhaustValve::Multicast_PlayWrongValveSound_Implementation()
{
	if (WrongValveSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, WrongValveSound, GetActorLocation());
	}
}

void AATExhaustValve::OnRep_TurnCount()
{
	RefreshValveVisual(true);
}

void AATExhaustValve::RefreshValveVisual(bool bPlaySound)
{
	TargetWheelYaw = TurnCount * 90.0f;
	if (WheelMesh)
	{
		if (!bBeginPlayInitialized || !bPlaySound)
		{
			CurrentWheelYaw = TargetWheelYaw;
			WheelMesh->SetRelativeRotation(FRotator(0.0f, CurrentWheelYaw, 0.0f));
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

void AATExhaustValve::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!WheelMesh)
	{
		SetActorTickEnabled(false);
		return;
	}

	CurrentWheelYaw = FMath::FInterpTo(CurrentWheelYaw, TargetWheelYaw, DeltaTime, 10.0f);
	WheelMesh->SetRelativeRotation(FRotator(0.0f, CurrentWheelYaw, 0.0f));
	if (FMath::IsNearlyEqual(CurrentWheelYaw, TargetWheelYaw, 0.1f))
	{
		CurrentWheelYaw = TargetWheelYaw;
		WheelMesh->SetRelativeRotation(FRotator(0.0f, CurrentWheelYaw, 0.0f));
		SetActorTickEnabled(false);
	}
}
