// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATCollapsibleBridge.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;
struct FHitResult;

UENUM(BlueprintType)
enum class EATBridgeState : uint8
{
	Intact UMETA(DisplayName = "Intact"),
	Collapsing UMETA(DisplayName = "Collapsing"),
	Collapsed UMETA(DisplayName = "Collapsed")
};

/**
 * Chapter 2 key scene bridge: collapses under Eiren, places her into UI-less Ledge-Hang,
 * and triggers the v2.0 rescue sequence dialogues. Resettable on checkpoint respawn.
 */
UCLASS()
class MYPROJECT_API AATCollapsibleBridge : public AActor
{
	GENERATED_BODY()

public:
	AATCollapsibleBridge();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|GearHall")
	void ResetBridgeAuthority();

protected:
	UFUNCTION()
	void OnTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnRep_BridgeState();

	void FinishCollapseAuthority();
	void PlayLine2();
	void PlayLine3();
	void PlayLine4();
	void PlayLine5();
	void ApplyBridgeStateVisuals();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> BridgeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> TriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> LedgeAnchorPoint;

	UPROPERTY(ReplicatedUsing = OnRep_BridgeState, BlueprintReadOnly, Category = "ApartTogether|GearHall")
	EATBridgeState BridgeState = EATBridgeState::Intact;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|GearHall")
	double CollapseStartServerTime = -1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	float CollapseDelaySeconds = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|GearHall")
	float LedgeStaminaSeconds = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> CollapseSound;

private:
	TWeakObjectPtr<class AATPlayerBase> PendingVictim;
	FVector IntactRelativeLocation = FVector::ZeroVector;
	FTimerHandle CollapseTimerHandle;
	FTimerHandle LineTimer2;
	FTimerHandle LineTimer3;
	FTimerHandle LineTimer4;
	FTimerHandle LineTimer5;
};
