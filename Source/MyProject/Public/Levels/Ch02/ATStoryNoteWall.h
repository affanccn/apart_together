// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "ATStoryNoteWall.generated.h"

/**
 * Eiren-only inscription/blueprint plaque that appends configurable entries to her COND_OwnerOnly Notebook.
 */
UCLASS()
class MYPROJECT_API AATStoryNoteWall : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATStoryNoteWall();

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Notebook")
	TArray<FATNotebookEntry> NotesToRecord;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	FText DiscoverySpeaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	FText DiscoveryDialogue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Dialogue")
	float DialogueDuration = 4.5f;

	bool bHasBroadcastDiscovery = false;
};
