// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATCenterEncounterZone.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;

/**
 * Server-authoritative trigger at the center glass skylight of the Labyrinth.
 * Triggers CenterEncounter stage and the vertical separation reflection dialogue.
 */
UCLASS()
class MYPROJECT_API AATCenterEncounterZone : public AActor
{
	GENERATED_BODY()

public:
	AATCenterEncounterZone();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void PlayKaelReply();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> TriggerBox;

private:
	bool bTriggered = false;
	FTimerHandle ReplyTimerHandle;
};
