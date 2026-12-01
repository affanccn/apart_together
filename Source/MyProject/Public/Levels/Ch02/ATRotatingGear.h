// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATRotatingGear.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 * Giant gear / rotating bridge segment synchronized solely by server start time + angular speed
 * (replicated transform disabled for jitter-free rotation under network latency).
 */
UCLASS()
class MYPROJECT_API AATRotatingGear : public AActor
{
	GENERATED_BODY()

public:
	AATRotatingGear();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|GearHall")
	void SetAngularSpeedAuthority(float NewSpeedDegPerSec);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|GearHall")
	float GetCurrentAngleDeg() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|GearHall")
	bool IsWithinSafeWindow() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|GearHall")
	float GetAngularSpeedDegPerSec() const { return AngularSpeedDegPerSec; }

protected:
	UFUNCTION()
	void OnRep_RotationState();

	float ComputeDeterministicAngleAtTime(double ServerTime) const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> RotatingPivot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> GearMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> BridgeDeckMesh;

	UPROPERTY(ReplicatedUsing = OnRep_RotationState, BlueprintReadOnly, Category = "ApartTogether|GearHall")
	double RotationStartServerTime = 0.0;

	UPROPERTY(ReplicatedUsing = OnRep_RotationState, EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	float BaseAngleDeg = 0.0f;

	UPROPERTY(ReplicatedUsing = OnRep_RotationState, EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	float AngularSpeedDegPerSec = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	FVector RotationAxis = FVector::UpVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	float SafeWindowCenterDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	float TimingToleranceDeg = 28.0f;
};
