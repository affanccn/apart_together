// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATRailCabin.h"
#include "Characters/ATPlayerBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATRailCabin::AATRailCabin()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PrePhysics;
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

void AATRailCabin::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoTravelTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void AATRailCabin::OnAutoTravelToChapter2Timer()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapter2Authority();
		}
	}
}

void AATRailCabin::OnAutoTravelToChapter3Timer()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapter3Authority();
		}
	}
}

void AATRailCabin::OnAutoTravelToChapter4Timer()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapter4Authority();
		}
	}
}

void AATRailCabin::OnAutoTravelToChapter5Timer()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AATGameMode* ATGM = World->GetAuthGameMode<AATGameMode>())
		{
			ATGM->TravelToChapter5Authority();
		}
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

bool AATRailCabin::IsPawnNearCabinBoardingZone(const APawn* Pawn, float MaxDistance2D) const
{
	if (!Pawn)
	{
		return false;
	}

	const FVector RefLoc = FloorMesh ? FloorMesh->GetComponentLocation() : GetActorLocation();
	const FVector PawnLoc = Pawn->GetActorLocation();
	const float Dist2D = FVector::Dist2D(PawnLoc, RefLoc);
	const float DeltaZ = FMath::Abs(PawnLoc.Z - RefLoc.Z);
	return Dist2D <= MaxDistance2D && DeltaZ <= 240.0f;
}

void AATRailCabin::PullRiderOntoCabinFloorAuthority(APawn* RiderPawn)
{
	if (!HasAuthority() || !RiderPawn || !FloorMesh)
	{
		return;
	}

	FloorMesh->UpdateComponentToWorld();
	const FBox FloorBox = FloorMesh->Bounds.GetBox();
	if (!FloorBox.IsValid)
	{
		return;
	}

	const FVector RiderLoc = RiderPawn->GetActorLocation();
	const FBox InnerSafeBox(
		FVector(FloorBox.Min.X + 35.0f, FloorBox.Min.Y + 35.0f, FloorBox.Min.Z - 50.0f),
		FVector(FloorBox.Max.X - 35.0f, FloorBox.Max.Y - 35.0f, FloorBox.Max.Z + 220.0f));

	if (InnerSafeBox.IsInsideOrOn(RiderLoc))
	{
		return;
	}

	float CapsuleHalfHeight = 96.0f;
	if (const ACharacter* Char = Cast<ACharacter>(RiderPawn))
	{
		if (const UCapsuleComponent* Cap = Char->GetCapsuleComponent())
		{
			CapsuleHalfHeight = Cap->GetScaledCapsuleHalfHeight();
		}
	}

	const FVector Center = FloorBox.GetCenter();
	const FVector SafeDest(Center.X, Center.Y, FloorBox.Max.Z + CapsuleHalfHeight + 4.0f);
	RiderPawn->TeleportTo(SafeDest, RiderPawn->GetActorRotation(), false, true);
}

void AATRailCabin::OnRep_MovementState()
{
	SetActorTickEnabled(bIsMoving && !bReachedDestination);

	if (bIsMoving)
	{
		USoundBase* LiftSound = CabinMoveSound
			? CabinMoveSound.Get()
			: UATAudioSubsystem::GetOrLoadSoundCached(this, TEXT("/Game/Free_Sounds_Pack/cue/Door_Open_4-1_Cue.Door_Open_4-1_Cue"));
		if (LiftSound)
		{
			UATAudioSubsystem::PlayWorldSFX(
				this,
				LiftSound,
				GetActorLocation(),
				0.78f,
				0.85f);
		}
	}
}

