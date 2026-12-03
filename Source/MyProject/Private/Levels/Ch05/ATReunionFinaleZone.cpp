// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch05/ATReunionFinaleZone.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATReunionFinaleZone::AATReunionFinaleZone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(false);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	ReunionTriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ReunionTriggerBox"));
	ReunionTriggerBox->SetupAttachment(SceneRoot);
	ReunionTriggerBox->SetBoxExtent(FVector(260.0f, 260.0f, 180.0f));
	ReunionTriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	MainExitGateMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MainExitGateMesh"));
	MainExitGateMesh->SetupAttachment(SceneRoot);
	MainExitGateMesh->SetRelativeLocation(FVector(520.0f, 0.0f, 180.0f));
	MainExitGateMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AATReunionFinaleZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (MainExitGateMesh && GateOpenStartServerTime < 0.0)
	{
		FVector Loc = MainExitGateMesh->GetRelativeLocation();
		Loc.Z = StartGateRelativeZ;
		MainExitGateMesh->SetRelativeLocation(Loc);
	}
}

void AATReunionFinaleZone::BeginPlay()
{
	Super::BeginPlay();

	if (ReunionTriggerBox)
	{
		ReunionTriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AATReunionFinaleZone::OnReunionBeginOverlap);
		ReunionTriggerBox->OnComponentEndOverlap.AddDynamic(this, &AATReunionFinaleZone::OnReunionEndOverlap);
	}

	TryBindGameState();
}

void AATReunionFinaleZone::TryBindGameState()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AATGameState* GS = World->GetGameState<AATGameState>())
	{
		if (!bBoundToGameState)
		{
			bBoundToGameState = true;
			GS->OnChapter5StageChanged.AddDynamic(this, &AATReunionFinaleZone::HandleChapter5StageChanged);
		}
		HandleChapter5StageChanged(GS->GetChapter5Stage());
	}
	else
	{
		World->GetTimerManager().SetTimer(BindRetryTimerHandle, this, &AATReunionFinaleZone::TryBindGameState, 0.2f, false);
	}
}

void AATReunionFinaleZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BindRetryTimerHandle);
		World->GetTimerManager().ClearTimer(GateDelayTimerHandle);
		if (bBoundToGameState)
		{
			if (AATGameState* GS = World->GetGameState<AATGameState>())
			{
				GS->OnChapter5StageChanged.RemoveDynamic(this, &AATReunionFinaleZone::HandleChapter5StageChanged);
			}
			bBoundToGameState = false;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AATReunionFinaleZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATReunionFinaleZone, GateOpenStartServerTime);
}

void AATReunionFinaleZone::OnReunionBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || bFinaleTriggered)
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (!PlayerCharacter)
	{
		return;
	}

	UWorld* World = GetWorld();
	AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	if (!GS || GS->GetChapter5Stage() != EATChapter5Stage::BalanceAchieved)
	{
		return;
	}

	const EATPlayerRole OverlapRole = PlayerCharacter->GetPlayerRole();
	if (OverlapRole == EATPlayerRole::Eiren)
	{
		bEirenArrived = true;
	}
	else if (OverlapRole == EATPlayerRole::Kael)
	{
		bKaelArrived = true;
	}

#if !UE_BUILD_SHIPPING
	const bool bSoloTesting = (GS->PlayerArray.Num() <= 1);
#else
	const bool bSoloTesting = false;
#endif
	if ((bEirenArrived && bKaelArrived) || (bSoloTesting && (bEirenArrived || bKaelArrived)))
	{
		bFinaleTriggered = true;
		GS->TriggerReunionFinaleSequenceAuthority();

		if (World)
		{
			World->GetTimerManager().SetTimer(
				GateDelayTimerHandle,
				this,
				&AATReunionFinaleZone::StartGateOpeningAuthority,
				14.5f,
				false);
		}
	}
}

void AATReunionFinaleZone::OnReunionEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!HasAuthority() || bFinaleTriggered)
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (!PlayerCharacter)
	{
		return;
	}

	const EATPlayerRole OverlapRole = PlayerCharacter->GetPlayerRole();
	if (OverlapRole == EATPlayerRole::Eiren)
	{
		bEirenArrived = false;
	}
	else if (OverlapRole == EATPlayerRole::Kael)
	{
		bKaelArrived = false;
	}
}

void AATReunionFinaleZone::HandleChapter5StageChanged(EATChapter5Stage NewStage)
{
	if (HasAuthority() && NewStage == EATChapter5Stage::BalanceAchieved && !bFinaleTriggered)
	{
		CheckOverlappingPlayersForFinaleAuthority();
	}
}

void AATReunionFinaleZone::CheckOverlappingPlayersForFinaleAuthority()
{
	if (!HasAuthority() || bFinaleTriggered || !ReunionTriggerBox)
	{
		return;
	}

	UWorld* World = GetWorld();
	AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	if (!GS || GS->GetChapter5Stage() != EATChapter5Stage::BalanceAchieved)
	{
		return;
	}

	bEirenArrived = false;
	bKaelArrived = false;

	TArray<AActor*> OverlappingPlayers;
	ReunionTriggerBox->GetOverlappingActors(OverlappingPlayers, AATPlayerBase::StaticClass());
	for (AActor* Actor : OverlappingPlayers)
	{
		const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(Actor);
		if (!PlayerCharacter)
		{
			continue;
		}

		const EATPlayerRole OverlapRole = PlayerCharacter->GetPlayerRole();
		if (OverlapRole == EATPlayerRole::Eiren)
		{
			bEirenArrived = true;
		}
		else if (OverlapRole == EATPlayerRole::Kael)
		{
			bKaelArrived = true;
		}
	}

#if !UE_BUILD_SHIPPING
	const bool bSoloTesting = (GS->PlayerArray.Num() <= 1);
#else
	const bool bSoloTesting = false;
#endif
	if ((bEirenArrived && bKaelArrived) || (bSoloTesting && (bEirenArrived || bKaelArrived)))
	{
		bFinaleTriggered = true;
		GS->TriggerReunionFinaleSequenceAuthority();

		if (World)
		{
			World->GetTimerManager().SetTimer(
				GateDelayTimerHandle,
				this,
				&AATReunionFinaleZone::StartGateOpeningAuthority,
				14.5f,
				false);
		}
	}
}

void AATReunionFinaleZone::StartGateOpeningAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	GateOpenStartServerTime = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
	OnRep_GateOpenStart();
}

void AATReunionFinaleZone::OnRep_GateOpenStart()
{
	SetActorTickEnabled(GateOpenStartServerTime >= 0.0);

	if (GateOpenStartServerTime >= 0.0 && GateOpenSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, GateOpenSound, GetActorLocation());
	}
}

void AATReunionFinaleZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!MainExitGateMesh || GateOpenStartServerTime < 0.0)
	{
		SetActorTickEnabled(false);
		return;
	}

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : GateOpenStartServerTime);

	const float SafeDur = FMath::Max(0.2f, GateOpenDuration);
	const double RawAlpha = FMath::Clamp((Now - GateOpenStartServerTime) / static_cast<double>(SafeDur), 0.0, 1.0);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, static_cast<float>(RawAlpha), 2.0f);

	FVector Loc = MainExitGateMesh->GetRelativeLocation();
	Loc.Z = FMath::Lerp(StartGateRelativeZ, EndGateRelativeZ, SmoothAlpha);
	MainExitGateMesh->SetRelativeLocation(Loc);

	if (RawAlpha >= 1.0)
	{
		SetActorTickEnabled(false);
	}
}
