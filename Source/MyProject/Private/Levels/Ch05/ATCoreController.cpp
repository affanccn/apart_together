// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch05/ATCoreController.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch05/ATCoreMechanismRing.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATCoreController::AATCoreController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(false);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	CentralGlassCeiling = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CentralGlassCeiling"));
	CentralGlassCeiling->SetupAttachment(SceneRoot);
	CentralGlassCeiling->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	SecretBayDoor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SecretBayDoor"));
	SecretBayDoor->SetupAttachment(SceneRoot);
	SecretBayDoor->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	SecretBayDoor->SetRelativeLocation(FVector(0.0f, 380.0f, 140.0f));

	CoreLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("CoreLight"));
	CoreLight->SetupAttachment(SceneRoot);
	CoreLight->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	CoreLight->AttenuationRadius = 1100.0f;
	CoreLight->Intensity = 36.0f;
	CoreLight->CastShadows = false;
	CoreLight->SetLightColor(FLinearColor(0.55f, 0.85f, 1.0f));
}

void AATCoreController::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (CentralGlassCeiling && GlassRiseStartServerTime < 0.0)
	{
		FVector Loc = CentralGlassCeiling->GetRelativeLocation();
		Loc.Z = StartGlassZ;
		CentralGlassCeiling->SetRelativeLocation(Loc);
	}

	if (SecretBayDoor && SecretBayOpenServerTime < 0.0)
	{
		FVector Loc = SecretBayDoor->GetRelativeLocation();
		Loc.Z = StartBayZ;
		SecretBayDoor->SetRelativeLocation(Loc);
	}
}

void AATCoreController::BeginPlay()
{
	Super::BeginPlay();
	CachedDoorInitialLocations.Reset();
	for (const AActor* DoorActor : DoorsToOpenOnBalance)
	{
		CachedDoorInitialLocations.Add(DoorActor ? DoorActor->GetActorLocation() : FVector::ZeroVector);
	}
	TryBindGameState();
}

void AATCoreController::TryBindGameState()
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
			GS->OnChapter5StageChanged.AddDynamic(this, &AATCoreController::HandleChapter5StageChanged);
		}
		HandleChapter5StageChanged(GS->GetChapter5Stage());
	}
	else
	{
		ApplyStageVisuals(EATChapter5Stage::Intro);
		World->GetTimerManager().SetTimer(BindRetryTimerHandle, this, &AATCoreController::TryBindGameState, 0.2f, false);
	}
}

void AATCoreController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(BindRetryTimerHandle);
		if (bBoundToGameState)
		{
			if (AATGameState* GS = World->GetGameState<AATGameState>())
			{
				GS->OnChapter5StageChanged.RemoveDynamic(this, &AATCoreController::HandleChapter5StageChanged);
			}
			bBoundToGameState = false;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AATCoreController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATCoreController, SecretBayOpenServerTime);
	DOREPLIFETIME(AATCoreController, GlassRiseStartServerTime);
}

void AATCoreController::NotifyMechanismUpdatedAuthority()
{
	if (!HasAuthority() || bSecretBayUnlocked)
	{
		return;
	}

	bool bAnyValid = false;
	for (const AATCoreMechanismRing* Ring : LinkedMechanisms)
	{
		if (!Ring)
		{
			continue;
		}
		bAnyValid = true;
		if (!Ring->IsAligned())
		{
			return;
		}
	}

	if (!bAnyValid)
	{
		return;
	}

	bSecretBayUnlocked = true;
	for (AATCoreMechanismRing* Ring : LinkedMechanisms)
	{
		if (Ring)
		{
			Ring->SetLockedAuthority(true);
		}
	}
	UWorld* World = GetWorld();
	AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	SecretBayOpenServerTime = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
	OnRep_BayOpenTime();

	if (GS)
	{
		const EATChapter5Stage CurrentStage = GS->GetChapter5Stage();
		if (CurrentStage == EATChapter5Stage::Intro || CurrentStage == EATChapter5Stage::CoreAlignment)
		{
			GS->SetChapter5Stage(EATChapter5Stage::SecretBayOpen);
		}
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("\u00c7EK\u0130RDEK (KONSOL UYARISI)")),
			FText::FromString(TEXT("\"\u00dcst kap\u0131y\u0131 a\u00e7mak i\u00e7in alt mekanizma feda edilmeli.\" // \"Alt kap\u0131y\u0131 a\u00e7mak i\u00e7in \u00fcst seviye kilitlenmeli.\" (Yan bak\u0131m b\u00f6lmesi a\u00e7\u0131ld\u0131.)")),
			7.5f);
	}
}

void AATCoreController::HandleChapter5StageChanged(EATChapter5Stage NewStage)
{
	ApplyStageVisuals(NewStage);

	if (HasAuthority() && (NewStage == EATChapter5Stage::BalanceAchieved || NewStage == EATChapter5Stage::ReunionFinale))
	{
		if (GlassRiseStartServerTime < 0.0)
		{
			const UWorld* World = GetWorld();
			const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
			GlassRiseStartServerTime = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
			OnRep_GlassRiseTime();
		}
	}
}

