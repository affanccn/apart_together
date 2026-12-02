// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATRailCabin.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

AATRailCabin::AATRailCabin()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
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

void AATRailCabin::OnRep_MovementState()
{
	SetActorTickEnabled(bIsMoving && !bReachedDestination);

	if (bIsMoving && CabinMoveSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, CabinMoveSound, GetActorLocation());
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

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : MoveStartServerTime);

	const float SafeDuration = FMath::Max(0.1f, TravelDuration);
	const double RawAlpha = FMath::Clamp((Now - MoveStartServerTime) / static_cast<double>(SafeDuration), 0.0, 1.0);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, static_cast<float>(RawAlpha), 2.0f);

	const FVector DesiredLocation = StartLocation + MoveDirection.GetSafeNormal() * TravelDistance * SmoothAlpha;
	SetActorLocation(DesiredLocation, false);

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
					FMath::Max(1.0f, AutoTravelDelaySeconds),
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
					FMath::Max(1.0f, AutoTravelDelaySeconds),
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
					FMath::Max(1.0f, AutoTravelDelaySeconds),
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
					FMath::Max(1.0f, AutoTravelDelaySeconds),
					false);
			}
		}
	}
}
