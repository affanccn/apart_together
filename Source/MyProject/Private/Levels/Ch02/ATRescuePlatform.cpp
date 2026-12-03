// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch02/ATRescuePlatform.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch02/ATPressureGauge.h"
#include "Levels/Ch02/ATSteamValve.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATRescuePlatform::AATRescuePlatform()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(false);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	PlatformMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatformMesh"));
	PlatformMesh->SetupAttachment(SceneRoot);
	PlatformMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	LandingZone = CreateDefaultSubobject<UBoxComponent>(TEXT("LandingZone"));
	LandingZone->SetupAttachment(SceneRoot);
	LandingZone->SetBoxExtent(FVector(140.f, 140.f, 90.f));
	LandingZone->SetRelativeLocation(FVector(0.f, 0.f, 95.f));
	LandingZone->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	RequiredLockDirections = { EATLockDirection::Left, EATLockDirection::Right, EATLockDirection::Center };
}

void AATRescuePlatform::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		StartLocation = GetActorLocation();
	}

	if (LandingZone)
	{
		LandingZone->OnComponentBeginOverlap.AddDynamic(this, &AATRescuePlatform::OnLandingZoneBeginOverlap);
	}
}

void AATRescuePlatform::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(OverlapPollTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}

void AATRescuePlatform::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATRescuePlatform, bIsMoving);
	DOREPLIFETIME(AATRescuePlatform, MoveStartServerTime);
	DOREPLIFETIME(AATRescuePlatform, StartLocation);
	DOREPLIFETIME(AATRescuePlatform, TargetOffset);
	DOREPLIFETIME(AATRescuePlatform, MoveSpeed);
	DOREPLIFETIME(AATRescuePlatform, bRescueCompleted);
}

void AATRescuePlatform::EvaluateRescueConditionsAuthority()
{
	if (!HasAuthority() || bIsMoving || bArrivedAtRescueSpot || bRescueCompleted)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	if (!GS || GS->GetChapter2Stage() != EATChapter2Stage::BridgeCollapsed)
	{
		return;
	}

	if (PressureValve && PressureValve->GetCurrentPressureLevel() != RequiredPressureLevel)
	{
		return;
	}

	if (LockValves.Num() != RequiredLockDirections.Num() || LockValves.IsEmpty())
	{
		return;
	}

	for (int32 Index = 0; Index < LockValves.Num(); ++Index)
	{
		const AATSteamValve* Valve = LockValves[Index];
		if (!Valve || Valve->GetCurrentLockDirection() != RequiredLockDirections[Index])
		{
			return;
		}
	}

	const double ServerTime = GS->GetAuthoritativeServerTime();

	StartLocation = GetActorLocation();
	MoveStartServerTime = ServerTime;
	bIsMoving = true;
	OnRep_PlatformMovement();

	if (AATGameState* AuthGS = World ? World->GetGameState<AATGameState>() : nullptr)
	{
		AuthGS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("Ray kilitleri tamam! Kurtarma platformunu alt\u0131na s\u00FCr\u00FCyorum \u2014 biraz daha dayan!")),
			4.0f);
	}
}

void AATRescuePlatform::OnRep_PlatformMovement()
{
	SetActorTickEnabled(bIsMoving);

	if (!bIsMoving && MoveStartServerTime < 0.0)
	{
		bArrivedAtRescueSpot = false;
		SetActorLocation(StartLocation, false);
		return;
	}

	if (bIsMoving && MoveSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, MoveSound, GetActorLocation());
	}
}

void AATRescuePlatform::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsMoving || MoveStartServerTime < 0.0)
	{
		SetActorTickEnabled(false);
		return;
	}

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : MoveStartServerTime);

	const float Distance = FMath::Max(1.0f, TargetOffset.Size());
	const float SafeSpeed = FMath::Max(10.0f, MoveSpeed);
	const double Duration = static_cast<double>(Distance / SafeSpeed);
	const double RawAlpha = FMath::Clamp((Now - MoveStartServerTime) / Duration, 0.0, 1.0);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, static_cast<float>(RawAlpha), 2.0f);

	SetActorLocation(StartLocation + TargetOffset * SmoothAlpha, false);

	if (RawAlpha >= 1.0 && !bArrivedAtRescueSpot)
	{
		bArrivedAtRescueSpot = true;
		bIsMoving = false;
		SetActorTickEnabled(false);

		if (ArrivedSound)
		{
			UATAudioSubsystem::PlayWorldSFX(this, ArrivedSound, GetActorLocation());
		}

		if (HasAuthority())
		{
			if (AATGameState* AuthGS = World ? World->GetGameState<AATGameState>() : nullptr)
			{
				AuthGS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("KAEL")),
					FText::FromString(TEXT("Platform alt\u0131nda! Kendini b\u0131rak [Space / E]!")),
					4.5f);
			}

			TryCompleteRescueForOverlappingEiren();
			if (!bRescueCompleted && GetWorld())
			{
				GetWorld()->GetTimerManager().SetTimer(
					OverlapPollTimerHandle,
					this,
					&AATRescuePlatform::TryCompleteRescueForOverlappingEiren,
					0.15f,
					true);
			}
		}
	}
}

void AATRescuePlatform::ResetRescuePlatformAuthority()
{
	if (!HasAuthority() || bRescueCompleted)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(OverlapPollTimerHandle);
	}

	bIsMoving = false;
	bArrivedAtRescueSpot = false;
	MoveStartServerTime = -1.0;
	SetActorLocation(StartLocation, false);
	OnRep_PlatformMovement();
}

void AATRescuePlatform::TryCompleteRescueForOverlappingEiren()
{
	if (!HasAuthority() || bRescueCompleted || !bArrivedAtRescueSpot || !LandingZone)
	{
		return;
	}

	TArray<AActor*> OverlappingPlayers;
	LandingZone->GetOverlappingActors(OverlappingPlayers, AATPlayerBase::StaticClass());
	for (AActor* Actor : OverlappingPlayers)
	{
		const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(Actor);
		if (PlayerCharacter && PlayerCharacter->GetPlayerRole() == EATPlayerRole::Eiren && !PlayerCharacter->IsHangingOnLedge())
		{
			bRescueCompleted = true;
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().ClearTimer(OverlapPollTimerHandle);
			}
			if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
			{
				GS->SetCheckpointAuthority(
					FName(TEXT("CP_Ch02_PostRescue")),
					PlayerCharacter->GetActorLocation() + FVector(0.0f, 0.0f, 15.0f),
					PlayerCharacter->GetActorRotation());
				GS->SetChapter2Stage(EATChapter2Stage::RescueComplete);
				GS->Multicast_BroadcastDialogue(
					FText::FromString(TEXT("KAEL")),
					FText::FromString(TEXT("\u0130\u015Fte bu! Kurtuldun \u2014 kar\u015F\u0131daki \u00E7\u0131k\u0131\u015F kabinine ilerle!")),
					4.5f);
			}
			return;
		}
	}
}

void AATRescuePlatform::OnLandingZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || bRescueCompleted || !bArrivedAtRescueSpot)
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (PlayerCharacter && PlayerCharacter->GetPlayerRole() == EATPlayerRole::Eiren && !PlayerCharacter->IsHangingOnLedge())
	{
		TryCompleteRescueForOverlappingEiren();
	}
}
