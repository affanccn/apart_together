// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "ATRescuePlatform.generated.h"

class AATPressureGauge;
class AATSteamValve;
class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;
struct FHitResult;

/**
 * Rail rescue platform slid beneath Eiren's ledge-hang once Kael aligns pressure & rail lock valves.
 * Uses server-time + speed replication (SetReplicateMovement(false)) for zero-jitter motion.
 */
UCLASS()
class MYPROJECT_API AATRescuePlatform : public AActor
{
	GENERATED_BODY()

public:
	AATRescuePlatform();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|GearHall")
	void EvaluateRescueConditionsAuthority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|GearHall")
	void ResetRescuePlatformAuthority();

	UFUNCTION(BlueprintPure, Category = "ApartTogether|GearHall")
	bool IsRescueCompleted() const { return bRescueCompleted; }

protected:
	UFUNCTION()
	void TryCompleteRescueForOverlappingEiren();

	UFUNCTION()
	void OnLandingZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnRep_PlatformMovement();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> PlatformMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> LandingZone;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TArray<TObjectPtr<AATSteamValve>> LockValves;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TArray<EATLockDirection> RequiredLockDirections;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TObjectPtr<AATSteamValve> PressureValve;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	int32 RequiredPressureLevel = 2;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	TObjectPtr<AATPressureGauge> LinkedGauge;

	UPROPERTY(ReplicatedUsing = OnRep_PlatformMovement, BlueprintReadOnly, Category = "ApartTogether|GearHall")
	bool bIsMoving = false;

	UPROPERTY(ReplicatedUsing = OnRep_PlatformMovement, BlueprintReadOnly, Category = "ApartTogether|GearHall")
	double MoveStartServerTime = -1.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|GearHall")
	FVector StartLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	FVector TargetOffset = FVector(0.0f, 480.0f, 0.0f);

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	float MoveSpeed = 160.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|GearHall")
	bool bRescueCompleted = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> MoveSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> ArrivedSound;

private:
	bool bArrivedAtRescueSpot = false;
	FTimerHandle OverlapPollTimerHandle;
};
