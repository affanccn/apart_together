// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch04/ATDividingCylinderZone.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

AATDividingCylinderZone::AATDividingCylinderZone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(false);

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(220.0f, 220.0f, 160.0f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	CylinderMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CylinderMesh"));
	CylinderMesh->SetupAttachment(SceneRoot);
	CylinderMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -420.0f));
	CylinderMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

void AATDividingCylinderZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (CylinderMesh && !bIsRising)
	{
		CylinderMesh->SetRelativeLocation(FVector(0.0f, 0.0f, StartRelativeZ));
	}
}

void AATDividingCylinderZone::BeginPlay()
{
	Super::BeginPlay();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AATDividingCylinderZone::OnTriggerBeginOverlap);
		TriggerBox->OnComponentEndOverlap.AddDynamic(this, &AATDividingCylinderZone::OnTriggerEndOverlap);
	}
}

void AATDividingCylinderZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATDividingCylinderZone, bIsRising);
	DOREPLIFETIME(AATDividingCylinderZone, RiseStartServerTime);
}

void AATDividingCylinderZone::OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!HasAuthority() || bIsRising)
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	const EATPlayerRole OverlapRole = PlayerCharacter ? PlayerCharacter->GetPlayerRole() : EATPlayerRole::None;
	if (OverlapRole == EATPlayerRole::Eiren)
	{
		bEirenInZone = false;
	}
	else if (OverlapRole == EATPlayerRole::Kael)
	{
		bKaelInZone = false;
	}
}

void AATDividingCylinderZone::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || bIsRising)
	{
		return;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	const EATPlayerRole OverlapRole = PlayerCharacter ? PlayerCharacter->GetPlayerRole() : EATPlayerRole::None;
	if (OverlapRole == EATPlayerRole::Eiren)
	{
		bEirenInZone = true;
	}
	else if (OverlapRole == EATPlayerRole::Kael)
	{
		bKaelInZone = true;
	}
	else
	{
		return;
	}

	UWorld* World = GetWorld();
	AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	bool bReadyToRise = bEirenInZone && bKaelInZone;
#if !UE_BUILD_SHIPPING
	if (!bReadyToRise && (!GS || GS->PlayerArray.Num() <= 1))
	{
		bReadyToRise = true;
	}
#endif

	if (!bReadyToRise)
	{
		return;
	}

	PushPlayersClearOfCylinderAuthority();

	bIsRising = true;
	RiseStartServerTime = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
	OnRep_RiseState();

	if (GS)
	{
		GS->SetChapter4Stage(EATChapter4Stage::FinalSeparation);
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("Neredeyse bulu\u015fuyorduk! Dev bir silindir aram\u0131za y\u00fckseldi \u2014 ayr\u0131 t\u00fcnellere y\u00f6neliyoruz!")),
			5.5f);
	}
}

void AATDividingCylinderZone::PushPlayersClearOfCylinderAuthority()
{
	UWorld* World = GetWorld();
	if (!HasAuthority() || !World)
	{
		return;
	}

	const FVector CenterLoc = GetActorLocation();
	float CylinderRadius = 110.0f;
	if (CylinderMesh)
	{
		const FBoxSphereBounds Bounds = CylinderMesh->Bounds;
		CylinderRadius = FMath::Max(CylinderRadius, FMath::Max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y));
	}
	const float SafeRadius = FMath::Max(165.0f, CylinderRadius + 60.0f);

	for (TActorIterator<AATPlayerBase> It(World); It; ++It)
	{
		AATPlayerBase* Player = *It;
		if (!Player)
		{
			continue;
		}

		const FVector PlayerLoc = Player->GetActorLocation();
		const float Dist2D = FVector::Dist2D(PlayerLoc, CenterLoc);
		if (Dist2D < SafeRadius)
		{
			// Eiren exits toward +Y tunnel, Kael toward -Y tunnel in Lvl_Ch04_DividingMachine.
			const float SideSign = (Player->GetPlayerRole() == EATPlayerRole::Kael) ? -1.0f : 1.0f;
			FVector SafeLoc(PlayerLoc.X, CenterLoc.Y + SideSign * SafeRadius, PlayerLoc.Z + 12.0f);
			if (FMath::Abs(PlayerLoc.X - CenterLoc.X) < SafeRadius * 0.5f && FMath::Abs(PlayerLoc.Y - CenterLoc.Y) < 40.0f)
			{
				SafeLoc.X = CenterLoc.X;
			}
			Player->TeleportTo(SafeLoc, Player->GetActorRotation(), false, true);
		}
	}
}

void AATDividingCylinderZone::OnRep_RiseState()
{
	SetActorTickEnabled(bIsRising);

	if (bIsRising && RiseSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, RiseSound, GetActorLocation());
	}
}

void AATDividingCylinderZone::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsRising || RiseStartServerTime < 0.0 || !CylinderMesh)
	{
		SetActorTickEnabled(false);
		return;
	}

	const UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;
	const double Now = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : RiseStartServerTime);

	const float SafeDur = FMath::Max(0.2f, RiseDuration);
	const double RawAlpha = FMath::Clamp((Now - RiseStartServerTime) / static_cast<double>(SafeDur), 0.0, 1.0);
	const float SmoothAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, static_cast<float>(RawAlpha), 2.0f);

	const float NewZ = FMath::Lerp(StartRelativeZ, EndRelativeZ, SmoothAlpha);
	CylinderMesh->SetRelativeLocation(FVector(0.0f, 0.0f, NewZ));

	if (HasAuthority() && RawAlpha < 0.5)
	{
		PushPlayersClearOfCylinderAuthority();
	}

	if (RawAlpha >= 1.0)
	{
		SetActorTickEnabled(false);
	}
}
