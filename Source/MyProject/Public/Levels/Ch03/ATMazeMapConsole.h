// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Levels/Ch01/ATInteractableActor.h"
#include "ATMazeMapConsole.generated.h"

class USoundBase;
class UTextRenderComponent;

/**
 * Kael's mechanical labyrinth map console in the Upper Glass Control Room.
 * Toggles between corrupted map guidance and manual trust on Eiren's calls.
 */
UCLASS()
class MYPROJECT_API AATMazeMapConsole : public AATInteractableActor
{
	GENERATED_BODY()

public:
	AATMazeMapConsole();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual bool CanInteract_Implementation(APawn* InstigatorPawn) const override;
	virtual FText GetInteractionPrompt_Implementation(APawn* InstigatorPawn) const override;
	virtual void Interact_Implementation(APawn* InstigatorPawn) override;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Labyrinth")
	bool IsMapShutDown() const { return bMapShutDown; }

protected:
	UFUNCTION()
	void OnRep_MapShutDown();

	void RefreshMapDisplay();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UTextRenderComponent> MapStatusText;

	UPROPERTY(ReplicatedUsing = OnRep_MapShutDown, BlueprintReadOnly, Category = "ApartTogether|Labyrinth")
	bool bMapShutDown = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	FString CorruptedMapReadout = TEXT("HARITA AKTIF\nK1: ORTA GUVENLI\nK2: SOL GUVENLI [?]\nK3: SAG GUVENLI [?]");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	FString ShutdownReadout = TEXT("HARITA KAPALI\nEIREN'E GUVEN");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> SwitchSound;

private:
	bool bHasPlayedTrustDialogue = false;
};
