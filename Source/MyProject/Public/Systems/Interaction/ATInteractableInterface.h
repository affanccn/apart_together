// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "ATInteractableInterface.generated.h"

class APawn;

UINTERFACE(MinimalAPI, BlueprintType)
class UATInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface for all interactive world actors in Apart Together (doors, panels, inscriptions, levers).
 */
class MYPROJECT_API IATInteractableInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ApartTogether|Interaction")
	bool CanInteract(APawn* InstigatorPawn) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ApartTogether|Interaction")
	FText GetInteractionPrompt(APawn* InstigatorPawn) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ApartTogether|Interaction")
	void Interact(APawn* InstigatorPawn);
};
