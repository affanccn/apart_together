// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch04/ATPowerDistributor.h"
#include "Components/TextRenderComponent.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AATPowerDistributor::AATPowerDistributor()
{
	RequiredRole = EATPlayerRole::None;

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
	StatusText->SetupAttachment(SceneRoot);
	StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 82.0f));
	StatusText->SetRelativeRotation(FRotator(0.0f, 180.0f, 0.0f));
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetVerticalAlignment(EVRTA_TextCenter);
	StatusText->SetWorldSize(18.0f);
	StatusText->SetTextRenderColor(FColor(240, 185, 70, 255));
}

void AATPowerDistributor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshDisplay(EATPowerAllocation::EirenFull);
}

void AATPowerDistributor::BeginPlay()
{
	Super::BeginPlay();

	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->OnPowerAllocationChanged.AddDynamic(this, &AATPowerDistributor::HandlePowerAllocationChanged);
		RefreshDisplay(GS->GetPowerAllocation());
	}
}

void AATPowerDistributor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
	{
		GS->OnPowerAllocationChanged.RemoveDynamic(this, &AATPowerDistributor::HandlePowerAllocationChanged);
	}
	Super::EndPlay(EndPlayReason);
}

FText AATPowerDistributor::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	if (!CanInteract_Implementation(InstigatorPawn))
	{
		return FText::GetEmpty();
	}

	const AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr;
	const EATPowerAllocation Current = GS ? GS->GetPowerAllocation() : EATPowerAllocation::EirenFull;

	return (Current == EATPowerAllocation::EirenFull)
		? FText::FromString(TEXT("Enerjiyi Kael'in Makine Dairesine Aktar [E]"))
		: FText::FromString(TEXT("Enerjiyi Eiren'in D\u0131\u015f Surlar\u0131na Aktar [E]"));
}

void AATPowerDistributor::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	const EATPowerAllocation NextAllocation = (GS->GetPowerAllocation() == EATPowerAllocation::EirenFull)
		? EATPowerAllocation::KaelFull
		: EATPowerAllocation::EirenFull;

	GS->SetPowerAllocationAuthority(NextAllocation);

	if (GS->GetChapter4Stage() == EATChapter4Stage::Intro)
	{
		GS->SetChapter4Stage(EATChapter4Stage::PowerSharing);
	}

	if (SwitchSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SwitchSound, GetActorLocation());
	}
}

void AATPowerDistributor::HandlePowerAllocationChanged(EATPowerAllocation NewAllocation)
{
	RefreshDisplay(NewAllocation);

	if (SwitchSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, SwitchSound, GetActorLocation());
	}
}

void AATPowerDistributor::RefreshDisplay(EATPowerAllocation Allocation)
{
	if (!StatusText)
	{
		return;
	}

	if (Allocation == EATPowerAllocation::EirenFull)
	{
		StatusText->SetTextRenderColor(FColor(120, 210, 255, 255));
		StatusText->SetText(FText::FromString(TEXT("GUC: EIREN HATTI\n(KAEL KARANLIKTA)")));
	}
	else if (Allocation == EATPowerAllocation::KaelFull)
	{
		StatusText->SetTextRenderColor(FColor(240, 185, 70, 255));
		StatusText->SetText(FText::FromString(TEXT("GUC: KAEL HATTI\n(DIS SUR KESIK)")));
	}
	else
	{
		StatusText->SetTextRenderColor(FColor(200, 200, 200, 255));
		StatusText->SetText(FText::FromString(TEXT("GUC: DENGELI")));
	}
}
