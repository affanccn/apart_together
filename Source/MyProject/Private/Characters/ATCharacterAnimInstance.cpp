// Copyright Epic Games, Inc. All Rights Reserved.

#include "Characters/ATCharacterAnimInstance.h"
#include "Animation/AnimNodeBase.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "Characters/ATPlayerBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Systems/WalkieTalkie/ATWalkieTalkieComponent.h"

namespace ATProceduralAnimNames
{
	static const FName Hips(TEXT("Hips"));
	static const FName Spine(TEXT("Spine"));
	static const FName Spine1(TEXT("Spine1"));
	static const FName Spine2(TEXT("Spine2"));
	static const FName Neck(TEXT("Neck"));
	static const FName Head(TEXT("Head"));
	static const FName LeftShoulder(TEXT("LeftShoulder"));
	static const FName LeftArm(TEXT("LeftArm"));
	static const FName LeftForeArm(TEXT("LeftForeArm"));
	static const FName LeftHand(TEXT("LeftHand"));
	static const FName RightShoulder(TEXT("RightShoulder"));
	static const FName RightArm(TEXT("RightArm"));
	static const FName RightForeArm(TEXT("RightForeArm"));
	static const FName RightHand(TEXT("RightHand"));
	static const FName LeftUpLeg(TEXT("LeftUpLeg"));
	static const FName LeftLeg(TEXT("LeftLeg"));
	static const FName LeftFoot(TEXT("LeftFoot"));
	static const FName LeftToeBase(TEXT("LeftToeBase"));
	static const FName RightUpLeg(TEXT("RightUpLeg"));
	static const FName RightLeg(TEXT("RightLeg"));
	static const FName RightFoot(TEXT("RightFoot"));
	static const FName RightToeBase(TEXT("RightToeBase"));
}

UATCharacterAnimInstance::UATCharacterAnimInstance()
	: Proxy(this)
{
}

void UATCharacterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const AATPlayerBase* OwnerPlayer = Cast<AATPlayerBase>(TryGetPawnOwner());
	if (!OwnerPlayer)
	{
		return;
	}

	const float ClampedDt = FMath::Clamp(DeltaSeconds, 0.0f, 0.1f);
	AccumulatedIdleTime += ClampedDt;

	const FVector Velocity = OwnerPlayer->GetVelocity();
	const FVector HorizontalVel(Velocity.X, Velocity.Y, 0.0f);
	GroundSpeed = HorizontalVel.Size();

	const UCharacterMovementComponent* CMC = OwnerPlayer->GetCharacterMovement();
	const float MaxSpeed = (CMC && CMC->MaxWalkSpeed > 1.0f) ? CMC->MaxWalkSpeed : 380.0f;
	const float TargetSpeedAlpha = FMath::Clamp(GroundSpeed / MaxSpeed, 0.0f, 1.0f);
	SpeedAlpha = FMath::FInterpTo(SpeedAlpha, TargetSpeedAlpha, ClampedDt, 10.0f);

	float TargetForwardSign = SmoothedForwardSign;
	if (GroundSpeed > 15.0f)
	{
		const float DotFwd = FVector::DotProduct(HorizontalVel.GetSafeNormal(), OwnerPlayer->GetActorForwardVector());
		TargetForwardSign = (DotFwd < -0.25f) ? -1.0f : 1.0f;
	}
	SmoothedForwardSign = FMath::FInterpTo(SmoothedForwardSign, TargetForwardSign, ClampedDt, 12.0f);

	bIsFalling = CMC ? CMC->IsFalling() : false;
	SmoothedAirAlpha = FMath::FInterpTo(SmoothedAirAlpha, bIsFalling ? 1.0f : 0.0f, ClampedDt, 12.0f);

	const UATWalkieTalkieComponent* WalkieComp = OwnerPlayer->GetWalkieTalkieComponent();
	bIsTransmittingWalkie = WalkieComp ? WalkieComp->IsTransmitting() : false;
	SmoothedWalkieAlpha = FMath::FInterpTo(SmoothedWalkieAlpha, bIsTransmittingWalkie ? 1.0f : 0.0f, ClampedDt, 10.0f);

	bIsHangingOnLedge = OwnerPlayer->IsHangingOnLedge();
	SmoothedLedgeAlpha = FMath::FInterpTo(SmoothedLedgeAlpha, bIsHangingOnLedge ? 1.0f : 0.0f, ClampedDt, 10.0f);

	const FRotator DeltaAim = (OwnerPlayer->GetBaseAimRotation() - OwnerPlayer->GetActorRotation()).GetNormalized();
	const float TargetPitch = FMath::Clamp(DeltaAim.Pitch, -40.0f, 40.0f);
	AimPitchDeg = FMath::FInterpTo(AimPitchDeg, TargetPitch, ClampedDt, 12.0f);

	if (SpeedAlpha > 0.04f)
	{
		const float CycleRate = FMath::Lerp(4.2f, 8.6f, SpeedAlpha);
		WalkCyclePhase += ClampedDt * CycleRate * (SmoothedForwardSign >= 0.0f ? 1.0f : -1.0f);
		WalkCyclePhase = FMath::Fmod(WalkCyclePhase, UE_TWO_PI);
	}
	else
	{
		WalkCyclePhase = FMath::FInterpTo(WalkCyclePhase, 0.0f, ClampedDt, 6.0f);
	}

	Proxy.IdleTime = AccumulatedIdleTime;
	Proxy.WalkCyclePhase = WalkCyclePhase;
	Proxy.SpeedAlpha = SpeedAlpha;
	Proxy.ForwardSign = SmoothedForwardSign;
	Proxy.AirAlpha = SmoothedAirAlpha;
	Proxy.WalkieAlpha = SmoothedWalkieAlpha;
	Proxy.LedgeAlpha = SmoothedLedgeAlpha;
	Proxy.AimPitchDeg = AimPitchDeg;
}

void FATCharacterAnimInstanceProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
}

static FQuat MakeRotToward(const FVector& FromDir, const FVector& ToDir, float Degrees)
{
	if (FMath::IsNearlyZero(Degrees, 0.01f))
	{
		return FQuat::Identity;
	}

	const FVector NormFrom = FromDir.GetSafeNormal();
	const FVector NormTo = ToDir.GetSafeNormal();
	if (NormFrom.IsNearlyZero() || NormTo.IsNearlyZero())
	{
		return FQuat::Identity;
	}

	const FQuat FullRot = FQuat::FindBetweenNormals(NormFrom, NormTo);
	FVector Axis = FVector::UpVector;
	float FullAngle = 0.0f;
	FullRot.ToAxisAndAngle(Axis, FullAngle);
	if (Axis.IsNearlyZero() || FullAngle < KINDA_SMALL_NUMBER)
	{
		return FQuat::Identity;
	}

	return FQuat(Axis.GetSafeNormal(), FMath::DegreesToRadians(Degrees));
}

bool FATCharacterAnimInstanceProxy::Evaluate(FPoseContext& Output)
{
	Output.ResetToRefPose();

	const FBoneContainer& BoneContainer = Output.Pose.GetBoneContainer();
	auto FindBone = [&BoneContainer](const FName& BoneName) -> FCompactPoseBoneIndex
	{
		const int32 MeshIdx = BoneContainer.GetPoseBoneIndexForBoneName(BoneName);
		return (MeshIdx != INDEX_NONE)
			? BoneContainer.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIdx))
			: FCompactPoseBoneIndex(INDEX_NONE);
	};

	const FCompactPoseBoneIndex HipsIdx = FindBone(ATProceduralAnimNames::Hips);
	const FCompactPoseBoneIndex SpineIdx = FindBone(ATProceduralAnimNames::Spine);
	const FCompactPoseBoneIndex Spine1Idx = FindBone(ATProceduralAnimNames::Spine1);
	const FCompactPoseBoneIndex Spine2Idx = FindBone(ATProceduralAnimNames::Spine2);
	const FCompactPoseBoneIndex NeckIdx = FindBone(ATProceduralAnimNames::Neck);
	const FCompactPoseBoneIndex HeadIdx = FindBone(ATProceduralAnimNames::Head);
	const FCompactPoseBoneIndex LeftShoulderIdx = FindBone(ATProceduralAnimNames::LeftShoulder);
	const FCompactPoseBoneIndex LeftArmIdx = FindBone(ATProceduralAnimNames::LeftArm);
	const FCompactPoseBoneIndex LeftForeArmIdx = FindBone(ATProceduralAnimNames::LeftForeArm);
	const FCompactPoseBoneIndex LeftHandIdx = FindBone(ATProceduralAnimNames::LeftHand);
	const FCompactPoseBoneIndex RightShoulderIdx = FindBone(ATProceduralAnimNames::RightShoulder);
	const FCompactPoseBoneIndex RightArmIdx = FindBone(ATProceduralAnimNames::RightArm);
	const FCompactPoseBoneIndex RightForeArmIdx = FindBone(ATProceduralAnimNames::RightForeArm);
	const FCompactPoseBoneIndex RightHandIdx = FindBone(ATProceduralAnimNames::RightHand);
	const FCompactPoseBoneIndex LeftUpLegIdx = FindBone(ATProceduralAnimNames::LeftUpLeg);
	const FCompactPoseBoneIndex LeftLegIdx = FindBone(ATProceduralAnimNames::LeftLeg);
	const FCompactPoseBoneIndex LeftFootIdx = FindBone(ATProceduralAnimNames::LeftFoot);
	const FCompactPoseBoneIndex LeftToeIdx = FindBone(ATProceduralAnimNames::LeftToeBase);
	const FCompactPoseBoneIndex RightUpLegIdx = FindBone(ATProceduralAnimNames::RightUpLeg);
	const FCompactPoseBoneIndex RightLegIdx = FindBone(ATProceduralAnimNames::RightLeg);
	const FCompactPoseBoneIndex RightFootIdx = FindBone(ATProceduralAnimNames::RightFoot);

	if (!HipsIdx.IsValid() || !LeftArmIdx.IsValid() || !RightArmIdx.IsValid())
	{
		return true;
	}

	FCSPose<FCompactPose> CSPose;
	CSPose.InitPose(Output.Pose);

	auto GetCSLoc = [&CSPose](FCompactPoseBoneIndex Idx) -> FVector
	{
		return Idx.IsValid() ? CSPose.GetComponentSpaceTransform(Idx).GetLocation() : FVector::ZeroVector;
	};

	// Auto-detect anatomical axes in Component Space from the character's reference pose.
	FVector UpAxis = FVector::UpVector;
	if (HeadIdx.IsValid() && HipsIdx.IsValid())
	{
		const FVector TorsoDir = (GetCSLoc(HeadIdx) - GetCSLoc(HipsIdx)).GetSafeNormal();
		if (!TorsoDir.IsNearlyZero())
		{
			UpAxis = TorsoDir;
		}
	}

	FVector RightAxis = (GetCSLoc(RightArmIdx) - GetCSLoc(LeftArmIdx)).GetSafeNormal();
	if (RightAxis.IsNearlyZero())
	{
		RightAxis = FVector::RightVector;
	}
	RightAxis = (RightAxis - UpAxis * FVector::DotProduct(RightAxis, UpAxis)).GetSafeNormal();

	FVector ForwardAxis = FVector::CrossProduct(RightAxis, UpAxis).GetSafeNormal();
	if (LeftToeIdx.IsValid() && LeftFootIdx.IsValid())
	{
		const FVector ToeDir = GetCSLoc(LeftToeIdx) - GetCSLoc(LeftFootIdx);
		if (FVector::DotProduct(ForwardAxis, ToeDir) < 0.0f)
		{
			ForwardAxis = -ForwardAxis;
		}
	}

	auto ApplyCSDelta = [&Output, &CSPose](FCompactPoseBoneIndex Idx, const FQuat& DeltaCSRot, const FVector& DeltaCSTrans = FVector::ZeroVector)
	{
		if (!Idx.IsValid())
		{
			return;
		}

		const FCompactPoseBoneIndex ParentIdx = Output.Pose.GetParentBoneIndex(Idx);
		const FTransform ParentCS = ParentIdx.IsValid() ? CSPose.GetComponentSpaceTransform(ParentIdx) : FTransform::Identity;
		FTransform BoneCS = CSPose.GetComponentSpaceTransform(Idx);
		if (!DeltaCSRot.IsIdentity())
		{
			BoneCS.SetRotation((DeltaCSRot * BoneCS.GetRotation()).GetNormalized());
		}
		if (!DeltaCSTrans.IsNearlyZero())
		{
			BoneCS.AddToTranslation(DeltaCSTrans);
		}
		Output.Pose[Idx] = BoneCS.GetRelativeTransform(ParentCS);
	};

	auto RefreshCS = [&Output, &CSPose]()
	{
		CSPose.InitPose(Output.Pose);
	};

	const float SinPhase = FMath::Sin(WalkCyclePhase);
	const float CosPhase = FMath::Cos(WalkCyclePhase);
	const float IdleWeight = 1.0f - SpeedAlpha;
	const float BreathWave = FMath::Sin(IdleTime * 1.85f);
	const float SwayWave = FMath::Sin(IdleTime * 0.72f);

	// 1. Hips: subtle idle weight shift + walk vertical bob + airborne tuck
	const FVector HipsShift =
		RightAxis * (SwayWave * 1.1f * IdleWeight) +
		UpAxis * (FMath::Abs(SinPhase) * 2.8f * SpeedAlpha - 4.0f * AirAlpha);
	const FQuat HipsYaw = MakeRotToward(ForwardAxis, RightAxis, SinPhase * 3.5f * SpeedAlpha + SwayWave * 1.5f * IdleWeight);
	ApplyCSDelta(HipsIdx, HipsYaw, HipsShift);
	RefreshCS();

	// 2. Spine chain: breathing, forward locomotion lean, and counter-rotation
	const float SpineLeanDeg = (1.6f * BreathWave * IdleWeight) + (5.5f * SpeedAlpha) + (3.0f * AirAlpha) - (6.0f * LedgeAlpha);
	const float SpineCounterYawDeg = -SinPhase * 5.0f * SpeedAlpha + SwayWave * 1.2f * IdleWeight;

	ApplyCSDelta(SpineIdx, MakeRotToward(UpAxis, ForwardAxis, SpineLeanDeg * 0.35f) * MakeRotToward(ForwardAxis, RightAxis, SpineCounterYawDeg * 0.35f));
	RefreshCS();
	ApplyCSDelta(Spine1Idx, MakeRotToward(UpAxis, ForwardAxis, SpineLeanDeg * 0.35f) * MakeRotToward(ForwardAxis, RightAxis, SpineCounterYawDeg * 0.35f));
	RefreshCS();
	ApplyCSDelta(Spine2Idx, MakeRotToward(UpAxis, ForwardAxis, SpineLeanDeg * 0.30f) * MakeRotToward(ForwardAxis, RightAxis, SpineCounterYawDeg * 0.30f));
	RefreshCS();

	// 3. Neck & Head: follow player aim pitch + subtle alive idle look
	const float HeadYawSway = FMath::Sin(IdleTime * 0.53f) * 2.2f * IdleWeight;
	ApplyCSDelta(NeckIdx, MakeRotToward(ForwardAxis, UpAxis, AimPitchDeg * 0.38f));
	RefreshCS();
	ApplyCSDelta(HeadIdx, MakeRotToward(ForwardAxis, UpAxis, AimPitchDeg * 0.62f) * MakeRotToward(ForwardAxis, RightAxis, HeadYawSway));
	RefreshCS();

	// 4. Shoulders: subtle relaxed downward settle
	ApplyCSDelta(LeftShoulderIdx, MakeRotToward(-RightAxis, -UpAxis, 5.0f - 10.0f * LedgeAlpha));
	ApplyCSDelta(RightShoulderIdx, MakeRotToward(RightAxis, -UpAxis, 5.0f - 10.0f * LedgeAlpha));
	RefreshCS();

	// 5. Upper Arms: bring out of Mixamo T-pose into natural relaxed stance, swing on walk, raise for walkie or ledge
	const float LeftArmSwingDeg = SinPhase * 22.0f * SpeedAlpha;
	const float RightArmSwingDeg = -SinPhase * 22.0f * SpeedAlpha;

	const float LeftLowerDeg = 71.0f - 18.0f * AirAlpha - 155.0f * LedgeAlpha;
	const FQuat LeftArmRot =
		MakeRotToward(-UpAxis, ForwardAxis, 6.0f + LeftArmSwingDeg) *
		MakeRotToward(-RightAxis, -UpAxis, LeftLowerDeg);
	ApplyCSDelta(LeftArmIdx, LeftArmRot);

	const float RightLowerDeg = (71.0f - 18.0f * AirAlpha - 155.0f * LedgeAlpha) * (1.0f - 0.12f * WalkieAlpha);
	const float RightForwardDeg = FMath::Lerp(6.0f + RightArmSwingDeg, 54.0f, WalkieAlpha);
	const float RightInwardDeg = 16.0f * WalkieAlpha;
	const FQuat RightArmRot =
		MakeRotToward(ForwardAxis, -RightAxis, RightInwardDeg) *
		MakeRotToward(-UpAxis, ForwardAxis, RightForwardDeg) *
		MakeRotToward(RightAxis, -UpAxis, RightLowerDeg);
	ApplyCSDelta(RightArmIdx, RightArmRot);
	RefreshCS();

	// 6. Forearms: read actual post-upper-arm bone direction so elbow bend is always anatomically forward/upward
	if (LeftForeArmIdx.IsValid() && LeftHandIdx.IsValid())
	{
		const FVector LeftForeDir = (GetCSLoc(LeftHandIdx) - GetCSLoc(LeftForeArmIdx)).GetSafeNormal();
		const float LeftElbowDeg = 15.0f + 18.0f * FMath::Max(0.0f, SinPhase) * SpeedAlpha + 12.0f * AirAlpha + 20.0f * LedgeAlpha;
		ApplyCSDelta(LeftForeArmIdx, MakeRotToward(LeftForeDir, ForwardAxis, LeftElbowDeg));
	}

	if (RightForeArmIdx.IsValid() && RightHandIdx.IsValid())
	{
		const FVector RightForeDir = (GetCSLoc(RightHandIdx) - GetCSLoc(RightForeArmIdx)).GetSafeNormal();
		const float BaseElbowDeg = 15.0f + 18.0f * FMath::Max(0.0f, -SinPhase) * SpeedAlpha + 12.0f * AirAlpha + 20.0f * LedgeAlpha;
		const float RightElbowDeg = FMath::Lerp(BaseElbowDeg, 88.0f, WalkieAlpha);
		const FQuat TuckIn = MakeRotToward(ForwardAxis, -RightAxis, 14.0f * WalkieAlpha);
		ApplyCSDelta(RightForeArmIdx, TuckIn * MakeRotToward(RightForeDir, ForwardAxis, RightElbowDeg));
	}
	RefreshCS();

	// 7. Upper Legs: grounded stance + walk stride + jump/ledge tuck
	const float LeftHipDeg = -SinPhase * 28.0f * SpeedAlpha + 20.0f * AirAlpha + 22.0f * LedgeAlpha;
	const float RightHipDeg = SinPhase * 28.0f * SpeedAlpha + 10.0f * AirAlpha + 16.0f * LedgeAlpha;
	ApplyCSDelta(LeftUpLegIdx, MakeRotToward(-UpAxis, ForwardAxis, LeftHipDeg));
	ApplyCSDelta(RightUpLegIdx, MakeRotToward(-UpAxis, ForwardAxis, RightHipDeg));
	RefreshCS();

	// 8. Lower Legs (Knees): always bend backward relative to actual shin direction
	if (LeftLegIdx.IsValid() && LeftFootIdx.IsValid())
	{
		const FVector LeftShinDir = (GetCSLoc(LeftFootIdx) - GetCSLoc(LeftLegIdx)).GetSafeNormal();
		const float LeftKneeDeg = 3.5f + 42.0f * FMath::Max(0.0f, -CosPhase) * SpeedAlpha + 30.0f * AirAlpha + 32.0f * LedgeAlpha;
		ApplyCSDelta(LeftLegIdx, MakeRotToward(LeftShinDir, -ForwardAxis, LeftKneeDeg));
	}
	if (RightLegIdx.IsValid() && RightFootIdx.IsValid())
	{
		const FVector RightShinDir = (GetCSLoc(RightFootIdx) - GetCSLoc(RightLegIdx)).GetSafeNormal();
		const float RightKneeDeg = 3.5f + 42.0f * FMath::Max(0.0f, CosPhase) * SpeedAlpha + 22.0f * AirAlpha + 24.0f * LedgeAlpha;
		ApplyCSDelta(RightLegIdx, MakeRotToward(RightShinDir, -ForwardAxis, RightKneeDeg));
	}
	RefreshCS();

	// 9. Feet: counter-pitch slightly during walk so soles stay flat near contact
	ApplyCSDelta(LeftFootIdx, MakeRotToward(ForwardAxis, UpAxis, -SinPhase * 12.0f * SpeedAlpha - 14.0f * AirAlpha));
	ApplyCSDelta(RightFootIdx, MakeRotToward(ForwardAxis, UpAxis, SinPhase * 12.0f * SpeedAlpha - 10.0f * AirAlpha));

	return true;
}
