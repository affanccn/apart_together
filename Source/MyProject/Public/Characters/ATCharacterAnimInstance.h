// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "BoneIndices.h"
#include "ATCharacterAnimInstance.generated.h"

/**
 * AnimInstanceProxy that evaluates procedural full-body locomotion, idle breathing,
 * walkie-talkie speaking pose, jump/fall, landing impact, steam-trap distress, ledge-hang,
 * and aim pitch directly in C++ using cached bone indices and zero per-frame FCSPose rebuilds.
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
	float LandingAlpha = 0.0f;
	float SteamTrapAlpha = 0.0f;
	float WalkieAlpha = 0.0f;
	float LedgeAlpha = 0.0f;
	float AimPitchDeg = 0.0f;
	float StrafeAlpha = 0.0f;
	float LanternAlpha = 0.0f;
	float InteractAlpha = 0.0f;
	float HeadYawLeadDeg = 0.0f;

private:
	void EnsureBoneCache(const FPoseContext& Output);

	uint16 CachedBoneSerial = 0;
	FCompactPoseBoneIndex HipsIdx{ INDEX_NONE };
	FCompactPoseBoneIndex SpineIdx{ INDEX_NONE };
	FCompactPoseBoneIndex Spine1Idx{ INDEX_NONE };
	FCompactPoseBoneIndex Spine2Idx{ INDEX_NONE };
	FCompactPoseBoneIndex NeckIdx{ INDEX_NONE };
	FCompactPoseBoneIndex HeadIdx{ INDEX_NONE };
	FCompactPoseBoneIndex LeftShoulderIdx{ INDEX_NONE };
	FCompactPoseBoneIndex LeftArmIdx{ INDEX_NONE };
	FCompactPoseBoneIndex LeftForeArmIdx{ INDEX_NONE };
	FCompactPoseBoneIndex LeftHandIdx{ INDEX_NONE };
	FCompactPoseBoneIndex RightShoulderIdx{ INDEX_NONE };
	FCompactPoseBoneIndex RightArmIdx{ INDEX_NONE };
	FCompactPoseBoneIndex RightForeArmIdx{ INDEX_NONE };
	FCompactPoseBoneIndex RightHandIdx{ INDEX_NONE };
	FCompactPoseBoneIndex LeftUpLegIdx{ INDEX_NONE };
	FCompactPoseBoneIndex LeftLegIdx{ INDEX_NONE };
	FCompactPoseBoneIndex LeftFootIdx{ INDEX_NONE };
	FCompactPoseBoneIndex LeftToeIdx{ INDEX_NONE };
	FCompactPoseBoneIndex RightUpLegIdx{ INDEX_NONE };
	FCompactPoseBoneIndex RightLegIdx{ INDEX_NONE };
	FCompactPoseBoneIndex RightFootIdx{ INDEX_NONE };

	FVector CachedUpAxis = FVector::UpVector;
	FVector CachedRightAxis = FVector::RightVector;
	FVector CachedForwardAxis = FVector::ForwardVector;
};

/**
 * Extensible C++ AnimInstance base for Eiren and Kael (supports Mixamo AnimBP subclassing later).
 */
UCLASS(Blueprintable)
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
	bool bInSteamTrap = false;

	UPROPERTY(BlueprintReadOnly, Category = "ApartTogether|Animation")
	float LandingAlpha = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "ApartTogether|Animation")
	float SteamTrapAlpha = 0.0f;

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
	float SmoothedLandingAlpha = 0.0f;
	float SmoothedSteamTrapAlpha = 0.0f;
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
