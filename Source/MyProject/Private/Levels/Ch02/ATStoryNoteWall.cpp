// Copyright Epic Games, Inc. All Rights Reserved.

#include "Levels/Ch02/ATStoryNoteWall.h"
#include "Characters/ATPlayerBase.h"
#include "Core/ATGameState.h"
#include "Engine/World.h"
#include "Systems/Notebook/ATNotebookComponent.h"

AATStoryNoteWall::AATStoryNoteWall()
{
	RequiredRole = EATPlayerRole::Eiren;
	DefaultPromptText = FText::FromString(TEXT("Duvar Notunu Oku & Not Defterine Kaydet [E]"));
}

bool AATStoryNoteWall::CanInteract_Implementation(APawn* InstigatorPawn) const
{
	if (!Super::CanInteract_Implementation(InstigatorPawn))
	{
		return false;
	}

	const AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	return PlayerCharacter && PlayerCharacter->HasNotebookAccess();
}

FText AATStoryNoteWall::GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const
{
	return CanInteract_Implementation(InstigatorPawn) ? DefaultPromptText : FText::GetEmpty();
}

void AATStoryNoteWall::Interact_Implementation(APawn* InstigatorPawn)
{
	if (!HasAuthority() || !CanInteract_Implementation(InstigatorPawn))
	{
		return;
	}

	AATPlayerBase* PlayerCharacter = Cast<AATPlayerBase>(InstigatorPawn);
	UATNotebookComponent* Notebook = PlayerCharacter ? PlayerCharacter->GetNotebookComponent() : nullptr;
	if (!Notebook)
	{
		return;
	}

	bool bAddedAny = false;
	for (const FATNotebookEntry& Entry : NotesToRecord)
	{
		bAddedAny |= Notebook->AddEntryAuthority(Entry);
	}

	if (!bHasBroadcastDiscovery && !DiscoveryDialogue.IsEmpty() && (bAddedAny || NotesToRecord.Num() > 0))
	{
		bHasBroadcastDiscovery = true;
		if (AATGameState* GS = GetWorld() ? GetWorld()->GetGameState<AATGameState>() : nullptr)
		{
			const FText Speaker = DiscoverySpeaker.IsEmpty() ? FText::FromString(TEXT("EIREN")) : DiscoverySpeaker;
			GS->Multicast_BroadcastDialogue(Speaker, DiscoveryDialogue, DialogueDuration);
		}
	}
}
