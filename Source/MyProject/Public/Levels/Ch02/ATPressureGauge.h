// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "ATPressureGauge.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Large upper-floor pressure gauge + rail lock readout visible to Eiren so she can guide Kael over the walkie.
 */
UCLASS()
class MYPROJECT_API AATPressureGauge : public AActor
{
	GENERATED_BODY()

public:
	AATPressureGauge();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|GearHall")
	void UpdatePressureAuthority(int32 NewPressure);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|GearHall")
	void UpdateLockDirectionAuthority(int32 SlotIndex, EATLockDirection NewDirection);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|GearHall")
	int32 GetCurrentPressureLevel() const { return CurrentPressureLevel; }

protected:
	UFUNCTION()
	void OnRep_GaugeState();

	void RefreshGaugeDisplay();
	static FString LockDirToAscii(EATLockDirection Dir);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> FaceMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> NeedleMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UTextRenderComponent> ReadoutText;

	UPROPERTY(ReplicatedUsing = OnRep_GaugeState, EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	int32 CurrentPressureLevel = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	int32 TargetPressureLevel = 2;

	UPROPERTY(ReplicatedUsing = OnRep_GaugeState, EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TArray<EATLockDirection> CurrentLockDirections;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TArray<EATLockDirection> RequiredLockDirections;

private:
	bool bBeginPlayInitialized = false;
	float CurrentNeedleRoll = -60.0f;
	float TargetNeedleRoll = -60.0f;
};
