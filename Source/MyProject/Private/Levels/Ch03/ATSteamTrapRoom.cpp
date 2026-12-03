// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch03/ATSteamTrapRoom.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATSteamTrapRoom::AATSteamTrapRoom()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TrapTriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TrapTriggerBox"));
	TrapTriggerBox->SetupAttachment(SceneRoot);
	TrapTriggerBox->SetBoxExtent(FVector(120.0f, 150.0f, 140.0f));
	TrapTriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	EntryDoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EntryDoorMesh"));
	EntryDoorMesh->SetupAttachment(SceneRoot);
	EntryDoorMesh->SetRelativeLocation(FVector(-190.0f, 0.0f, 120.0f));
	EntryDoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EntryDoorMesh->SetVisibility(false);

	ExitDoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExitDoorMesh"));
	ExitDoorMesh->SetupAttachment(SceneRoot);
	ExitDoorMesh->SetRelativeLocation(FVector(190.0f, 0.0f, 120.0f));
	ExitDoorMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ExitDoorMesh->SetVisibility(false);

	ChamberCodeText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ChamberCodeText"));
	ChamberCodeText->SetupAttachment(SceneRoot);
	ChamberCodeText->SetRelativeLocation(FVector(0.0f, 0.0f, 190.0f));
	ChamberCodeText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	ChamberCodeText->SetHorizontalAlignment(EHTA_Center);
	ChamberCodeText->SetVerticalAlignment(EVRTA_TextCenter);
	ChamberCodeText->SetWorldSize(24.0f);
	ChamberCodeText->SetTextRenderColor(FColor(240, 185, 70, 255));
}

void AATSteamTrapRoom::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshTrapVisuals();
}

void AATSteamTrapRoom::BeginPlay()
{
	Super::BeginPlay();
	if (EntryDoorMesh)
	{
		EntryDoorClosedRelLoc = EntryDoorMesh->GetRelativeLocation();
	}
	if (ExitDoorMesh)
	{
		ExitDoorClosedRelLoc = ExitDoorMesh->GetRelativeLocation();
	}
	DoorClosedAlpha = (TrapState == EATSteamTrapState::Active) ? 1.0f : 0.0f;
	bBeginPlayInitialized = true;
	RefreshTrapVisuals();
	ApplyDoorPositions();

	if (TrapTriggerBox)
	{
		TrapTriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AATSteamTrapRoom::OnTrapTriggerBeginOverlap);
	}
}

void AATSteamTrapRoom::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SurvivalTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void AATSteamTrapRoom::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATSteamTrapRoom, TrapState);
	DOREPLIFETIME(AATSteamTrapRoom, TrapStartServerTime);
}

void AATSteamTrapRoom::OnTrapTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || TrapState != EATSteamTrapState::Armed)
	{
		return;
	}

	AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (!PlayerCharacter || PlayerCharacter->GetPlayerRole() != EATPlayerRole::Eiren)
	{
		return;
	}

	UWorld* World = GetWorld();
	AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;

	// Gently pull Eiren inside chamber bounds so animated door closure cannot pin her in the threshold.
	const FTransform RoomXform = GetActorTransform();
	FVector LocalPos = RoomXform.InverseTransformPosition(PlayerCharacter->GetActorLocation());
	if (FMath::Abs(LocalPos.X) > 95.0f)
	{
		LocalPos.X = FMath::Clamp(LocalPos.X, -85.0f, 85.0f);
		PlayerCharacter->TeleportTo(RoomXform.TransformPosition(LocalPos), PlayerCharacter->GetActorRotation(), false, true);
	}

	TrappedEiren = PlayerCharacter;
	TrapState = EATSteamTrapState::Active;
	TrapStartServerTime = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
	OnRep_TrapState();

	PlayerCharacter->SetSteamTrapTensionAuthority(true, SurvivalSeconds);

	if (GS)
	{
		GS->SetChapter3Stage(EATChapter3Stage::SteamTrapActive);
		const FText Line = FText::Format(
			FText::FromString(TEXT("Kap\u0131lar kapand\u0131! Oda s\u0131cak buharla doluyor \u2014 B\u00F6lme {0}! Kael, tahliye vanas\u0131n\u0131 kapat!")),
			FText::FromName(ChamberCode));
		GS->Multicast_BroadcastDialogue(FText::FromString(TEXT("EIREN")), Line, 5.5f);
	}

	if (World)
	{
		World->GetTimerManager().ClearTimer(SurvivalTimerHandle);
		World->GetTimerManager().SetTimer(
			SurvivalTimerHandle,
			this,
			&AATSteamTrapRoom::OnSurvivalTimerExpired,
			FMath::Max(1.0f, SurvivalSeconds),
			false);
	}
}

void AATSteamTrapRoom::DisarmAuthority()
{
	if (!HasAuthority() || TrapState != EATSteamTrapState::Active)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(SurvivalTimerHandle);
	}

	if (AATPlayerBase* Eiren = TrappedEiren.Get())
	{
		Eiren->SetSteamTrapTensionAuthority(false, 0.0f);
	}
	TrappedEiren.Reset();

	TrapState = EATSteamTrapState::Disarmed;
	TrapStartServerTime = -1.0;
	NextValveAttemptServerTime = -1.0;
	OnRep_TrapState();

	if (AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr)
	{
		GS->SetChapter3Stage(EATChapter3Stage::MazeNavigation);
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("Tahliye a\u00E7\u0131ld\u0131! Buhar \u00E7ekiliyor, ge\u00E7ebilirsin!")),
			4.5f);
	}
}

