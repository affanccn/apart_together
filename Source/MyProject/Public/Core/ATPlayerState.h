// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Core/ATTypes.h"
#include "ATPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayerRoleChanged, EATPlayerRole, NewRole);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRadioTalkStateChanged, bool, bIsTalking);

UCLASS()
class MYPROJECT_API AATPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AATPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void CopyProperties(APlayerState* PlayerState) override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Player")
	void SetPlayerRole(EATPlayerRole NewRole);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Walkie")
	void SetIsTalkingOnRadio(bool bTalking);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Notebook")
	void SetSavedNotebookEntriesAuthority(const TArray<FATNotebookEntry>& InEntries);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Player")
	EATPlayerRole GetPlayerRole() const { return PlayerRole; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Walkie")
	bool IsTalkingOnRadio() const { return bIsTalkingOnRadio; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Notebook")
	const TArray<FATNotebookEntry>& GetSavedNotebookEntries() const { return SavedNotebookEntries; }

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Player")
	FOnPlayerRoleChanged OnPlayerRoleChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Walkie")
	FOnRadioTalkStateChanged OnRadioTalkStateChanged;

protected:
	UFUNCTION()
	void OnRep_PlayerRole();

	UFUNCTION()
	void OnRep_IsTalkingOnRadio();

	UPROPERTY(ReplicatedUsing = OnRep_PlayerRole, BlueprintReadOnly, Category = "ApartTogether|Player")
	EATPlayerRole PlayerRole = EATPlayerRole::None;

	UPROPERTY(ReplicatedUsing = OnRep_IsTalkingOnRadio, BlueprintReadOnly, Category = "ApartTogether|Walkie")
	bool bIsTalkingOnRadio = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Notebook")
	TArray<FATNotebookEntry> SavedNotebookEntries;
};
