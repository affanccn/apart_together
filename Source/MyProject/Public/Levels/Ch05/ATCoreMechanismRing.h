// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "ATCoreMechanismRing.generated.h"

class AATCoreController;
class USoundBase;
class UTextRenderComponent;

/**
 * Circular energy ring (Eiren upper ring room) or lock piston (Kael lower core room)
 * aligned in Chapter 5 Phase 1 to open the Master Couple's hidden maintenance bay.
 */
UCLASS()
class MYPROJECT_API AATCoreMechanismRing : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATCoreMechanismRing();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Ch05")
	bool IsAligned() const { return CurrentStepIndex == TargetStepIndex; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch05")
	void SetLockedAuthority(bool bNewLocked);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Ch05")
	bool IsLocked() const { return bIsLocked; }

protected:
	UFUNCTION()
	void OnRep_StepIndex();

	UFUNCTION()
	void OnRep_IsLocked();

	void RefreshDisplay();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UTextRenderComponent> StatusText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	FString MechanismLabelASCII = TEXT("HALKA");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	bool bIsPistonMode = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	int32 StepCount = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	int32 TargetStepIndex = 2;

	UPROPERTY(ReplicatedUsing = OnRep_StepIndex, EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	int32 CurrentStepIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_IsLocked, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	bool bIsLocked = false;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	TObjectPtr<AATCoreController> CoreController;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> ActivateSound;

private:
	float BaseMeshZ = 0.0f;
};
