// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATSyncedLever.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch01/ATRailCabin.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATSyncedLever::AATSyncedLever()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	RequiredRole = EATPlayerRole::None;
	DefaultPromptText = FText::FromString(TEXT("Pirin\u00E7 Kolu \u00C7ek [E]"));

	HandleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandleMesh"));
	HandleMesh->SetupAttachment(MeshComponent);
	HandleMesh->SetRelativeLocation(FVector(0.f, 0.f, 45.f));
	HandleMesh->SetCollisionProfileName(TEXT("NoCollision"));
}

void AATSyncedLever::BeginPlay()
{
	Super::BeginPlay();
}

void AATSyncedLever::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ResetTimerHandle);
		World->GetTimerManager().ClearTimer(Dialogue1TimerHandle);
		World->GetTimerManager().ClearTimer(Dialogue2TimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void AATSyncedLever::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATSyncedLever, LeverState);
	DOREPLIFETIME(AATSyncedLever, PullStartServerTime);
}

double AATSyncedLever::GetAuthoritativeTimeSeconds() const
{
	const UWorld* World = GetWorld();
	if (const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr)
	{
		return GS->GetAuthoritativeServerTime();
	}
	return World ? World->GetTimeSeconds() : 0.0;
}

bool AATSyncedLever::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return LeverState == EATLeverState::Idle && Super::CanInteract_Implementation(InstigatorPawn);
}

FText AATSyncedLever::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	// Deliberately never display any warning or "wait for partner" UI text on single pull.
	return CanInteract_Implementation(InstigatorPawn) ? DefaultPromptText : FText::GetEmpty();
}

bool AATSyncedLever::IsInSyncWindow(double QueryServerTime, float WindowSeconds) const
{
	return LeverState == EATLeverState::PullingResistance
		&& PullStartServerTime >= 0.0
		&& (QueryServerTime - PullStartServerTime) <= static_cast<double>(WindowSeconds);
}

void AATSyncedLever::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const double ServerTime = GetAuthoritativeTimeSeconds();

	if (PartnerLever
		&& PartnerLever->IsInSyncWindow(ServerTime, SyncWindowSeconds)
		&& PartnerLever->PullingPawn.Get() != InstigatorPawn)
	{
		const bool bPlayCh01Dialogue = bPlayChapter1SeparationDialogues || PartnerLever->bPlayChapter1SeparationDialogues;

		TSet<AATRailCabin*> AllCabins;
		for (AATRailCabin* Cabin : TargetCabins)
		{
			if (Cabin)
			{
				AllCabins.Add(Cabin);
			}
		}
		for (AATRailCabin* Cabin : PartnerLever->TargetCabins)
		{
			if (Cabin)
			{
				AllCabins.Add(Cabin);
			}
		}

		auto FindClosestBoardingCabin = [&AllCabins](const APawn* Rider) -> AATRailCabin*
		{
			AATRailCabin* Best = nullptr;
			float BestDistSq = FLT_MAX;
			if (!Rider)
			{
				return nullptr;
			}
			for (AATRailCabin* Cabin : AllCabins)
			{
				if (Cabin && Cabin->IsPawnNearCabinBoardingZone(Rider))
				{
					const float DistSq = FVector::DistSquared2D(Rider->GetActorLocation(), Cabin->GetActorLocation());
					if (DistSq < BestDistSq)
					{
						BestDistSq = DistSq;
						Best = Cabin;
					}
				}
			}
			return Best;
		};

		APawn* PartnerPawn = PartnerLever->PullingPawn.Get();
		AATRailCabin* InstigatorCabin = FindClosestBoardingCabin(InstigatorPawn);
		AATRailCabin* PartnerCabin = FindClosestBoardingCabin(PartnerPawn);
		if (!AllCabins.IsEmpty() && (!InstigatorCabin || !PartnerCabin))
		{
			PartnerLever->ResetAfterResistanceTimeout();
			ResetAfterResistanceTimeout();
			if (AATGameState* GS = World->GetGameState<AATGameState>())
			{
				GS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("KAB\u0130N")),
					FText::FromString(TEXT("\u00d6nce her iki oyuncu da kabin platformuna yakla\u015fmal\u0131.")),
					3.0f);
			}
			return;
		}

		if (InstigatorCabin)
		{
			InstigatorCabin->PullRiderOntoCabinFloorAuthority(InstigatorPawn);
		}
		if (PartnerCabin)
		{
			PartnerCabin->PullRiderOntoCabinFloorAuthority(PartnerPawn);
		}

		PartnerLever->CompleteSynchronizedPullAuthority();
		CompleteSynchronizedPullAuthority();

		if (bPlayCh01Dialogue)
		{
			if (AATGameState* GS = World->GetGameState<AATGameState>())
			{
				GS->SetChapter1Stage(EATChapter1Stage::CabinsSeparated);
			}

			World->GetTimerManager().SetTimer(Dialogue1TimerHandle, this, &AATSyncedLever::PlaySeparationLine1, 0.5f, false);
			World->GetTimerManager().SetTimer(Dialogue2TimerHandle, this, &AATSyncedLever::PlaySeparationLine2, 4.2f, false);
		}

		for (AATRailCabin* Cabin : AllCabins)
		{
			Cabin->StartMovementAuthority(ServerTime);
		}
	}
	else
	{
		PullingPawn = InstigatorPawn;
		LeverState = EATLeverState::PullingResistance;
		PullStartServerTime = ServerTime;
		OnRep_LeverState();

		World->GetTimerManager().ClearTimer(ResetTimerHandle);
		World->GetTimerManager().SetTimer(
			ResetTimerHandle,
			this,
			&AATSyncedLever::ResetAfterResistanceTimeout,
			FMath::Max(0.1f, SyncWindowSeconds),
			false);
	}
}

