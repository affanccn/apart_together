// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "ATSyncedLever.generated.h"

class AATRailCabin;
class USoundBase;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EATLeverState : uint8
{
	Idle UMETA(DisplayName = "Idle"),
	PullingResistance UMETA(DisplayName = "Pulling Resistance"),
	LockedSynced UMETA(DisplayName = "Locked Synced")
};

/**
 * Server-time synchronized brass lever for the Glass Chamber.
 * Solo pull NEVER shows any UI warning: it shudders against resistance, plays audio, and snaps back after SyncWindowSeconds.
 */
UCLASS()
class MYPROJECT_API AATSyncedLever : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATSyncedLever();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Lever")
	bool IsInSyncWindow(double QueryServerTime, float WindowSeconds) const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Lever")
	void CompleteSynchronizedPullAuthority();

protected:
	UFUNCTION()
	void OnRep_LeverState();

	void ResetAfterResistanceTimeout();
	void PlaySeparationLine1();
	void PlaySeparationLine2();
	double GetAuthoritativeTimeSeconds() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> HandleMesh;

	UPROPERTY(ReplicatedUsing = OnRep_LeverState, BlueprintReadOnly, Category = "ApartTogether|Lever")
	EATLeverState LeverState = EATLeverState::Idle;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Lever")
	double PullStartServerTime = -1.0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|Lever")
	TObjectPtr<AATSyncedLever> PartnerLever;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|Lever")
	TArray<TObjectPtr<AATRailCabin>> TargetCabins;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Lever")
	float SyncWindowSeconds = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Lever")
	bool bPlayChapter1SeparationDialogues = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> ResistanceSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> LockedSound;

private:
	TWeakObjectPtr<APawn> PullingPawn;
	FTimerHandle ResetTimerHandle;
	FTimerHandle Dialogue1TimerHandle;
	FTimerHandle Dialogue2TimerHandle;
	float CurrentHandlePitch = 0.0f;
};
