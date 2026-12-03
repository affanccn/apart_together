// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "ATCorridorCueZone.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;

/**
 * Server-authoritative trigger volume inside Chapter 3 labyrinth corridors that plays
 * narrative dialogues and repeatable spatial audio cues (rail screech / steam hiss).
 */
UCLASS()
class MYPROJECT_API AATCorridorCueZone : public AActor
{
	GENERATED_BODY()

public:
	AATCorridorCueZone();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void PlaySecondLine();
	void PlayThirdLine();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	EATPlayerRole TriggerRole = EATPlayerRole::Eiren;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	bool bOneShotDialogue = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	bool bAdvanceToMazeNavigationStage = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	FText FirstSpeaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue", meta = (MultiLine = "true"))
	FText FirstLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	float FirstDuration = 4.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	FText SecondSpeaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue", meta = (MultiLine = "true"))
	FText SecondLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	float SecondDelay = 4.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	float SecondDuration = 4.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	FText ThirdSpeaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue", meta = (MultiLine = "true"))
	FText ThirdLine;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	float ThirdDelay = 9.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	float ThirdDuration = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> ProximityCueSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Audio")
	FText AudioCueSubtitle;

private:
	bool bHasPlayedDialogue = false;
	double LastCuePlayTime = -10.0;
	FTimerHandle Line2TimerHandle;
	FTimerHandle Line3TimerHandle;
};
