// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "ATCoreController.generated.h"

class AATCoreMechanismRing;
class UPointLightComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * Authoritative central Core mechanism in Chapter 5 ("Son Aktarim").
 * Tracks ring/piston alignment, opens the side Secret Bay (master couple note + uncut tape),
 * and lifts the central glass ceiling + opens reunion doors when Balance is achieved.
 */
UCLASS()
class MYPROJECT_API AATCoreController : public AActor
{
	GENERATED_BODY()

public:
	AATCoreController();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Ch05")
	void NotifyMechanismUpdatedAuthority();

protected:
	UFUNCTION()
	void HandleChapter5StageChanged(EATChapter5Stage NewStage);

	UFUNCTION()
	void OnRep_BayOpenTime();

	UFUNCTION()
	void OnRep_GlassRiseTime();

	void ApplyStageVisuals(EATChapter5Stage Stage);
	void TryBindGameState();

	bool bBoundToGameState = false;
	FTimerHandle BindRetryTimerHandle;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> CentralGlassCeiling;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> SecretBayDoor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UPointLightComponent> CoreLight;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	TArray<TObjectPtr<AATCoreMechanismRing>> LinkedMechanisms;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	TArray<TObjectPtr<AActor>> DoorsToOpenOnBalance;

	UPROPERTY(ReplicatedUsing = OnRep_BayOpenTime, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	double SecretBayOpenServerTime = -1.0;

	UPROPERTY(ReplicatedUsing = OnRep_GlassRiseTime, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	double GlassRiseStartServerTime = -1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float StartBayZ = 140.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float EndBayZ = 420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float BayOpenDuration = 2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float StartGlassZ = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float EndGlassZ = 420.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float GlassRiseDuration = 3.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> MechanismUnlockSound;

private:
	bool bSecretBayUnlocked = false;
	TArray<FVector> CachedDoorInitialLocations;
};
