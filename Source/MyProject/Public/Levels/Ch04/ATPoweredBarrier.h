// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "ATPoweredBarrier.generated.h"

class UPointLightComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * Bridge, gate, or room power circuit in Chapter 4 that responds deterministically
 * to the authoritative shared PowerAllocation state on AATGameState.
 */
UCLASS()
class MYPROJECT_API AATPoweredBarrier : public AActor
{
	GENERATED_BODY()

public:
	AATPoweredBarrier();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

protected:
	UFUNCTION()
	void HandlePowerAllocationChanged(EATPowerAllocation NewAllocation);

	void ApplyPowerState(EATPowerAllocation Allocation, bool bPlayAudio);
	void TryBindGameState();

	bool bBoundToGameState = false;
	bool bWasBlocking = false;
	bool bBeginPlayInitialized = false;
	float BarrierActiveAlpha = 1.0f;
	float TargetBarrierAlpha = 1.0f;
	FVector BarrierRestRelLoc = FVector::ZeroVector;
	FTimerHandle BindRetryTimerHandle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> BarrierMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UPointLightComponent> PoweredLight;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	EATPowerAllocation ActiveAllocation = EATPowerAllocation::EirenFull;

	/** True = bridge extends (solid+visible) when powered; False = gate opens (NoCollision+hidden) when powered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	bool bSolidWhenPowered = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	float PoweredLightIntensity = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	float UnpoweredLightIntensity = 40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> PowerStateSound;
};
