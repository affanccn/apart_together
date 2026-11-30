// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ATPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNotebookToggleRequested);

UCLASS()
class MYPROJECT_API AATPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AATPlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnNotebookToggleRequested OnNotebookToggleRequested;

protected:
	void OnInteractPressed();
	void OnWalkiePressed();
	void OnWalkieReleased();
	void OnNotebookPressed();
	void OnDebugSwitchRolePressed();

	UFUNCTION(Server, Reliable)
	void Server_DebugSwitchRole();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> WalkieAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> NotebookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> DebugSwitchRoleAction;

private:
	bool bInputContextsInitialized = false;
};
