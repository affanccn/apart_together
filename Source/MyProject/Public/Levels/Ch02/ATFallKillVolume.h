// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATFallKillVolume.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
struct FHitResult;

/**
 * Catches fallen players below Gear Hall bridges and triggers authority checkpoint respawn + bridge reset.
 */
UCLASS()
class MYPROJECT_API AATFallKillVolume : public AActor
{
	GENERATED_BODY()

public:
	AATFallKillVolume();

	virtual void BeginPlay() override;

protected:
	UFUNCTION()
	void OnKillBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> KillBox;
};
