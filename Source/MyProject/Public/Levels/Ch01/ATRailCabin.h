// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATRailCabin.generated.h"

class USceneComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * Replicated rail cabin driven deterministically by server start time (MoveStartServerTime) + MoveDirection.
 */
UCLASS()
class MYPROJECT_API AATRailCabin : public AActor
{
	GENERATED_BODY()

public:
	AATRailCabin();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Cabin")
	void StartMovementAuthority(double AuthoritativeStartTime);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Cabin")
	bool IsCabinMoving() const { return bIsMoving; }

	/** Returns true if Pawn is within boarding distance and vertical slice of this cabin's floor. */
	bool IsPawnNearCabinBoardingZone(const APawn* Pawn, float MaxDistance2D = 340.0f) const;

	/** Server-only helper that safely places a lever-pulling rider inside the cabin floor bounds before departure. */
	void PullRiderOntoCabinFloorAuthority(APawn* RiderPawn);

protected:
	UFUNCTION()
	void OnRep_MovementState();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> FloorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> FrameMesh;

	UPROPERTY(ReplicatedUsing = OnRep_MovementState, BlueprintReadOnly, Category = "ApartTogether|Cabin")
	bool bIsMoving = false;

	UPROPERTY(ReplicatedUsing = OnRep_MovementState, BlueprintReadOnly, Category = "ApartTogether|Cabin")
	double MoveStartServerTime = -1.0;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	FVector MoveDirection = FVector::UpVector;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	float TravelDistance = 600.0f;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	float TravelDuration = 8.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Cabin")
	FVector StartLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	bool bTriggersChapter1Complete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	bool bAutoTravelToChapter2AfterComplete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	float AutoTravelDelaySeconds = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	bool bTriggersChapter2Complete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	bool bAutoTravelToChapter3AfterComplete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	bool bTriggersChapter3Complete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	bool bAutoTravelToChapter4AfterComplete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	bool bTriggersChapter4Complete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Cabin")
	bool bAutoTravelToChapter5AfterComplete = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> CabinMoveSound;

private:
	void OnAutoTravelToChapter2Timer();
	void OnAutoTravelToChapter3Timer();
	void OnAutoTravelToChapter4Timer();
	void OnAutoTravelToChapter5Timer();

	bool bReachedDestination = false;
	FTimerHandle AutoTravelTimerHandle;
};