void AATSteamTrapRoom::ResetTrapAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(SurvivalTimerHandle);
	}

	if (AATPlayerBase* Eiren = TrappedEiren.Get())
	{
		Eiren->SetSteamTrapTensionAuthority(false, 0.0f);
	}
	TrappedEiren.Reset();

	TrapState = EATSteamTrapState::Armed;
	TrapStartServerTime = -1.0;
	NextValveAttemptServerTime = -1.0;
	OnRep_TrapState();

	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		if (GS->GetChapter3Stage() == EATChapter3Stage::SteamTrapActive)
		{
			GS->SetChapter3Stage(EATChapter3Stage::MazeNavigation);
		}
	}
}

bool AATSteamTrapRoom::IsExhaustLockedOut() const
{
	if (NextValveAttemptServerTime < 0.0)
	{
		return false;
	}
	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
	return Now < NextValveAttemptServerTime;
}

void AATSteamTrapRoom::TriggerWrongValveLockoutAuthority(float LockoutSeconds)
{
	if (!HasAuthority())
	{
		return;
	}
	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
	NextValveAttemptServerTime = Now + static_cast<double>(FMath::Max(0.5f, LockoutSeconds));
}

void AATSteamTrapRoom::OnSurvivalTimerExpired()
{
	if (!HasAuthority() || TrapState != EATSteamTrapState::Active)
	{
		return;
	}

	UWorld* World = GetWorld();
	AATPlayerBase* Eiren = TrappedEiren.Get();
	if (World && Eiren)
	{
		const float DistSq = FVector::DistSquared(Eiren->GetActorLocation(), GetActorLocation());
		if (DistSq > FMath::Square(340.0f))
		{
			ResetTrapAuthority();
			return;
		}

		if (AATGameState* GS = World->GetGameState<AATGameState>())
		{
			GS->Multicast_BroadcastDialogue(
				FText::FromString(TEXT("EIREN")),
				FText::FromString(TEXT("Buhar \u00E7ok yo\u011Fun\u2026 nefes alam\u0131yorum!")),
				3.5f);
		}

		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->HandlePlayerFallRespawn(Eiren);
			return;
		}
	}

	ResetTrapAuthority();
}

void AATSteamTrapRoom::OnRep_TrapState()
{
	RefreshTrapVisuals();

	if (TrapState == EATSteamTrapState::Active && DoorSlamSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, DoorSlamSound, GetActorLocation());
	}
	else if (TrapState == EATSteamTrapState::Disarmed && VentReleaseSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, VentReleaseSound, GetActorLocation());
	}
}

void AATSteamTrapRoom::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bBeginPlayInitialized)
	{
		SetActorTickEnabled(false);
		return;
	}

	const float TargetAlpha = (TrapState == EATSteamTrapState::Active) ? 1.0f : 0.0f;
	const float Speed = (TargetAlpha > DoorClosedAlpha) ? (1.0f / 0.45f) : (1.0f / 0.55f);
	DoorClosedAlpha = FMath::FInterpConstantTo(DoorClosedAlpha, TargetAlpha, DeltaTime, Speed);
	ApplyDoorPositions();

	if (FMath::IsNearlyEqual(DoorClosedAlpha, TargetAlpha, KINDA_SMALL_NUMBER))
	{
		DoorClosedAlpha = TargetAlpha;
		ApplyDoorPositions();
		SetActorTickEnabled(false);
	}
}

void AATSteamTrapRoom::ApplyDoorPositions()
{
	const float ZOffset = (1.0f - DoorClosedAlpha) * OpenDoorOffsetZ;
	const bool bDoorsBlocking = (DoorClosedAlpha >= 0.25f);
	const bool bDoorsVisible = (DoorClosedAlpha > 0.02f);

	if (EntryDoorMesh)
	{
		EntryDoorMesh->SetRelativeLocation(EntryDoorClosedRelLoc + FVector(0.0f, 0.0f, ZOffset));
		EntryDoorMesh->SetCollisionEnabled(bDoorsBlocking ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		EntryDoorMesh->SetVisibility(bDoorsVisible);
	}

	if (ExitDoorMesh)
	{
		ExitDoorMesh->SetRelativeLocation(ExitDoorClosedRelLoc + FVector(0.0f, 0.0f, ZOffset));
		ExitDoorMesh->SetCollisionEnabled(bDoorsBlocking ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		ExitDoorMesh->SetVisibility(bDoorsVisible);
	}
}

void AATSteamTrapRoom::RefreshTrapVisuals()
{
	const bool bDoorsClosed = (TrapState == EATSteamTrapState::Active);

	if (!bBeginPlayInitialized)
	{
		if (EntryDoorMesh)
		{
			EntryDoorMesh->SetCollisionEnabled(bDoorsClosed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			EntryDoorMesh->SetVisibility(bDoorsClosed);
		}

		if (ExitDoorMesh)
		{
			ExitDoorMesh->SetCollisionEnabled(bDoorsClosed ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
			ExitDoorMesh->SetVisibility(bDoorsClosed);
		}
	}
	else
	{
		SetActorTickEnabled(true);
	}

	if (ChamberCodeText)
	{
		const FString Display = FString::Printf(TEXT("BOLME %s"), *ChamberCode.ToString());
		ChamberCodeText->SetText(FText::FromString(Display));
	}
}
