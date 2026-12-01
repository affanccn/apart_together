// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "Core/ATTypes.h"
#include "ATPowerDistributor.generated.h"

class USoundBase;
class UTextRenderComponent;

/**
 * Shared power-line toggle console in Chapter 4 ("Ayiran Makine").
 * Transfers the single steam/energy feed between Eiren's Outer Ramparts and Kael's Machine Room.
 */
UCLASS()
class MYPROJECT_API AATPowerDistributor : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATPowerDistributor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

protected:
	UFUNCTION()
	void HandlePowerAllocationChanged(EATPowerAllocation NewAllocation);

	void RefreshDisplay(EATPowerAllocation Allocation);
	void TryBindGameState();

	bool bBoundToGameState = false;
	FTimerHandle BindRetryTimerHandle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UTextRenderComponent> StatusText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> SwitchSound;
};
