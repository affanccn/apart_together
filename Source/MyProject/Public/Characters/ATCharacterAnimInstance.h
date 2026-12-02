// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "ATCharacterAnimInstance.generated.h"

/**
 * AnimInstanceProxy that evaluates procedural full-body locomotion, idle breathing,
 * walkie-talkie speaking pose, jump/fall, ledge-hang, and aim pitch directly in C++
 * on Mixamo-rigged character skeletons (SK_Eiren / SK_Kael).
 */
struct MYPROJECT_API FATCharacterAnimInstanceProxy : public FAnimInstanceProxy
{
public:
	FATCharacterAnimInstanceProxy() = default;
	explicit FATCharacterAnimInstanceProxy(UAnimInstance* InAnimInstance)
		: FAnimInstanceProxy(InAnimInstance)
	{
	}

	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

	float IdleTime = 0.0f;
	float WalkCyclePhase = 0.0f;
	float SpeedAlpha = 0.0f;
	float ForwardSign = 1.0f;
	float AirAlpha = 0.0f;
	float WalkieAlpha = 0.0f;
	float LedgeAlpha = 0.0f;
	float AimPitchDeg = 0.0f;
	float StrafeAlpha = 0.0f;
	float LanternAlpha = 0.0f;
	float InteractAlpha = 0.0f;
	float HeadYawLeadDeg = 0.0f;
};

/**
 * Pure C++ procedural AnimInstance for Eiren and Kael so characters always hold
 * an expressive, grounded silhouette without requiring Blueprint AnimGraph assets.
 */
UCLASS()
class MYPROJECT_API UATCharacterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UATCharacterAnimInstance();

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return &Proxy; }
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override {}

	UPROPERTY(BlueprintReadOnly, Category = "ApartTogether|Animation")
	float GroundSpeed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "ApartTogether|Animation")
	float SpeedAlpha = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "ApartTogether|Animation")
	bool bIsFalling = false;

	UPROPERTY(BlueprintReadOnly, Category = "ApartTogether|Animation")
	bool bIsTransmittingWalkie = false;

	UPROPERTY(BlueprintReadOnly, Category = "ApartTogether|Animation")
	bool bIsHangingOnLedge = false;

	UPROPERTY(BlueprintReadOnly, Category = "ApartTogether|Animation")
	float AimPitchDeg = 0.0f;

private:
	FATCharacterAnimInstanceProxy Proxy;

	float SmoothedForwardSign = 1.0f;
	float SmoothedAirAlpha = 0.0f;
	float SmoothedWalkieAlpha = 0.0f;
	float SmoothedLedgeAlpha = 0.0f;
	float SmoothedStrafeAlpha = 0.0f;
	float SmoothedLanternAlpha = 0.0f;
	float SmoothedInteractAlpha = 0.0f;
	float SmoothedHeadYawLeadDeg = 0.0f;
	float PrevActorYaw = 0.0f;
	bool bHasPrevActorYaw = false;
	float AccumulatedIdleTime = 0.0f;
	float WalkCyclePhase = 0.0f;
};
