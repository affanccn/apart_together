// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/ATTypes.h"
#include "ATReunionFinaleZone.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;

/**
 * Great Reunion Plaza finale trigger in Chapter 5.
 * When both Eiren and Kael step into the central plaza together after achieving Balance,
 * triggers the emotional finale lines (Kael, Eiren, Core, Maren & Ilya) and opens MainExitGateMesh.
 */
UCLASS()
class MYPROJECT_API AATReunionFinaleZone : public AActor
{
	GENERATED_BODY()

public:
	AATReunionFinaleZone();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UFUNCTION()
	void OnReunionBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnReunionEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void OnRep_GateOpenStart();

	UFUNCTION()
	void HandleChapter5StageChanged(EATChapter5Stage NewStage);

	void TryBindGameState();
	void CheckOverlappingPlayersForFinaleAuthority();
	void StartGateOpeningAuthority();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> ReunionTriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> MainExitGateMesh;

	UPROPERTY(ReplicatedUsing = OnRep_GateOpenStart, BlueprintReadOnly, Category = "ApartTogether|Ch05")
	double GateOpenStartServerTime = -1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float StartGateRelativeZ = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float EndGateRelativeZ = 560.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Ch05")
	float GateOpenDuration = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> GateOpenSound;

private:
	bool bBoundToGameState = false;
	bool bEirenArrived = false;
	bool bKaelArrived = false;
	bool bFinaleTriggered = false;
	FTimerHandle BindRetryTimerHandle;
	FTimerHandle GateDelayTimerHandle;
};
