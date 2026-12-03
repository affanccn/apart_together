// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "Core/ATTypes.h"
#include "ATFinalDecisionConsole.generated.h"

class USoundBase;
class UTextRenderComponent;

/**
 * One of 4 Final Decision pedestals per player in Chapter 5 Phase 2:
 * OpenOwnDoor, SelfSacrifice, Wait, or Balance.
 * Neither player can see the partner's selection except via shared Core timer & voice.
 */
UCLASS()
class MYPROJECT_API AATFinalDecisionConsole : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATFinalDecisionConsole();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

protected:
	void TryBindGameState();

	UFUNCTION()
	void HandleChapter5StageChanged(EATChapter5Stage NewStage);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayPressSound();

	void RefreshDisplay(EATChapter5Stage Stage, float RemainingSeconds, float BalanceProgress);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UTextRenderComponent> StatusText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	EATFinalChoice ConsoleChoice = EATFinalChoice::Balance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	FString ConsoleTitleASCII = TEXT("DENGEYE AL");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05", meta = (MultiLine = "true"))
	FText ConsoleActionDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> PressSound;

private:
	bool bBoundToGameState = false;
	bool bHasCachedDisplay = false;
	EATChapter5Stage LastDisplayedStage = EATChapter5Stage::Intro;
	int32 LastDisplayedSecs = -1;
	int32 LastDisplayedPct = -1;
	FTimerHandle BindRetryTimerHandle;
};
