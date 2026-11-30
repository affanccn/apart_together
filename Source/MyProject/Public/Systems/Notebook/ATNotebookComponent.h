// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ATTypes.h"
#include "ATNotebookComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNotebookUpdated);

/**
 * Eiren's Notebook component. Entries replicate exclusively to the owning client (COND_OwnerOnly).
 */
UCLASS(ClassGroup = (ApartTogether), Blueprintable, meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UATNotebookComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UATNotebookComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Notebook")
	void RequestAddEntry(const FATNotebookEntry& NewEntry);

	/** Authority-only helper for world interactables (e.g. SymbolWall) to record clues on the server. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Notebook")
	bool AddEntryAuthority(const FATNotebookEntry& NewEntry);

	/** Restores replicated COND_OwnerOnly entries from PlayerState after Seamless Travel / possession. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Notebook")
	void SyncFromPlayerStateAuthority();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Notebook")
	void ShareEntryOverRadio(FName EntryId);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Notebook")
	bool HasEntry(FName EntryId) const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Notebook")
	const TArray<FATNotebookEntry>& GetEntries() const { return Entries; }

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Notebook")
	FOnNotebookUpdated OnNotebookUpdated;

protected:
	UFUNCTION()
	void OnRep_Entries();

	UFUNCTION(Server, Reliable)
	void Server_AddEntry(const FATNotebookEntry& NewEntry);

	UPROPERTY(ReplicatedUsing = OnRep_Entries, BlueprintReadOnly, Category = "ApartTogether|Notebook")
	TArray<FATNotebookEntry> Entries;

private:
	bool CanOwnerUseNotebook() const;
};
