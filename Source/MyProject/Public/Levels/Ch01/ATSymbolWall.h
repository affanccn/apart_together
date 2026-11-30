// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "ATSymbolWall.generated.h"

class UMaterialInterface;
class UStaticMeshComponent;

/**
 * Eiren-only carved symbol wall. Records archaeological descriptions into Eiren's OwnerOnly notebook
 * using deliberately different terminology from Kael's mechanical dial labels.
 */
UCLASS()
class MYPROJECT_API AATSymbolWall : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATSymbolWall();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Puzzle")
	static FATNotebookEntry MakeArchaeologicalEntryForSymbol(EATSymbolId SymbolId, int32 OrderIndex);

protected:
	void ApplySymbolMaterials();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> PlaqueMeshes;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	TArray<EATSymbolId> SymbolSequence;

	/** Materials matching SymbolSequence indices (or mapped by default symbol order). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	TArray<TObjectPtr<UMaterialInterface>> SymbolMaterials;

	bool bHasBroadcastDiscovery = false;
};
