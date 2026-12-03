// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "ATDialWheel.generated.h"

class AATDialPanel;
class UMaterialInterface;
class USoundBase;

/**
 * Kael-only rotating mechanical dial wheel with industrial labels visually & verbally distinct from Eiren's wall symbols.
 */
UCLASS()
class MYPROJECT_API AATDialWheel : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATDialWheel();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Puzzle")
	EATSymbolId GetCurrentSymbol() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Puzzle")
	int32 GetWheelIndex() const { return WheelIndex; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Puzzle")
	void SetLockedAuthority(bool bNewLocked);

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Puzzle")
	void SetOwningPanel(AATDialPanel* InPanel) { OwningPanel = InPanel; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Puzzle")
	static FText GetMechanicalLabelForSymbol(EATSymbolId SymbolId);

protected:
	UFUNCTION()
	void OnRep_CurrentSymbolIndex();

	void RefreshVisualState(bool bPlayTurnSound);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	int32 WheelIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentSymbolIndex, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	int32 CurrentSymbolIndex = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	bool bIsLocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	TArray<EATSymbolId> CycleOrder;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	TArray<TObjectPtr<UMaterialInterface>> DialMaterials;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|Puzzle")
	TObjectPtr<AATDialPanel> OwningPanel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> TurnSound;

private:
	bool bBeginPlayInitialized = false;
	float TargetRollDeg = 0.0f;
	float CurrentRollDeg = 0.0f;
	float DetentPulseAlpha = 0.0f;
};
