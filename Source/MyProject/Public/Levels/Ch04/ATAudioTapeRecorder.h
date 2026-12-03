// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "Core/ATTypes.h"
#include "ATAudioTapeRecorder.generated.h"

class USoundBase;

/**
 * Mechanical spliced audio tape recorder in Chapter 4.
 * Broadcasts Core's edited recording, optionally saves Notebook clues (splice detection),
 * and notifies GameState when both Eiren and Kael have heard their respective tapes.
 */
UCLASS()
class MYPROJECT_API AATAudioTapeRecorder : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATAudioTapeRecorder();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

protected:
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayTapeSound();

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Ch04")
	bool bHasBeenPlayed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	FText TapeSpeaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04", meta = (MultiLine = "true"))
	FText TapeTranscript;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	float TranscriptDuration = 6.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch04")
	TArray<FATNotebookEntry> OptionalNotebookEntries;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> TapePlaySound;
};
