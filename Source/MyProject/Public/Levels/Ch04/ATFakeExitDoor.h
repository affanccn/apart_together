// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATFakeExitDoor.generated.h"

class AATPlayerBase;
class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * False solo-exit temptation door on Eiren's Outer Ramparts in Chapter 4.
 * Rejects solo escape ("Kale, tek kisiyi reddeder") and returns the player to active checkpoint.
 */
UCLASS()
class MYPROJECT_API AATFakeExitDoor : public AActor
{
	GENERATED_BODY()

public:
	AATFakeExitDoor();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	UFUNCTION()
	void OnTrapBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayRejectSound();

	void ExecuteRejectionRespawnForPlayer(TWeakObjectPtr<AATPlayerBase> WeakPlayer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> DoorFrameMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> TrapTriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UTextRenderComponent> SignText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> RejectSound;

private:
	TMap<TWeakObjectPtr<AATPlayerBase>, FTimerHandle> PendingRespawns;
};
