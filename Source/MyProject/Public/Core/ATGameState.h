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
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnChapter5StageChanged, EATChapter5Stage, NewStage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCh05EndingChanged, EATCh05EndingType, NewEnding);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCh05FinaleCreditsReady);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPowerAllocationChanged, EATPowerAllocation, NewAllocation);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRadioSignalBroadcast, const FATWalkieSignal&, Signal);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDialogueBroadcast, const FText&, SpeakerName, const FText&, DialogueLine, float, Duration);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnInterludeReadyChanged, int32, ReadyCount, int32, RequiredCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAchievementUnlocked, FName, AchievementId, const FText&, AchievementTitle);

UCLASS()
class MYPROJECT_API AATGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AATGameState();

	virtual void BeginPlay() override;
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
	void SetChapter5Stage(EATChapter5Stage NewStage);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	EATChapter5Stage GetChapter5Stage() const { return Chapter5Stage; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Ch05")
	EATCh05EndingType GetCh05Ending() const { return Ch05Ending; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Ch05")
	float GetCh05RemainingOverheatSeconds() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Ch05")
	float GetCh05BalanceHoldProgress() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch05")
	void StartCh05FinalDecisionAuthority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch05")
	void SubmitCh05FinalChoiceAuthority(EATPlayerRole InRole, EATFinalChoice Choice);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch05")
	void ResetCh05DecisionAuthority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch05")
	void TriggerReunionFinaleSequenceAuthority();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_NotifyFinaleCreditsReady();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetCheckpointAuthority(FName InTag, const FVector& InLocation, const FRotator& InRotation);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetCheckpointForRoleAuthority(EATPlayerRole InRole, FName InTag, const FVector& InLocation, const FRotator& InRotation);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	bool HasCheckpointForRole(EATPlayerRole InRole) const;

	FVector GetCheckpointLocationForRole(EATPlayerRole InRole) const;
	FRotator GetCheckpointRotationForRole(EATPlayerRole InRole) const;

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

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void SetInterludeReadyAuthority(EATPlayerRole InRole, bool bReady);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Progression")
	void ResetInterludeReadyAuthority();

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	int32 GetInterludeReadyCount() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	int32 GetInterludeRequiredCount() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Progression")
	bool IsRoleInterludeReady(EATPlayerRole InRole) const;

	// ---- Difficulty, Random Seed, Lockout, Adaptive Hints & Playtest Metrics ----
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Difficulty")
	void SetDifficultyAuthority(EATDifficulty NewDifficulty);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Difficulty")
	EATDifficulty GetDifficulty() const { return ActiveDifficulty; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Difficulty")
	FATDifficultyConfig GetDifficultyConfig() const { return FATDifficultyConfig::ForDifficulty(ActiveDifficulty); }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Seed")
	int32 GetSessionSeed() const { return SessionSeed; }

	FRandomStream GetSeededRandomStream(int32 Salt = 0) const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Puzzle")
	void BeginPuzzleTrackingAuthority(FName PuzzleId, const FText& AdaptiveHintTitle, const FText& AdaptiveHintBody);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Puzzle")
	void ResetPuzzleMistakesAuthority(FName PuzzleId = NAME_None);

	/** Registers a mistake on the active puzzle; triggers 30s lockout + adaptive hint when thresholds are reached. Returns true if locked out. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Puzzle")
	bool RegisterPuzzleMistakeAuthority(FName PuzzleId, const FText& ReasonText);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Puzzle")
	bool IsPuzzleLockedOut() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Puzzle")
	float GetPuzzleLockoutRemainingSeconds() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Puzzle")
	int32 GetActivePuzzleMistakes() const { return ActivePuzzleMistakes; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Hints")
	void TriggerAdaptiveHintAuthority(const FString& TriggerReason);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Metrics")
	void RecordPlayerFallMetricAuthority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Metrics")
	void LogChapterCompletionMetricsAuthority(int32 CompletedChapterIndex);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch04")
	void SetDiscoveredCh04TapeCountAuthority(int32 NewCount);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Ch04")
	int32 GetDiscoveredCh04TapeCount() const { return DiscoveredCh04TapeCount; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Achievements")
	void UnlockAchievementAuthority(FName AchievementId, const FText& AchievementTitle);

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_NotifyAchievementUnlocked(FName AchievementId, const FText& AchievementTitle);

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Achievements")
	FOnAchievementUnlocked OnAchievementUnlocked;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnInterludeReadyChanged OnInterludeReadyChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter1StageChanged OnChapter1StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter2StageChanged OnChapter2StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter3StageChanged OnChapter3StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter4StageChanged OnChapter4StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Progression")
	FOnChapter5StageChanged OnChapter5StageChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Ch05")
	FOnCh05EndingChanged OnCh05EndingChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Ch05")
	FOnCh05FinaleCreditsReady OnCh05FinaleCreditsReady;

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
	void OnRep_Chapter5Stage();

	UFUNCTION()
	void OnRep_Ch05Ending();

	UFUNCTION()
	void OnRep_PowerAllocation();

	UFUNCTION()
	void OnRep_InterludeReady();

	void PlayCh04PactLine1();
	void PlayCh04PactLine2();

	void OnCh05OverheatTimeout();
	void CompleteBalanceEndingAuthority();
	void TriggerBadEndingAuthority(EATCh05EndingType EndingType, const TCHAR* CoreMessage);
	void PlayCh05EndingLine2();
	void PlayCh05ReunionBeat1();
	void PlayCh05ReunionBeat2();
	void PlayCh05ReunionBeat3();
	void PlayCh05ReunionBeat4();
	void PlayCh05ReunionBeat5();
	void PlayCh05FinaleCredits();

	UPROPERTY(ReplicatedUsing = OnRep_Chapter1Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter1Stage Chapter1Stage = EATChapter1Stage::Awakening;

	UPROPERTY(ReplicatedUsing = OnRep_Chapter2Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter2Stage Chapter2Stage = EATChapter2Stage::Intro;

	UPROPERTY(ReplicatedUsing = OnRep_Chapter3Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter3Stage Chapter3Stage = EATChapter3Stage::Intro;

	UPROPERTY(ReplicatedUsing = OnRep_Chapter4Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter4Stage Chapter4Stage = EATChapter4Stage::Intro;

	UPROPERTY(ReplicatedUsing = OnRep_Chapter5Stage, BlueprintReadOnly, Category = "ApartTogether|Progression")
	EATChapter5Stage Chapter5Stage = EATChapter5Stage::Intro;

	UPROPERTY(ReplicatedUsing = OnRep_Ch05Ending, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	EATCh05EndingType Ch05Ending = EATCh05EndingType::None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	double Ch05OverheatStartServerTime = -1.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	double Ch05OverheatPausedAtServerTime = -1.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	double Ch05OverheatPausedAccumulated = 0.0;

	UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	float Ch05OverheatDuration = 90.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	double Ch05BalanceHoldStartServerTime = -1.0;

	UPROPERTY(Replicated, EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	float Ch05BalanceHoldDuration = 5.0f;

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

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Progression")
	bool bHasKaelCheckpoint = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FName KaelCheckpointTag = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FVector KaelCheckpointLocation = FVector::ZeroVector;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Progression")
	FRotator KaelCheckpointRotation = FRotator::ZeroRotator;

	UPROPERTY(ReplicatedUsing = OnRep_InterludeReady, BlueprintReadOnly, Category = "ApartTogether|Progression")
	bool bEirenInterludeReady = false;

	UPROPERTY(ReplicatedUsing = OnRep_InterludeReady, BlueprintReadOnly, Category = "ApartTogether|Progression")
	bool bKaelInterludeReady = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Seed")
	int32 SessionSeed = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Difficulty")
	EATDifficulty ActiveDifficulty = EATDifficulty::Normal;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	FName ActivePuzzleId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	int32 ActivePuzzleMistakes = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Puzzle")
	double PuzzleLockoutEndServerTime = -1.0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Ch04")
	int32 DiscoveredCh04TapeCount = 0;

private:
	void OnAdaptiveHintTimerElapsed();
	int32 ResolveChapterIndexFromWorld() const;

	bool bCh04KaelTapeHeard = false;
	bool bCh04EirenTapeHeard = false;
	bool bCh04PactPlayed = false;
	bool bAdaptiveHintDeliveredForActivePuzzle = false;
	FText PendingAdaptiveHintTitle;
	FText PendingAdaptiveHintBody;
	FATPlaytestMetrics ChapterMetrics;
	TArray<FName> SessionUnlockedAchievements;
	FTimerHandle AdaptiveHintTimerHandle;
	FTimerHandle Ch04PactTimer1;
	FTimerHandle Ch04PactTimer2;

	// Server-only final choices so neither player can read the other's selection.
	EATFinalChoice EirenFinalChoice = EATFinalChoice::None;
	EATFinalChoice KaelFinalChoice = EATFinalChoice::None;
	bool bCh05FinaleStarted = false;
	double Ch05DecisionResetServerTime = -10.0;

	FTimerHandle Ch05OverheatTimer;
	FTimerHandle Ch05BalanceHoldTimer;
	FTimerHandle Ch05EndingLine2Timer;
	FTimerHandle Ch05ReunionTimers[6];
};
