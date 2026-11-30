// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ATSyncedDoor.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USoundBase;

/**
 * Replicated sliding/lifting chamber door opened simultaneously via authority mechanics.
 */
UCLASS()
class MYPROJECT_API AATSyncedDoor : public AActor
{
	GENERATED_BODY()

public:
	AATSyncedDoor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Door")
	void SetDoorOpenAuthority(bool bNewOpen);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Door")
	bool IsDoorOpen() const { return bIsOpen; }

protected:
	UFUNCTION()
	void OnRep_IsOpen();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UStaticMeshComponent> DoorMesh;

	UPROPERTY(ReplicatedUsing = OnRep_IsOpen, BlueprintReadOnly, Category = "ApartTogether|Door")
	bool bIsOpen = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Door")
	FVector OpenRelativeOffset = FVector(0.f, 0.f, 260.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Door")
	float SlideSpeed = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> DoorMoveSound;

private:
	FVector ClosedRelativeLocation = FVector::ZeroVector;
};
