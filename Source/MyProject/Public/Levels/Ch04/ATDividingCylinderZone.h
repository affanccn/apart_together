// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATDividingCylinderZone.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * Finale trigger in Chapter 4 where Eiren & Kael almost reunite across a central plaza
 * before a deterministic giant iron cylinder rises to force them into separate tunnels.
 */
UCLASS()
class MYPROJECT_API AATDividingCylinderZone : public AActor
{
	GENERATED_BODY()

public:
	AATDividingCylinderZone();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnTriggerEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void OnRep_RiseState();

	void PushPlayersClearOfCylinderAuthority();

	bool bEirenInZone = false;
	bool bKaelInZone = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> CylinderMesh;

	UPROPERTY(ReplicatedUsing = OnRep_RiseState, BlueprintReadOnly, Category = "ApartTogether|Ch04")
	bool bIsRising = false;

	UPROPERTY(ReplicatedUsing = OnRep_RiseState, BlueprintReadOnly, Category = "ApartTogether|Ch04")
	double RiseStartServerTime = -1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	float StartRelativeZ = -420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	float EndRelativeZ = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	float RiseDuration = 1.1f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> RiseSound;
};
