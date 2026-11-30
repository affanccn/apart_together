// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "ATCheckpointVolume.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
struct FHitResult;

/**
 * Authority checkpoint trigger saving Eiren's respawn location/rotation in AATGameState.
 */
UCLASS()
class MYPROJECT_API AATCheckpointVolume : public AActor
{
	GENERATED_BODY()

public:
	AATCheckpointVolume();

	virtual void BeginPlay() override;

protected:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> RespawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Checkpoint")
	FName CheckpointTag = FName("CP_Ch02_PreBridge");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Checkpoint")
	EATPlayerRole TriggerRole = EATPlayerRole::Eiren;
};