void AATCoreController::ApplyStageVisuals(EATChapter5Stage Stage)
{
	if (CoreLight)
	{
		if (Stage == EATChapter5Stage::BalanceAchieved || Stage == EATChapter5Stage::ReunionFinale)
		{
			CoreLight->SetLightColor(FLinearColor(1.0f, 0.84f, 0.45f));
			CoreLight->SetIntensity(55.0f);
		}
		else if (Stage == EATChapter5Stage::FinalDecision)
		{
			CoreLight->SetLightColor(FLinearColor(1.0f, 0.38f, 0.2f));
			CoreLight->SetIntensity(45.0f);
		}
		else if (Stage == EATChapter5Stage::BadEndingLocked)
		{
			CoreLight->SetLightColor(FLinearColor(0.35f, 0.1f, 0.1f));
			CoreLight->SetIntensity(12.0f);
		}
		else
		{
			CoreLight->SetLightColor(FLinearColor(0.55f, 0.85f, 1.0f));
			CoreLight->SetIntensity(36.0f);
		}
	}

	const bool bDoorsOpen = (Stage == EATChapter5Stage::BalanceAchieved || Stage == EATChapter5Stage::ReunionFinale);
	for (int32 i = 0; i < DoorsToOpenOnBalance.Num(); ++i)
	{
		AActor* DoorActor = DoorsToOpenOnBalance[i];
		if (!DoorActor)
		{
			continue;
		}
		if (!bDoorsOpen)
		{
			DoorActor->SetActorEnableCollision(true);
			DoorActor->SetActorHiddenInGame(false);
			if (CachedDoorInitialLocations.IsValidIndex(i))
			{
				DoorActor->SetActorLocation(CachedDoorInitialLocations[i]);
			}
		}
		else if (GlassRiseStartServerTime < 0.0)
		{
			DoorActor->SetActorEnableCollision(false);
			DoorActor->SetActorHiddenInGame(true);
		}
	}
}

void AATCoreController::OnRep_BayOpenTime()
{
	if (SecretBayOpenServerTime >= 0.0)
	{
		SetActorTickEnabled(true);
		if (MechanismUnlockSound)
		{
			UATAudioSubsystem::PlayWorldSFX(this, MechanismUnlockSound, GetActorLocation());
		}
	}
}

void AATCoreController::OnRep_GlassRiseTime()
{
	if (GlassRiseStartServerTime >= 0.0)
	{
		SetActorTickEnabled(true);
		if (MechanismUnlockSound)
		{
			UATAudioSubsystem::PlayWorldSFX(this, MechanismUnlockSound, GetActorLocation());
		}
	}
}

void AATCoreController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);

	bool bStillAnimating = false;

	if (SecretBayDoor && SecretBayOpenServerTime >= 0.0)
	{
		const float SafeDur = FMath::Max(0.2f, BayOpenDuration);
		const double RawAlpha = FMath::Clamp((Now - SecretBayOpenServerTime) / static_cast<double>(SafeDur), 0.0, 1.0);
		const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, static_cast<float>(RawAlpha), 2.0f);

		FVector Loc = SecretBayDoor->GetRelativeLocation();
		Loc.Z = FMath::Lerp(StartBayZ, EndBayZ, SmoothAlpha);
		SecretBayDoor->SetRelativeLocation(Loc);
		if (RawAlpha < 1.0)
		{
			bStillAnimating = true;
		}
	}

	if (CentralGlassCeiling && GlassRiseStartServerTime >= 0.0)
	{
		const float SafeDur = FMath::Max(0.2f, GlassRiseDuration);
		const double RawAlpha = FMath::Clamp((Now - GlassRiseStartServerTime) / static_cast<double>(SafeDur), 0.0, 1.0);
		const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, static_cast<float>(RawAlpha), 2.0f);

		FVector Loc = CentralGlassCeiling->GetRelativeLocation();
		Loc.Z = FMath::Lerp(StartGlassZ, EndGlassZ, SmoothAlpha);
		CentralGlassCeiling->SetRelativeLocation(Loc);

		for (int32 i = 0; i < DoorsToOpenOnBalance.Num(); ++i)
		{
			AActor* DoorActor = DoorsToOpenOnBalance[i];
			if (DoorActor && CachedDoorInitialLocations.IsValidIndex(i))
			{
				FVector DoorLoc = CachedDoorInitialLocations[i];
				DoorLoc.Z += SmoothAlpha * 360.0f;
				DoorActor->SetActorLocation(DoorLoc);
				if (RawAlpha >= 0.45)
				{
					DoorActor->SetActorEnableCollision(false);
				}
				if (RawAlpha >= 1.0)
				{
					DoorActor->SetActorHiddenInGame(true);
				}
			}
		}

		if (RawAlpha < 1.0)
		{
			bStillAnimating = true;
		}
	}

	if (!bStillAnimating)
	{
		SetActorTickEnabled(false);
	}
}
