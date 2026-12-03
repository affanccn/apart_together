// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch03/ATMazeMapConsole.h"
#include "Characters/ATPlayerBase.h"
#include "Components/TextRenderComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"

AATMazeMapConsole::AATMazeMapConsole()
{
	RequiredRole = EATPlayerRole::Kael;

	MapStatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("MapStatusText"));
	MapStatusText->SetupAttachment(SceneRoot);
	MapStatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 85.0f));
	MapStatusText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	MapStatusText->SetHorizontalAlignment(EHTA_Center);
	MapStatusText->SetVerticalAlignment(EVRTA_TextCenter);
	MapStatusText->SetWorldSize(18.0f);
	MapStatusText->SetTextRenderColor(FColor(240, 185, 70, 255));
}

void AATMazeMapConsole::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshMapDisplay();
}

void AATMazeMapConsole::BeginPlay()
{
	Super::BeginPlay();
	RefreshMapDisplay();
}

void AATMazeMapConsole::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATMazeMapConsole, bMapShutDown);
}

bool AATMazeMapConsole::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (!Super::CanInteract_Implementation(InstigatorPawn))
	{
		return false;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	return PlayerCharacter && PlayerCharacter->CanOperateMechanicalPanels();
}

FText AATMazeMapConsole::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	return bMapShutDown
		? FText::FromString(TEXT("Mekanik Haritay\u0131 A\u00E7 [E]"))
		: FText::FromString(TEXT("Mekanik Haritay\u0131 Kapat [E]"));
}

void AATMazeMapConsole::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	bMapShutDown = !bMapShutDown;
	OnRep_MapShutDown();

	if (bMapShutDown && !bHasPlayedTrustDialogue)
	{
		bHasPlayedTrustDialogue = true;
		if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
		{
			if (GS->GetChapter3Stage() == EATChapter3Stage::Intro)
			{
				GS->SetChapter3Stage(EATChapter3Stage::MazeNavigation);
			}
			GS->Multicast_BroadcastDialogue(
				FText::FromString(TEXT("KAEL")),
				FText::FromString(TEXT("\u2026Tamam. Sana g\u00FCveniyorum. Haritay\u0131 kapat\u0131yorum.")),
				5.0f);
		}
	}
}

void AATMazeMapConsole::OnRep_MapShutDown()
{
	RefreshMapDisplay();

	if (SwitchSound)
	{
		UATAudioSubsystem::PlayWorldSFX(this, SwitchSound, GetActorLocation());
	}
}

void AATMazeMapConsole::RefreshMapDisplay()
{
	if (!MapStatusText)
	{
		return;
	}

	if (bMapShutDown)
	{
		MapStatusText->SetTextRenderColor(FColor(120, 220, 150, 255));
		MapStatusText->SetText(FText::FromString(ShutdownReadout));
	}
	else
	{
		MapStatusText->SetTextRenderColor(FColor(240, 185, 70, 255));
		MapStatusText->SetText(FText::FromString(CorruptedMapReadout));
	}
}
