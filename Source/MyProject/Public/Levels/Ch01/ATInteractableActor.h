// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "Systems/Interaction/ATInteractableInterface.h"
#include "ATInteractableActor.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 * Base replicated world actor implementing IATInteractableInterface for Chapter 1 interactables.
 */
UCLASS()
class MYPROJECT_API AATInteractableActor : public AActor, public IATInteractableInterface
{
	GENERATED_BODY()

public:
	AATInteractableActor();

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Interaction")
	UStaticMeshComponent* GetMeshComponent() const { return MeshComponent; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Interaction")
	EATPlayerRole GetRequiredRole() const { return RequiredRole; }

protected:
	bool IsPawnRoleAuthorized(APawn* InstigatorPawn) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Interaction")
	EATPlayerRole RequiredRole = EATPlayerRole::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Interaction")
	FText DefaultPromptText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Interaction")
	bool bInteractionEnabled = true;
};