void AATSyncedLever::CompleteSynchronizedPullAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ResetTimerHandle);
	}

	PullingPawn.Reset();
	LeverState = EATLeverState::LockedSynced;
	PullStartServerTime = GetAuthoritativeTimeSeconds();
	OnRep_LeverState();
}

void AATSyncedLever::ResetAfterResistanceTimeout()
{
	if (!HasAuthority() || LeverState == EATLeverState::LockedSynced)
	{
		return;
	}

	PullingPawn.Reset();
	LeverState = EATLeverState::Idle;
	PullStartServerTime = -1.0;
	OnRep_LeverState();
}

void AATSyncedLever::OnRep_LeverState()
{
	SetActorTickEnabled(true);

	if (LeverState == EATLeverState::PullingResistance && ResistanceSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, ResistanceSound, GetActorLocation());
	}
	else if (LeverState == EATLeverState::LockedSynced && LockedSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, LockedSound, GetActorLocation());
	}
}

void AATSyncedLever::PlaySeparationLine1()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("Bekle \u2014 kap\u0131 a\u00E7\u0131lm\u0131yor! Zemin hareket ediyor!")),
			3.5f);
	}
}

void AATSyncedLever::PlaySeparationLine2()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("EIREN")),
			FText::FromString(TEXT("Kael! Yukar\u0131 \u00E7\u0131k\u0131yorum \u2014 sen a\u015Fa\u011F\u0131 iniyorsun! Telsizi a\u00E7\u0131k tut!")),
			4.5f);
	}
}

void AATSyncedLever::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!HandleMesh)
	{
		return;
	}

	float TargetPitch = 0.0f;
	if (LeverState == EATLeverState::PullingResistance)
	{
		const double Elapsed = FMath::Max(0.0, GetAuthoritativeTimeSeconds() - PullStartServerTime);
		const float Shudder = static_cast<float>(FMath::Sin(Elapsed * 42.0)) * 3.5f;
		TargetPitch = -28.0f + Shudder;
	}
	else if (LeverState == EATLeverState::LockedSynced)
	{
		TargetPitch = -65.0f;
	}

	CurrentHandlePitch = FMath::FInterpTo(CurrentHandlePitch, TargetPitch, DeltaTime, 14.0f);
	HandleMesh->SetRelativeRotation(FRotator(CurrentHandlePitch, 0.f, 0.f));

	if (LeverState != EATLeverState::PullingResistance && FMath::IsNearlyEqual(CurrentHandlePitch, TargetPitch, 0.1f))
	{
		CurrentHandlePitch = TargetPitch;
		HandleMesh->SetRelativeRotation(FRotator(CurrentHandlePitch, 0.f, 0.f));
		SetActorTickEnabled(false);
	}
}
