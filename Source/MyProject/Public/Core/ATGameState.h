// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/ATTypes.h"
#include "ATGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChapter1StageChanged, EATChapter1Stage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRadioSignalBroadcast, const FATWalkieSignal&, Signal);

UCLASS()
class MYPROJECT_API AATGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AATGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetChapter1Stage(EATChapter1Stage NewStage);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	EATChapter1Stage GetChapter1Stage() const { return Chapter1Stage; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Network")
	double GetAuthoritativeServerTime() const { return GetServerWorldTimeSeconds(); }

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_BroadcastRadioSignal(const FATWalkieSignal& Signal);

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter1StageChanged OnChapter1StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Walkie")
	FOnRadioSignalBroadcast OnRadioSignalBroadcast;

protected:
	UFUNCTION()
	void OnRep_Chapter1Stage();

	UPROPERTY(ReplicatedUsing = OnRep_Chapter1Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter1Stage Chapter1Stage = EATChapter1Stage::Awakening;
};
