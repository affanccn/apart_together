// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "Core/ATTypes.h"
#include "ATUncutTapeRecorder.generated.h"

class USoundBase;
class UTextRenderComponent;

/**
 * Uncut recording player inside the hidden maintenance bay in Chapter 5 Phase 1.
 * Reveals the unedited second half of Chapter 4's spliced tapes, optionally adds the
 * Master Couple's hidden note to Eiren's Notebook, and starts the 90s Final Decision timer.
 */
UCLASS()
class MYPROJECT_API AATUncutTapeRecorder : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATUncutTapeRecorder();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

protected:
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayTapeSound();

	void OnDecisionStartTimer();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UTextRenderComponent> LabelText;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	bool bHasBeenPlayed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	FText TapeSpeaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05", meta = (MultiLine = "true"))
	FText TapeTranscript;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float TranscriptDuration = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	TArray<FATNotebookEntry> OptionalNotebookEntries;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	bool bStartsFinalDecisionAfterPlay = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> TapePlaySound;

private:
	FTimerHandle DecisionStartTimerHandle;
};
