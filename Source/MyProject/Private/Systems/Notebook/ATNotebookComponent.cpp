// Copyright Epic Games, Inc. All Rights Reserved.

#include "Systems/Notebook/ATNotebookComponent.h"
#include "Characters/ATPlayerBase.h"
#include "Core/ATPlayerState.h"
#include "Systems/WalkieTalkie/ATWalkieTalkieComponent.h"
#include "Net/UnrealNetwork.h"
#include "MyProject.h"

UATNotebookComponent::UATNotebookComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UATNotebookComponent::BeginPlay()
{
	Super::BeginPlay();
	SyncFromPlayerStateAuthority();
}

void UATNotebookComponent::SyncFromPlayerStateAuthority()
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->HasAuthority() || !CanOwnerUseNotebook())
	{
		return;
	}

	if (const AATPlayerState* ATPS = OwnerPawn->GetPlayerState<AATPlayerState>())
	{
		bool bChanged = false;
		for (const FATNotebookEntry& SavedEntry : ATPS->GetSavedNotebookEntries())
		{
			if (!SavedEntry.EntryId.IsNone() && !HasEntry(SavedEntry.EntryId))
			{
				Entries.Add(SavedEntry);
				bChanged = true;
			}
		}

		if (bChanged)
		{
			OnRep_Entries();
		}
	}
}

void UATNotebookComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UATNotebookComponent, Entries, COND_OwnerOnly);
}

bool UATNotebookComponent::CanOwnerUseNotebook() const
{
	if (const AATPlayerBase* PlayerBase = Cast<AATPlayerBase>(GetOwner()))
	{
		return PlayerBase->HasNotebookAccess();
	}
	return false;
}

void UATNotebookComponent::RequestAddEntry(const FATNotebookEntry& NewEntry)
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	if (!CanOwnerUseNotebook())
	{
		return;
	}

	Server_AddEntry(NewEntry);
}

void UATNotebookComponent::Server_AddEntry_Implementation(const FATNotebookEntry& NewEntry)
{
	AddEntryAuthority(NewEntry);
}

bool UATNotebookComponent::AddEntryAuthority(const FATNotebookEntry& NewEntry)
{
	AActor* OwnerActor = GetOwner();
	if (!OwnerActor || !OwnerActor->HasAuthority())
	{
		return false;
	}

	if (!CanOwnerUseNotebook() || NewEntry.EntryId.IsNone())
	{
		return false;
	}

	if (HasEntry(NewEntry.EntryId))
	{
		return false;
	}

	Entries.Add(NewEntry);
	if (const APawn* OwnerPawn = Cast<APawn>(OwnerActor))
	{
		if (AATPlayerState* ATPS = OwnerPawn->GetPlayerState<AATPlayerState>())
		{
			ATPS->SetSavedNotebookEntriesAuthority(Entries);
		}
	}
	OnRep_Entries();
	return true;
}

void UATNotebookComponent::ShareEntryOverRadio(FName EntryId)
{
	const AATPlayerBase* PlayerBase = Cast<AATPlayerBase>(GetOwner());
	if (!PlayerBase || !PlayerBase->IsLocallyControlled() || !CanOwnerUseNotebook())
	{
		return;
	}

	const FATNotebookEntry* FoundEntry = Entries.FindByPredicate([EntryId](const FATNotebookEntry& Entry)
	{
		return Entry.EntryId == EntryId;
	});

	if (!FoundEntry)
	{
		return;
	}

	if (UATWalkieTalkieComponent* Walkie = PlayerBase->GetWalkieTalkieComponent())
	{
		const FText BroadcastText = FText::Format(
			NSLOCTEXT("ApartTogether", "ShareNotebookEntry", "[Not Defteri] {0}: {1}"),
			FoundEntry->Title,
			FoundEntry->Description);

		Walkie->SendRadioSignal(FoundEntry->EntryId, BroadcastText);
	}
}

bool UATNotebookComponent::HasEntry(FName EntryId) const
{
	return Entries.ContainsByPredicate([EntryId](const FATNotebookEntry& Entry)
	{
		return Entry.EntryId == EntryId;
	});
}

void UATNotebookComponent::OnRep_Entries()
{
	OnNotebookUpdated.Broadcast();
}
