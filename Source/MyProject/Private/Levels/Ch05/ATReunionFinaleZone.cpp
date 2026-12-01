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
#include "TimerManager.h"

AATReunionFinaleZone::AATReunionFinaleZone()
{
	PrimaryActorTick.bCanEverTick = true;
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
	}
}

void AATReunionFinaleZone::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(GateDelayTimerHandle);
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

	const bool bSoloTesting = (GS->PlayerArray.Num() <= 1);
	if ((bEirenArrived && bKaelArrived) || bSoloTesting)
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
	if (GateOpenStartServerTime >= 0.0 && GateOpenSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, GateOpenSound, GetActorLocation());
	}
}

void AATReunionFinaleZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (HasAuthority() && !bFinaleTriggered && ReunionTriggerBox)
	{
		UWorld* World = GetWorld();
		AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
		if (GS && GS->GetChapter5Stage() == EATChapter5Stage::BalanceAchieved)
		{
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

			const bool bSoloTesting = (GS->PlayerArray.Num() <= 1);
			if ((bEirenArrived && bKaelArrived) || bSoloTesting)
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
	}

	if (!MainExitGateMesh || GateOpenStartServerTime < 0.0)
	{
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
}