void AATRailCabin::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsMoving || MoveStartServerTime < 0.0)
	{
		SetActorTickEnabled(false);
		return;
	}

	UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : MoveStartServerTime);

	const float SafeDuration = FMath::Max(0.1f, TravelDuration);
	const double RawAlpha = FMath::Clamp((Now - MoveStartServerTime) / static_cast<double>(SafeDuration), 0.0, 1.0);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, static_cast<float>(RawAlpha), 2.0f);

	const FVector OldLocation = GetActorLocation();
	const FVector DesiredLocation = StartLocation + MoveDirection.GetSafeNormal() * TravelDistance * SmoothAlpha;
	const FVector Delta = DesiredLocation - OldLocation;

	TArray<AATPlayerBase*> Riders;
	if (World && FloorMesh && !Delta.IsNearlyZero())
	{
		const FBox OldFloorBox = FloorMesh->Bounds.GetBox();
		for (TActorIterator<AATPlayerBase> It(World); It; ++It)
		{
			AATPlayerBase* Player = *It;
			if (!Player || (!HasAuthority() && !Player->IsLocallyControlled()))
			{
				continue;
			}

			const UCharacterMovementComponent* CMC = Player->GetCharacterMovement();
			if (CMC && CMC->GetMovementBaseObject() == FloorMesh.Get())
			{
				Riders.Add(Player);
				continue;
			}

			const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
			const float CapsuleHalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 96.0f;
			const FVector PlayerLoc = Player->GetActorLocation();
			const float FootZ = PlayerLoc.Z - CapsuleHalfHeight;

			const bool bInsideXY =
				PlayerLoc.X >= (OldFloorBox.Min.X - 30.0f) && PlayerLoc.X <= (OldFloorBox.Max.X + 30.0f) &&
				PlayerLoc.Y >= (OldFloorBox.Min.Y - 30.0f) && PlayerLoc.Y <= (OldFloorBox.Max.Y + 30.0f);
			const bool bNearFloorZ =
				FootZ >= (OldFloorBox.Min.Z - 40.0f) && FootZ <= (OldFloorBox.Max.Z + 50.0f);

			if (bInsideXY && bNearFloorZ)
			{
				Riders.Add(Player);
			}
		}
	}

	SetActorLocation(DesiredLocation, false);

	if (FloorMesh && !Riders.IsEmpty())
	{
		FloorMesh->UpdateComponentToWorld();
		const FBox NewFloorBox = FloorMesh->Bounds.GetBox();

		for (AATPlayerBase* Player : Riders)
		{
			if (!Player)
			{
				continue;
			}

			UCharacterMovementComponent* CMC = Player->GetCharacterMovement();
			const UCapsuleComponent* Capsule = Player->GetCapsuleComponent();
			const float CapsuleHalfHeight = Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 96.0f;

			if (Delta.Z > 0.0f)
			{
				FVector NewPlayerLoc = Player->GetActorLocation() + Delta;
				NewPlayerLoc.Z = FMath::Max(NewPlayerLoc.Z, NewFloorBox.Max.Z + CapsuleHalfHeight + 2.0f);
				const float EdgeMargin = 28.0f;
				if (NewFloorBox.Max.X - NewFloorBox.Min.X > EdgeMargin * 2.0f)
				{
					NewPlayerLoc.X = FMath::Clamp(NewPlayerLoc.X, NewFloorBox.Min.X + EdgeMargin, NewFloorBox.Max.X - EdgeMargin);
				}
				if (NewFloorBox.Max.Y - NewFloorBox.Min.Y > EdgeMargin * 2.0f)
				{
					NewPlayerLoc.Y = FMath::Clamp(NewPlayerLoc.Y, NewFloorBox.Min.Y + EdgeMargin, NewFloorBox.Max.Y - EdgeMargin);
				}
				Player->SetActorLocation(NewPlayerLoc, false, nullptr, ETeleportType::TeleportPhysics);

				if (CMC)
				{
					if (CMC->Velocity.Z < 0.0f)
					{
						CMC->Velocity.Z = 0.0f;
					}
					if (CMC->IsFalling())
					{
						CMC->SetMovementMode(MOVE_Walking);
					}
				}
			}
			else if (Delta.Z <= 0.0f && CMC && CMC->GetMovementBaseObject() != FloorMesh.Get() && CMC->Velocity.Z <= 5.0f)
			{
				FVector NewPlayerLoc = Player->GetActorLocation() + Delta;
				const float EdgeMargin = 28.0f;
				if (NewFloorBox.Max.X - NewFloorBox.Min.X > EdgeMargin * 2.0f)
				{
					NewPlayerLoc.X = FMath::Clamp(NewPlayerLoc.X, NewFloorBox.Min.X + EdgeMargin, NewFloorBox.Max.X - EdgeMargin);
				}
				if (NewFloorBox.Max.Y - NewFloorBox.Min.Y > EdgeMargin * 2.0f)
				{
					NewPlayerLoc.Y = FMath::Clamp(NewPlayerLoc.Y, NewFloorBox.Min.Y + EdgeMargin, NewFloorBox.Max.Y - EdgeMargin);
				}
				Player->SetActorLocation(NewPlayerLoc, false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}

	if (RawAlpha >= 1.0 && !bReachedDestination)
	{
		bReachedDestination = true;
		bIsMoving = false;
		SetActorTickEnabled(false);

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

			if (bAutoTravelToChapter2AfterComplete && World)
			{
				World->GetTimerManager().SetTimer(
					AutoTravelTimerHandle,
					this,
					&AATRailCabin::OnAutoTravelToChapter2Timer,
					FMath::Max(16.0f, AutoTravelDelaySeconds),
					false);
			}
		}

		if (HasAuthority() && bTriggersChapter2Complete)
		{
			if (AATGameState* AuthGS = World ? World->GetGameState<AATGameState>() : nullptr)
			{
				AuthGS->SetChapter2Stage(EATChapter2Stage::Chapter2Complete);
				AuthGS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("B\u00D6L\u00DCM 2 TAMAMLANDI")),
					FText::FromString(TEXT("Dikey roller yer de\u011Fi\u015Ftirdi. Eiren labirente, Kael kontrol odas\u0131na ula\u015Ft\u0131.")),
					6.0f);
			}

			if (bAutoTravelToChapter3AfterComplete && World)
			{
				World->GetTimerManager().SetTimer(
					AutoTravelTimerHandle,
					this,
					&AATRailCabin::OnAutoTravelToChapter3Timer,
					FMath::Max(16.0f, AutoTravelDelaySeconds),
					false);
			}
		}

		if (HasAuthority() && bTriggersChapter3Complete)
		{
			if (AATGameState* AuthGS = World ? World->GetGameState<AATGameState>() : nullptr)
			{
				AuthGS->SetChapter3Stage(EATChapter3Stage::Chapter3Complete);
				AuthGS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("B\u00D6L\u00DCM 3 TAMAMLANDI")),
					FText::FromString(TEXT("Eiren d\u0131\u015F surlara, Kael makine dairesine ta\u015F\u0131nd\u0131. Kale sizi yeniden ay\u0131rd\u0131.")),
					6.0f);
			}

			if (bAutoTravelToChapter4AfterComplete && World)
			{
				World->GetTimerManager().SetTimer(
					AutoTravelTimerHandle,
					this,
					&AATRailCabin::OnAutoTravelToChapter4Timer,
					FMath::Max(16.0f, AutoTravelDelaySeconds),
					false);
			}
		}

		if (HasAuthority() && bTriggersChapter4Complete)
		{
			if (AATGameState* AuthGS = World ? World->GetGameState<AATGameState>() : nullptr)
			{
				AuthGS->SetChapter4Stage(EATChapter4Stage::Chapter4Complete);
				AuthGS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("B\u00D6L\u00DCM 4 TAMAMLANDI")),
					FText::FromString(TEXT("Dev silindir sizi ay\u0131rd\u0131. Eiren \u00FCst halka odaya, Kael alt merkez odaya ula\u015Ft\u0131.")),
					6.0f);
			}

			if (bAutoTravelToChapter5AfterComplete && World)
			{
				World->GetTimerManager().SetTimer(
					AutoTravelTimerHandle,
					this,
					&AATRailCabin::OnAutoTravelToChapter5Timer,
					FMath::Max(16.0f, AutoTravelDelaySeconds),
					false);
			}
		}
	}
}
