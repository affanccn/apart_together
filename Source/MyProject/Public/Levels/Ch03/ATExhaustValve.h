// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "ATExhaustValve.generated.h"

class AATSteamTrapRoom;
class USoundBase;
class UStaticMeshComponent;

/**
 * Kael-only exhaust valve that vents and disarms a trapped Chapter 3 steam chamber
 * when the matching ChamberCode valve is turned.
 */
UCLASS()
class MYPROJECT_API AATExhaustValve : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATExhaustValve();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

protected:
	UFUNCTION()
	void OnRep_TurnCount();

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayWrongValveSound();

	void RefreshValveVisual(bool bPlaySound);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> WheelMesh;

	UPROPERTY(ReplicatedUsing = OnRep_TurnCount, BlueprintReadOnly, Category = "ApartTogether|Labyrinth")
	int32 TurnCount = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	FName ChamberCode = FName("B-2");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	bool bIsCorrectValve = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	TObjectPtr<AATSteamTrapRoom> TargetTrapRoom;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> ValveTurnSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> WrongValveSound;

private:
	bool bBeginPlayInitialized = false;
	float CurrentWheelYaw = 0.0f;
	float TargetWheelYaw = 0.0f;
};
