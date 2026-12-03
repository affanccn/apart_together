// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ATInteractionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFocusedInteractableChanged, AActor*, FocusedActor, const FText&, PromptText);

/**
 * Handles client-side look-at tracing for interactive prompts and server-validated interaction RPCs.
 */
UCLASS(ClassGroup = (ApartTogether), Blueprintable, meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UATInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UATInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Interaction")
	void TryInteract();

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Interaction")
	AActor* GetCurrentFocusedActor() const { return CurrentFocusedActor.Get(); }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Interaction")
	FText GetCurrentPrompt() const { return CurrentPrompt; }

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Interaction")
	FOnFocusedInteractableChanged OnFocusedInteractableChanged;

protected:
	UFUNCTION(Server, Reliable)
	void Server_RequestInteract(AActor* TargetActor, FVector_NetQuantize ClientHitLocation);

	void UpdateFocusTrace();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Interaction")
	float InteractionRange = 260.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Interaction")
	float ServerDistanceTolerance = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Interaction")
	TEnumAsByte<ECollisionChannel> TraceChannel = ECC_Visibility;

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CurrentFocusedActor;

	UPROPERTY(Transient)
	FText CurrentPrompt;

	FVector LastFocusedHitLocation = FVector::ZeroVector;
};
