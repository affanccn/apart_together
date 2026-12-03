// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch02/ATCollapsibleBridge.h"
#include "Characters/ATPlayerBase.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Levels/Ch02/ATRescuePlatform.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "TimerManager.h"

AATCollapsibleBridge::AATCollapsibleBridge()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	BridgeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BridgeMesh"));
	BridgeMesh->SetupAttachment(SceneRoot);
	BridgeMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(SceneRoot);
	TriggerBox->SetBoxExtent(FVector(150.f, 160.f, 140.f));
	TriggerBox->SetRelativeLocation(FVector(0.f, 0.f, 95.f));
	TriggerBox->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	LedgeAnchorPoint = CreateDefaultSubobject<USceneComponent>(TEXT("LedgeAnchorPoint"));
	LedgeAnchorPoint->SetupAttachment(SceneRoot);
	LedgeAnchorPoint->SetRelativeLocation(FVector(-140.f, 0.f, -20.f));
}

void AATCollapsibleBridge::BeginPlay()
{
	Super::BeginPlay();

	if (BridgeMesh)
	{
		IntactRelativeLocation = BridgeMesh->GetRelativeLocation();
	}

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddDynamic(this, &AATCollapsibleBridge::OnTriggerBeginOverlap);
	}
}

void AATCollapsibleBridge::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CollapseTimerHandle);
		World->GetTimerManager().ClearTimer(LineTimer2);
		World->GetTimerManager().ClearTimer(LineTimer3);
		World->GetTimerManager().ClearTimer(LineTimer4);
		World->GetTimerManager().ClearTimer(LineTimer5);
	}
	Super::EndPlay(EndPlayReason);
}

void AATCollapsibleBridge::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATCollapsibleBridge, BridgeState);
	DOREPLIFETIME(AATCollapsibleBridge, CollapseStartServerTime);
}

void AATCollapsibleBridge::OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || BridgeState != EATBridgeState::Intact)
	{
		return;
	}

	AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(OtherActor);
	if (!PlayerCharacter || PlayerCharacter->GetPlayerRole() != EATPlayerRole::Eiren)
	{
		return;
	}

	UWorld* World = GetWorld();
	const AATGameState* GS = World ? World->GetGameState<AATGameState>() : nullptr;

	PendingVictim = PlayerCharacter;
	BridgeState = EATBridgeState::Collapsing;
	CollapseStartServerTime = GS ? GS->GetAuthoritativeServerTime() : (World ? World->GetTimeSeconds() : 0.0);
	OnRep_BridgeState();

	if (World)
	{
		World->GetTimerManager().SetTimer(
			CollapseTimerHandle,
			this,
			&AATCollapsibleBridge::FinishCollapseAuthority,
			FMath::Max(0.05f, CollapseDelaySeconds),
			false);
	}
}

void AATCollapsibleBridge::FinishCollapseAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	AATPlayerBase* Eiren = PendingVictim.Get();
	const FVector AnchorLoc = LedgeAnchorPoint ? LedgeAnchorPoint->GetComponentLocation() : GetActorLocation();
	const bool bVictimWithinCollapseZone = Eiren
		&& FVector::Dist2D(Eiren->GetActorLocation(), GetActorLocation()) <= 450.0f
		&& Eiren->GetActorLocation().Z >= GetActorLocation().Z - 150.0f;

	if (!bVictimWithinCollapseZone)
	{
		ResetBridgeAuthority();
		return;
	}

	BridgeState = EATBridgeState::Collapsed;
	OnRep_BridgeState();

	Eiren->EnterLedgeHangAuthority(AnchorLoc, LedgeStaminaSeconds);

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AATGameState* GS = World->GetGameState<AATGameState>())
	{
		GS->SetChapter2Stage(EATChapter2Stage::BridgeCollapsed);
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("EIREN")),
			FText::FromString(TEXT("B\u0131rak\u0131rsam buradan d\u00FC\u015Ferim.")),
			3.2f);
	}

	for (TActorIterator<AATRescuePlatform> It(World); It; ++It)
	{
		if (AATRescuePlatform* Platform = *It)
		{
			Platform->EvaluateRescueConditionsAuthority();
		}
	}

	World->GetTimerManager().SetTimer(LineTimer2, this, &AATCollapsibleBridge::PlayLine2, 3.4f, false);
	World->GetTimerManager().SetTimer(LineTimer3, this, &AATCollapsibleBridge::PlayLine3, 8.2f, false);
	World->GetTimerManager().SetTimer(LineTimer4, this, &AATCollapsibleBridge::PlayLine4, 11.4f, false);
	World->GetTimerManager().SetTimer(LineTimer5, this, &AATCollapsibleBridge::PlayLine5, 13.0f, false);
}

void AATCollapsibleBridge::PlayLine2()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("EIREN")),
			FText::FromString(TEXT("Kael\u2026 platformu bana g\u00F6nderme. Kendi yolunu a\u00E7. Beni beklersen ikimiz de tak\u0131l\u0131r\u0131z.")),
			4.6f);
	}
}

void AATCollapsibleBridge::PlayLine3()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("D\u00FC\u015Fmeyeceksin. Sana bir yol a\u00E7aca\u011F\u0131m.")),
			3.0f);
	}
}

void AATCollapsibleBridge::PlayLine4()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("EIREN")),
			FText::FromString(TEXT("Kael\u2014")),
			1.4f);
	}
}

void AATCollapsibleBridge::PlayLine5()
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->Multicast_BroadcastDialogue(
			FText::FromString(TEXT("KAEL")),
			FText::FromString(TEXT("Seni bir kez b\u0131rakt\u0131m. \u0130kincisi yok. \u015Eimdi bana bas\u0131n\u00E7 g\u00F6stergesini oku.")),
			5.5f);
	}
}

void AATCollapsibleBridge::ResetBridgeAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CollapseTimerHandle);
		World->GetTimerManager().ClearTimer(LineTimer2);
		World->GetTimerManager().ClearTimer(LineTimer3);
		World->GetTimerManager().ClearTimer(LineTimer4);
		World->GetTimerManager().ClearTimer(LineTimer5);
	}

	PendingVictim.Reset();
	BridgeState = EATBridgeState::Intact;
	CollapseStartServerTime = -1.0;
	OnRep_BridgeState();
}

void AATCollapsibleBridge::OnRep_BridgeState()
{
	SetActorTickEnabled(BridgeState == EATBridgeState::Collapsing);
	ApplyBridgeStateVisuals();

	if (BridgeState == EATBridgeState::Collapsing && CollapseSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, CollapseSound, GetActorLocation());
	}
}

void AATCollapsibleBridge::ApplyBridgeStateVisuals()
{
	if (!BridgeMesh)
	{
		return;
	}

	if (BridgeState == EATBridgeState::Intact)
	{
		BridgeMesh->SetRelativeLocation(IntactRelativeLocation);
		BridgeMesh->SetRelativeRotation(FRotator::ZeroRotator);
		BridgeMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		BridgeMesh->SetVisibility(true);
	}
	else if (BridgeState == EATBridgeState::Collapsed)
	{
		BridgeMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		BridgeMesh->SetVisibility(false);
	}
}

void AATCollapsibleBridge::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (BridgeState == EATBridgeState::Collapsing && BridgeMesh)
	{
		const UWorld* World = GetWorld();
		const double Now = World ? World->GetTimeSeconds() : 0.0;
		const float Shudder = static_cast<float>(FMath::Sin(Now * 55.0)) * 4.0f;
		BridgeMesh->SetRelativeRotation(FRotator(Shudder, 0.f, Shudder * 0.5f));
	}
}
