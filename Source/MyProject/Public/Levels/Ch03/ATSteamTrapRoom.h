// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATSteamTrapRoom.generated.h"

class AATPlayerBase;
class UBoxComponent;
class UPrimitiveComponent;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class EATSteamTrapState : uint8
{
	Armed UMETA(DisplayName = "Armed"),
	Active UMETA(DisplayName = "Active"),
	Disarmed UMETA(DisplayName = "Disarmed")
};

/**
 * Sealed steam-trap chamber in Chapter 3. Slams shut when Eiren enters wrong/trapped path;
 * Kael must shut the matching exhaust valve by ChamberCode within SurvivalSeconds.
 */
UCLASS()
class MYPROJECT_API AATSteamTrapRoom : public AActor
{
	GENERATED_BODY()

public:
	AATSteamTrapRoom();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Labyrinth")
	void DisarmAuthority();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Labyrinth")
	void ResetTrapAuthority();

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Labyrinth")
	bool IsTrapActive() const { return TrapState == EATSteamTrapState::Active; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Labyrinth")
	FName GetChamberCode() const { return ChamberCode; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Labyrinth")
	bool IsExhaustLockedOut() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Labyrinth")
	void TriggerWrongValveLockoutAuthority(float LockoutSeconds = 3.0f);

protected:
	UFUNCTION()
	void OnTrapTriggerBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void OnRep_TrapState();

	void RefreshTrapVisuals();
	void ApplyDoorPositions();
	void OnSurvivalTimerExpired();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UBoxComponent> TrapTriggerBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> EntryDoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> ExitDoorMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UTextRenderComponent> ChamberCodeText;

	UPROPERTY(ReplicatedUsing = OnRep_TrapState, BlueprintReadOnly, Category = "ApartTogether|Labyrinth")
	EATSteamTrapState TrapState = EATSteamTrapState::Armed;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Labyrinth")
	double TrapStartServerTime = -1.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	FName ChamberCode = FName("B-2");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Labyrinth")
	float SurvivalSeconds = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> DoorSlamSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> VentReleaseSound;

private:
	TWeakObjectPtr<AATPlayerBase> TrappedEiren;
	FTimerHandle SurvivalTimerHandle;
	double NextValveAttemptServerTime = -1.0;

	bool bBeginPlayInitialized = false;
	FVector EntryDoorClosedRelLoc = FVector(-190.0f, 0.0f, 120.0f);
	FVector ExitDoorClosedRelLoc = FVector(190.0f, 0.0f, 120.0f);
	float DoorClosedAlpha = 0.0f;
	static constexpr float OpenDoorOffsetZ = 240.0f;
};
