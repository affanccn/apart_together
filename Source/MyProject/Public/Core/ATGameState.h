// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Core/ATTypes.h"
#include "ATGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChapter1StageChanged, EATChapter1Stage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChapter2StageChanged, EATChapter2Stage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChapter3StageChanged, EATChapter3Stage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChapter4StageChanged, EATChapter4Stage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPowerAllocationChanged, EATPowerAllocation, NewAllocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRadioSignalBroadcast, const FATWalkieSignal&, Signal);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDialogueBroadcast, const FText&, SpeakerName, const FText&, DialogueLine, float, Duration);

UCLASS()
class MYPROJECT_API AATGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AATGameState();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetChapter1Stage(EATChapter1Stage NewStage);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	EATChapter1Stage GetChapter1Stage() const { return Chapter1Stage; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetChapter2Stage(EATChapter2Stage NewStage);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	EATChapter2Stage GetChapter2Stage() const { return Chapter2Stage; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetChapter3Stage(EATChapter3Stage NewStage);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	EATChapter3Stage GetChapter3Stage() const { return Chapter3Stage; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetChapter4Stage(EATChapter4Stage NewStage);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	EATChapter4Stage GetChapter4Stage() const { return Chapter4Stage; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch04")
	void SetPowerAllocationAuthority(EATPowerAllocation NewAllocation);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Ch04")
	EATPowerAllocation GetPowerAllocation() const { return CurrentPowerAllocation; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch04")
	void MarkCh04TapeHeardAuthority(EATPlayerRole ListenerRole);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetCheckpointAuthority(FName InTag, const FVector& InLocation, const FRotator& InRotation);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	bool HasActiveCheckpoint() const { return bHasActiveCheckpoint; }

	FVector GetActiveCheckpointLocation() const { return CurrentCheckpointLocation; }
	FRotator GetActiveCheckpointRotation() const { return CurrentCheckpointRotation; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Network")
	double GetAuthoritativeServerTime() const { return GetServerWorldTimeSeconds(); }

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_BroadcastRadioSignal(const FATWalkieSignal& Signal);

	UFUNCTION(NetMulticast, Reliable, BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Dialogue")
	void Multicast_BroadcastDialogue(const FText& SpeakerName, const FText& DialogueLine, float Duration = 4.0f);

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter1StageChanged OnChapter1StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter2StageChanged OnChapter2StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter3StageChanged OnChapter3StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter4StageChanged OnChapter4StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Ch04")
	FOnPowerAllocationChanged OnPowerAllocationChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Walkie")
	FOnRadioSignalBroadcast OnRadioSignalBroadcast;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Dialogue")
	FOnDialogueBroadcast OnDialogueBroadcast;

protected:
	UFUNCTION()
	void OnRep_Chapter1Stage();

	UFUNCTION()
	void OnRep_Chapter2Stage();

	UFUNCTION()
	void OnRep_Chapter3Stage();

	UFUNCTION()
	void OnRep_Chapter4Stage();

	UFUNCTION()
	void OnRep_PowerAllocation();

	void PlayCh04PactLine1();
	void PlayCh04PactLine2();

	UPROPERTY(ReplicatedUsing = OnRep_Chapter1Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter1Stage Chapter1Stage = EATChapter1Stage::Awakening;

	UPROPERTY(ReplicatedUsing = OnRep_Chapter2Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter2Stage Chapter2Stage = EATChapter2Stage::Intro;

	UPROPERTY(ReplicatedUsing = OnRep_Chapter3Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter3Stage Chapter3Stage = EATChapter3Stage::Intro;

	UPROPERTY(ReplicatedUsing = OnRep_Chapter4Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter4Stage Chapter4Stage = EATChapter4Stage::Intro;

	UPROPERTY(ReplicatedUsing = OnRep_PowerAllocation, BlueprintReadOnly, Category = "ApartTogether|Ch04")
	EATPowerAllocation CurrentPowerAllocation = EATPowerAllocation::EirenFull;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Progression")
	bool bHasActiveCheckpoint = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FName CurrentCheckpointTag = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FVector CurrentCheckpointLocation = FVector::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FRotator CurrentCheckpointRotation = FRotator::ZeroRotator;

private:
	bool bCh04KaelTapeHeard = false;
	bool bCh04EirenTapeHeard = false;
	bool bCh04PactPlayed = false;
	FTimerHandle Ch04PactTimer1;
	FTimerHandle Ch04PactTimer2;
};
