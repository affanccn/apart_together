// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "ATSteamValve.generated.h"

class AATPressureGauge;
class AATRescuePlatform;
class AATRotatingGear;
class USoundBase;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EATValveMode : uint8
{
	GearSpeedControl UMETA(DisplayName = "Gear Speed Control"),
	RescueLockControl UMETA(DisplayName = "Rescue Lock Control")
};

/**
 * Kael-only mechanical valve controlling either giant gear speed/pressure or rail lock alignment.
 */
UCLASS()
class MYPROJECT_API AATSteamValve : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATSteamValve();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|GearHall")
	int32 GetCurrentPressureLevel() const { return CurrentStepIndex; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|GearHall")
	EATLockDirection GetCurrentLockDirection() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|GearHall")
	static FText GetLockDirectionLabel(EATLockDirection Direction);

	EATValveMode GetValveMode() const { return ValveMode; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|GearHall")
	void ResetValveAuthority();

protected:
	UFUNCTION()
	void OnRep_CurrentStepIndex();

	void RefreshValveVisual(bool bPlaySound);
	void ApplyEffectAuthority();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> WheelMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	EATValveMode ValveMode = EATValveMode::GearSpeedControl;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	int32 ValveIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentStepIndex, EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	int32 CurrentStepIndex = 0;

	int32 InitialStepIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TArray<float> SpeedStepsDegPerSec;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TArray<TObjectPtr<AATRotatingGear>> ControlledGears;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TObjectPtr<AATPressureGauge> LinkedGauge;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TObjectPtr<AATRescuePlatform> LinkedRescuePlatform;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> ValveTurnSound;

private:
	bool bBeginPlayInitialized = false;
	float CurrentWheelYaw = 0.0f;
	float TargetWheelYaw = 0.0f;
};
