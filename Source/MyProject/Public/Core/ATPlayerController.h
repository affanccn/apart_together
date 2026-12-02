// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/ATTypes.h"
#include "ATPlayerController.generated.h"

class AActor;
class AATPlayerBase;
class UATCinematicUIWidget;
class UATNotebookComponent;
class UInputAction;
class UInputMappingContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNotebookToggleRequested);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnATActiveRoleChanged, EATPlayerRole, NewRole);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnATWalkieTransmittingUI, bool, bIsTransmitting);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnATFocusedPromptUI, AActor*, FocusedActor, const FText&, PromptText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnATNotebookDataUI, UATNotebookComponent*, NotebookComp);

UCLASS()
class MYPROJECT_API AATPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AATPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void AcknowledgePossession(APawn* P) override;
	virtual void OnRep_Pawn() override;

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|UI")
	void RefreshActivePawnUI();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToChapter2();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToChapter3();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToChapter4();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToChapter5();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Ch05")
	void RequestRetryCh05Decision();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Progression")
	void RequestTravelToNextChapter();

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnNotebookToggleRequested OnNotebookToggleRequested;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnATActiveRoleChanged OnActiveRoleChanged;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnATWalkieTransmittingUI OnWalkieTransmittingUI;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnATFocusedPromptUI OnFocusedPromptUI;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|UI")
	FOnATNotebookDataUI OnNotebookDataUI;

protected:
	void OnInteractPressed();
	void OnWalkiePressed();
	void OnWalkieReleased();
	void OnNotebookPressed();
	void OnLanternTogglePressed();
	void OnDebugSwitchRolePressed();
	void OnChapterContinuePressed();
	void OnRetryDecisionPressed();
	void OnCloseOverlayPressed();

	void InitializeCinematicUI();
	void BindActivePawnComponents(APawn* NewPawn);
	void UnbindActivePawnComponents();

	UFUNCTION()
	void HandleFocusedInteractableChanged(AActor* FocusedActor, const FText& PromptText);

	UFUNCTION()
	void HandleWalkieTransmittingChanged(bool bNewTransmitting);

	UFUNCTION()
	void HandleNotebookUpdated();

	UFUNCTION(Server, Reliable)
	void Server_DebugSwitchRole();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToChapter2();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToChapter3();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToChapter4();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToChapter5();

	UFUNCTION(Server, Reliable)
	void Server_RequestRetryCh05Decision();

	UFUNCTION(Server, Reliable)
	void Server_RequestTravelToNextChapter();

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
	TWeakObjectPtr<AATPlayerBase> BoundPawn;
	FTimerHandle InitUITimerHandle;

	UPROPERTY(Transient)
	TObjectPtr<UATCinematicUIWidget> CinematicUIWidget;
};
