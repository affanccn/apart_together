// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATGlassEncounterTrigger.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
struct FHitResult;

/**
 * Latches when both Eiren and Kael arrive at their sides of the Glass Chamber, advancing story progression
 * and firing the chapter encounter dialogues. Works seamlessly in listen-server co-op and solo Tab switching.
 */
UCLASS()
class MYPROJECT_API AATGlassEncounterTrigger : public AActor
{
	GENERATED_BODY()

public:
	AATGlassEncounterTrigger();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	UFUNCTION()
	void OnEirenZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnKaelZoneBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void TryTriggerEncounterAuthority();
	void PlayLine2();
	void PlayLine3();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> EirenZone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> KaelZone;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Progression")
	bool bEirenArrived = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Progression")
	bool bKaelArrived = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Progression")
	bool bEncounterTriggered = false;

private:
	FTimerHandle Line2TimerHandle;
	FTimerHandle Line3TimerHandle;
};
