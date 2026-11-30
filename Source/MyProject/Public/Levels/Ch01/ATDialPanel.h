// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "ATDialPanel.generated.h"

class AATDialWheel;
class AATSyncedDoor;
class USoundBase;

/**
 * Evaluates Kael's 4 dial wheels against TargetSequence and unlocks all linked cell doors simultaneously.
 */
UCLASS()
class MYPROJECT_API AATDialPanel : public AActor
{
	GENERATED_BODY()

public:
	AATDialPanel();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Puzzle")
	void EvaluateCombinationAuthority();

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Puzzle")
	bool IsSolved() const { return bSolved; }

protected:
	UFUNCTION()
	void OnRep_Solved();

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|Puzzle")
	TArray<TObjectPtr<AATDialWheel>> Wheels;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	TArray<EATSymbolId> TargetSequence;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|Puzzle")
	TArray<TObjectPtr<AATSyncedDoor>> LinkedDoors;

	UPROPERTY(ReplicatedUsing = OnRep_Solved, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	bool bSolved = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> SolvedSound;
};
