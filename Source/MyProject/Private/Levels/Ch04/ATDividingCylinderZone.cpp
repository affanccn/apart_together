// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch04/ATDividingCylinderZone.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"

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
	}
}

void AATDividingCylinderZone::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATDividingCylinderZone, bIsRising);
	DOREPLIFETIME(AATDividingCylinderZone, RiseStartServerTime);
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
	if (OverlapRole != EATPlayerRole::Eiren && OverlapRole != EATPlayerRole::Kael)
	{
		return;
	}

	UWorld* World = GetWorld();
	AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;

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

void AATDividingCylinderZone::OnRep_RiseState()
{
	SetActorTickEnabled(bIsRising);

	if (bIsRising && RiseSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, RiseSound, GetActorLocation());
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

	if (RawAlpha >= 1.0)
	{
		SetActorTickEnabled(false);
	}
}
