// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch01/ATInteractableActor.h"
#include "Characters/ATPlayerBase.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"

AATInteractableActor::AATInteractableActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(SceneRoot);
	MeshComponent->SetCollisionProfileName(TEXT("BlockAllDynamic"));
}

bool AATInteractableActor::IsPawnRoleAuthorized(APawn* InstigatorPawn) const
{
	if (!bInteractionEnabled || !InstigatorPawn)
	{
		return false;
	}

	if (RequiredRole == EATPlayerRole::None)
	{
		return true;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	return PlayerCharacter && PlayerCharacter->GetPlayerRole() == RequiredRole;
}

bool AATInteractableActor::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	return IsPawnRoleAuthorized(InstigatorPawn);
}

FText AATInteractableActor::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	return CanInteract_Implementation(InstigatorPawn) ? DefaultPromptText : FText::GetEmpty();
}

void AATInteractableActor::Interact_Implementation(APawn* InstigatorPawn)
{
	// Base implementation intentionally left empty for specialized subclasses or thin Blueprints.
}
