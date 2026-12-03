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
	float TargetStrafeAlpha = 0.0f;
	if (GroundSpeed > 15.0f)
	{
		const FVector MoveDir = HorizontalVel.GetSafeNormal();
		const float DotFwd = FVector::DotProduct(MoveDir, OwnerPlayer->GetActorForwardVector());
		const float DotRight = FVector::DotProduct(MoveDir, OwnerPlayer->GetActorRightVector());
		TargetForwardSign = (DotFwd < -0.25f) ? -1.0f : 1.0f;
		TargetStrafeAlpha = FMath::Clamp(DotRight * TargetSpeedAlpha, -1.0f, 1.0f);
	}
	SmoothedForwardSign = FMath::FInterpTo(SmoothedForwardSign, TargetForwardSign, ClampedDt, 12.0f);
	SmoothedStrafeAlpha = FMath::FInterpTo(SmoothedStrafeAlpha, TargetStrafeAlpha, ClampedDt, 10.0f);

	bIsFalling = CMC ? CMC->IsFalling() : false;
	SmoothedAirAlpha = FMath::FInterpTo(SmoothedAirAlpha, bIsFalling ? 1.0f : 0.0f, ClampedDt, 12.0f);

	const float RawLandAlpha = OwnerPlayer->GetLandingImpactAlpha();
	SmoothedLandingAlpha = FMath::FInterpTo(SmoothedLandingAlpha, RawLandAlpha, ClampedDt, 18.0f);
	LandingAlpha = SmoothedLandingAlpha;

	bInSteamTrap = OwnerPlayer->IsInSteamTrap();
	SmoothedSteamTrapAlpha = FMath::FInterpTo(SmoothedSteamTrapAlpha, bInSteamTrap ? 1.0f : 0.0f, ClampedDt, 8.0f);
	SteamTrapAlpha = SmoothedSteamTrapAlpha;

	const UATWalkieTalkieComponent* WalkieComp = OwnerPlayer->GetWalkieTalkieComponent();
	bIsTransmittingWalkie = WalkieComp ? WalkieComp->IsTransmitting() : false;
	SmoothedWalkieAlpha = FMath::FInterpTo(SmoothedWalkieAlpha, bIsTransmittingWalkie ? 1.0f : 0.0f, ClampedDt, 10.0f);

	bIsHangingOnLedge = OwnerPlayer->IsHangingOnLedge();
	SmoothedLedgeAlpha = FMath::FInterpTo(SmoothedLedgeAlpha, bIsHangingOnLedge ? 1.0f : 0.0f, ClampedDt, 10.0f);

	SmoothedLanternAlpha = FMath::FInterpTo(SmoothedLanternAlpha, OwnerPlayer->IsLanternEnabled() ? 1.0f : 0.0f, ClampedDt, 9.0f);
	SmoothedInteractAlpha = FMath::FInterpTo(SmoothedInteractAlpha, OwnerPlayer->GetInteractGestureAlpha(), ClampedDt, 16.0f);

	const float CurrentActorYaw = OwnerPlayer->GetActorRotation().Yaw;
	float TargetHeadYawLead = 0.0f;
	if (bHasPrevActorYaw && ClampedDt > KINDA_SMALL_NUMBER)
	{
		const float YawRateDeg = FRotator::NormalizeAxis(CurrentActorYaw - PrevActorYaw) / ClampedDt;
		TargetHeadYawLead = FMath::Clamp(YawRateDeg * 0.08f, -18.0f, 18.0f);
	}
	PrevActorYaw = CurrentActorYaw;
	bHasPrevActorYaw = true;
	SmoothedHeadYawLeadDeg = FMath::FInterpTo(SmoothedHeadYawLeadDeg, TargetHeadYawLead, ClampedDt, 8.0f);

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
	Proxy.LandingAlpha = SmoothedLandingAlpha;
	Proxy.SteamTrapAlpha = SmoothedSteamTrapAlpha;
	Proxy.WalkieAlpha = SmoothedWalkieAlpha;
	Proxy.LedgeAlpha = SmoothedLedgeAlpha;
	Proxy.AimPitchDeg = AimPitchDeg;
	Proxy.StrafeAlpha = SmoothedStrafeAlpha;
	Proxy.LanternAlpha = SmoothedLanternAlpha;
	Proxy.InteractAlpha = SmoothedInteractAlpha;
	Proxy.HeadYawLeadDeg = SmoothedHeadYawLeadDeg;
}

void FATCharacterAnimInstanceProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
}

static FVector ComputeBoneCSLocationFast(const FCompactPose& Pose, FCompactPoseBoneIndex Idx)
{
	if (!Idx.IsValid())
	{
		return FVector::ZeroVector;
	}

	FCompactPoseBoneIndex Chain[32];
	int32 Depth = 0;
	for (FCompactPoseBoneIndex Cur = Idx; Cur.IsValid() && Depth < 32; Cur = Pose.GetParentBoneIndex(Cur))
	{
		Chain[Depth++] = Cur;
	}

	FTransform Acc = FTransform::Identity;
	for (int32 i = Depth - 1; i >= 0; --i)
	{
		Acc = Pose[Chain[i]] * Acc;
	}
	return Acc.GetLocation();
}

static FTransform ComputeBoneCSTransformFast(const FCompactPose& Pose, FCompactPoseBoneIndex Idx)
{
	if (!Idx.IsValid())
	{
		return FTransform::Identity;
	}

	FCompactPoseBoneIndex Chain[32];
	int32 Depth = 0;
	for (FCompactPoseBoneIndex Cur = Idx; Cur.IsValid() && Depth < 32; Cur = Pose.GetParentBoneIndex(Cur))
	{
		Chain[Depth++] = Cur;
	}

	FTransform Acc = FTransform::Identity;
	for (int32 i = Depth - 1; i >= 0; --i)
	{
		Acc = Pose[Chain[i]] * Acc;
	}
	return Acc;
}

void FATCharacterAnimInstanceProxy::EnsureBoneCache(const FPoseContext& Output)
{
	const FBoneContainer& BoneContainer = Output.Pose.GetBoneContainer();
	const uint16 Serial = BoneContainer.GetSerialNumber();
	if (CachedBoneSerial == Serial && Serial != 0)
	{
		return;
	}

	CachedBoneSerial = Serial;
	auto FindBone = [&BoneContainer](const FName& BoneName) -> FCompactPoseBoneIndex
	{
		const int32 MeshIdx = BoneContainer.GetPoseBoneIndexForBoneName(BoneName);
		return (MeshIdx != INDEX_NONE)
			? BoneContainer.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIdx))
			: FCompactPoseBoneIndex(INDEX_NONE);
	};

	HipsIdx = FindBone(ATProceduralAnimNames::Hips);
	SpineIdx = FindBone(ATProceduralAnimNames::Spine);
	Spine1Idx = FindBone(ATProceduralAnimNames::Spine1);
	Spine2Idx = FindBone(ATProceduralAnimNames::Spine2);
	NeckIdx = FindBone(ATProceduralAnimNames::Neck);
	HeadIdx = FindBone(ATProceduralAnimNames::Head);
	LeftShoulderIdx = FindBone(ATProceduralAnimNames::LeftShoulder);
	LeftArmIdx = FindBone(ATProceduralAnimNames::LeftArm);
	LeftForeArmIdx = FindBone(ATProceduralAnimNames::LeftForeArm);
	LeftHandIdx = FindBone(ATProceduralAnimNames::LeftHand);
	RightShoulderIdx = FindBone(ATProceduralAnimNames::RightShoulder);
	RightArmIdx = FindBone(ATProceduralAnimNames::RightArm);
	RightForeArmIdx = FindBone(ATProceduralAnimNames::RightForeArm);
	RightHandIdx = FindBone(ATProceduralAnimNames::RightHand);
	LeftUpLegIdx = FindBone(ATProceduralAnimNames::LeftUpLeg);
	LeftLegIdx = FindBone(ATProceduralAnimNames::LeftLeg);
	LeftFootIdx = FindBone(ATProceduralAnimNames::LeftFoot);
	LeftToeIdx = FindBone(ATProceduralAnimNames::LeftToeBase);
	RightUpLegIdx = FindBone(ATProceduralAnimNames::RightUpLeg);
	RightLegIdx = FindBone(ATProceduralAnimNames::RightLeg);
	RightFootIdx = FindBone(ATProceduralAnimNames::RightFoot);

	// Cache anatomical reference axes once per LOD/skeleton build instead of recomputing every frame.
	CachedUpAxis = FVector::UpVector;
	if (HeadIdx.IsValid() && HipsIdx.IsValid())
	{
		const FVector TorsoDir = (ComputeBoneCSLocationFast(Output.Pose, HeadIdx) - ComputeBoneCSLocationFast(Output.Pose, HipsIdx)).GetSafeNormal();
		if (!TorsoDir.IsNearlyZero())
		{
			CachedUpAxis = TorsoDir;
		}
	}

	CachedRightAxis = FVector::RightVector;
	if (LeftArmIdx.IsValid() && RightArmIdx.IsValid())
	{
		const FVector ShoulderSpan = (ComputeBoneCSLocationFast(Output.Pose, RightArmIdx) - ComputeBoneCSLocationFast(Output.Pose, LeftArmIdx)).GetSafeNormal();
		if (!ShoulderSpan.IsNearlyZero())
		{
			CachedRightAxis = ShoulderSpan;
		}
	}
	CachedRightAxis = (CachedRightAxis - CachedUpAxis * FVector::DotProduct(CachedRightAxis, CachedUpAxis)).GetSafeNormal();

	CachedForwardAxis = FVector::CrossProduct(CachedRightAxis, CachedUpAxis).GetSafeNormal();
	if (LeftToeIdx.IsValid() && LeftFootIdx.IsValid())
	{
		const FVector ToeDir = ComputeBoneCSLocationFast(Output.Pose, LeftToeIdx) - ComputeBoneCSLocationFast(Output.Pose, LeftFootIdx);
		if (FVector::DotProduct(CachedForwardAxis, ToeDir) < 0.0f)
		{
			CachedForwardAxis = -CachedForwardAxis;
		}
	}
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
	EnsureBoneCache(Output);

	if (!HipsIdx.IsValid() || !LeftArmIdx.IsValid() || !RightArmIdx.IsValid())
	{
		return true;
	}

	const FVector& UpAxis = CachedUpAxis;
	const FVector& RightAxis = CachedRightAxis;
	const FVector& ForwardAxis = CachedForwardAxis;

	auto ApplyCSDelta = [&Output](FCompactPoseBoneIndex Idx, const FQuat& DeltaCSRot, const FVector& DeltaCSTrans = FVector::ZeroVector)
	{
		if (!Idx.IsValid())
		{
			return;
		}

		const FCompactPoseBoneIndex ParentIdx = Output.Pose.GetParentBoneIndex(Idx);
		const FTransform ParentCS = ParentIdx.IsValid() ? ComputeBoneCSTransformFast(Output.Pose, ParentIdx) : FTransform::Identity;
		FTransform BoneCS = Output.Pose[Idx] * ParentCS;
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

	const float SinPhase = FMath::Sin(WalkCyclePhase);
	const float CosPhase = FMath::Cos(WalkCyclePhase);
	const float IdleWeight = 1.0f - SpeedAlpha;
	const float BreathWave = FMath::Sin(IdleTime * 1.85f);
	const float SwayWave = FMath::Sin(IdleTime * 0.72f);
	const float TrapTremor = FMath::Sin(IdleTime * 22.0f) * SteamTrapAlpha;
	const float EffectiveLantern = LanternAlpha * (1.0f - LedgeAlpha) * (1.0f - SteamTrapAlpha);
	const float EffectiveInteract = InteractAlpha * (1.0f - LedgeAlpha) * (1.0f - WalkieAlpha * 0.65f);

	// 1. Hips: idle weight shift + walk bob + strafe + airborne tuck + landing crouch dip
	const FVector HipsShift =
		RightAxis * (SwayWave * 1.1f * IdleWeight + StrafeAlpha * 1.8f + TrapTremor * 0.8f) +
		UpAxis * (FMath::Abs(SinPhase) * 2.8f * SpeedAlpha - 4.0f * AirAlpha - 8.5f * LandingAlpha - 3.0f * SteamTrapAlpha);
	const FQuat HipsYaw =
		MakeRotToward(ForwardAxis, RightAxis, SinPhase * 3.5f * SpeedAlpha + SwayWave * 1.5f * IdleWeight) *
		MakeRotToward(UpAxis, RightAxis, StrafeAlpha * 2.2f);
	ApplyCSDelta(HipsIdx, HipsYaw, HipsShift);

	// 2. Spine chain: breathing, forward locomotion lean, landing compression, steam-trap choking hunch
	const float SpineLeanDeg =
		(1.8f * BreathWave * IdleWeight) +
		(5.5f * SpeedAlpha) +
		(3.0f * AirAlpha) +
		(7.0f * LandingAlpha) +
		(18.0f * SteamTrapAlpha) -
		(6.0f * LedgeAlpha) +
		(7.0f * EffectiveInteract);
	const float SpineCounterYawDeg = -SinPhase * 5.0f * SpeedAlpha + SwayWave * 1.2f * IdleWeight + TrapTremor * 3.5f;
	const float SpineBankDeg = StrafeAlpha * 2.3f;

	ApplyCSDelta(SpineIdx,
		MakeRotToward(UpAxis, ForwardAxis, SpineLeanDeg * 0.35f) *
		MakeRotToward(UpAxis, RightAxis, SpineBankDeg * 0.40f) *
		MakeRotToward(ForwardAxis, RightAxis, SpineCounterYawDeg * 0.35f));
	ApplyCSDelta(Spine1Idx,
		MakeRotToward(UpAxis, ForwardAxis, SpineLeanDeg * 0.35f) *
		MakeRotToward(UpAxis, RightAxis, SpineBankDeg * 0.60f) *
		MakeRotToward(ForwardAxis, RightAxis, SpineCounterYawDeg * 0.35f));
	ApplyCSDelta(Spine2Idx,
		MakeRotToward(UpAxis, ForwardAxis, SpineLeanDeg * 0.30f) *
		MakeRotToward(ForwardAxis, RightAxis, SpineCounterYawDeg * 0.30f));

	// 3. Neck & Head: player aim pitch + turn yaw lead + idle look + walkie collar tilt + steam trap cough dip
	const float HeadYawSway = FMath::Sin(IdleTime * 0.53f) * 2.4f * IdleWeight + HeadYawLeadDeg + TrapTremor * 4.0f;
	const float WalkieHeadDipDeg = -5.0f * WalkieAlpha - 8.0f * SteamTrapAlpha;
	const float WalkieHeadTiltDeg = 7.5f * WalkieAlpha;
	ApplyCSDelta(NeckIdx, MakeRotToward(ForwardAxis, UpAxis, (AimPitchDeg + WalkieHeadDipDeg) * 0.38f));
	ApplyCSDelta(HeadIdx,
		MakeRotToward(ForwardAxis, UpAxis, (AimPitchDeg + WalkieHeadDipDeg) * 0.62f) *
		MakeRotToward(UpAxis, RightAxis, WalkieHeadTiltDeg) *
		MakeRotToward(ForwardAxis, RightAxis, HeadYawSway));

	// 4. Shoulders: downward settle + breathing lift + choking shoulder hunch
	const float ShoulderSettleDeg = 5.0f - (1.4f * BreathWave * IdleWeight) - 10.0f * LedgeAlpha - 12.0f * SteamTrapAlpha;
	ApplyCSDelta(LeftShoulderIdx, MakeRotToward(-RightAxis, -UpAxis, ShoulderSettleDeg - 5.0f * EffectiveLantern));
	ApplyCSDelta(RightShoulderIdx, MakeRotToward(RightAxis, -UpAxis, ShoulderSettleDeg - 4.0f * WalkieAlpha - 4.0f * EffectiveInteract));

	// 5. Upper Arms: stance, swing, lantern, walkie, interact, and steam-trap protective shielding
	const float LeftArmSwingDeg = SinPhase * 22.0f * SpeedAlpha * (1.0f - EffectiveLantern * 0.70f);
	const float RightArmSwingDeg = -SinPhase * 22.0f * SpeedAlpha;

	const float LeftLowerDeg = 71.0f - 18.0f * AirAlpha - 155.0f * LedgeAlpha - 16.0f * EffectiveLantern - 18.0f * SteamTrapAlpha;
	const float LeftForwardDeg = FMath::Lerp(6.0f + LeftArmSwingDeg, 48.0f, FMath::Max(EffectiveLantern, SteamTrapAlpha * 0.90f));
	const FQuat LeftArmRot =
		MakeRotToward(ForwardAxis, RightAxis, 18.0f * SteamTrapAlpha) *
		MakeRotToward(-UpAxis, ForwardAxis, LeftForwardDeg) *
		MakeRotToward(-RightAxis, -UpAxis, LeftLowerDeg);
	ApplyCSDelta(LeftArmIdx, LeftArmRot);

	const float RightLowerDeg = (71.0f - 18.0f * AirAlpha - 155.0f * LedgeAlpha) * (1.0f - 0.14f * WalkieAlpha) - 28.0f * EffectiveInteract - 18.0f * SteamTrapAlpha;
	const float RightBaseFwdDeg = 6.0f + RightArmSwingDeg + (52.0f * EffectiveInteract) + (44.0f * SteamTrapAlpha);
	const float RightForwardDeg = FMath::Lerp(RightBaseFwdDeg, 62.0f, WalkieAlpha);
	const float RightInwardDeg = 22.0f * FMath::Max(WalkieAlpha, SteamTrapAlpha) + 8.0f * EffectiveInteract;
	const FQuat RightArmRot =
		MakeRotToward(ForwardAxis, -RightAxis, RightInwardDeg) *
		MakeRotToward(-UpAxis, ForwardAxis, RightForwardDeg) *
		MakeRotToward(RightAxis, -UpAxis, RightLowerDeg);
	ApplyCSDelta(RightArmIdx, RightArmRot);

	// 6. Forearms: single-pass component-space look-up from updated upper arms
	if (LeftForeArmIdx.IsValid() && LeftHandIdx.IsValid())
	{
		const FVector LeftForeDir = (ComputeBoneCSLocationFast(Output.Pose, LeftHandIdx) - ComputeBoneCSLocationFast(Output.Pose, LeftForeArmIdx)).GetSafeNormal();
		const float BaseLeftElbowDeg = 15.0f + 18.0f * FMath::Max(0.0f, SinPhase) * SpeedAlpha + 12.0f * AirAlpha + 20.0f * LedgeAlpha;
		const float LeftElbowDeg = FMath::Lerp(BaseLeftElbowDeg, 72.0f, FMath::Max(EffectiveLantern * 0.8f, SteamTrapAlpha));
		ApplyCSDelta(LeftForeArmIdx, MakeRotToward(LeftForeDir, ForwardAxis, LeftElbowDeg));
	}

	if (RightForeArmIdx.IsValid() && RightHandIdx.IsValid())
	{
		const FVector RightForeDir = (ComputeBoneCSLocationFast(Output.Pose, RightHandIdx) - ComputeBoneCSLocationFast(Output.Pose, RightForeArmIdx)).GetSafeNormal();
		const float BaseElbowDeg = 15.0f + 18.0f * FMath::Max(0.0f, -SinPhase) * SpeedAlpha + 12.0f * AirAlpha + 20.0f * LedgeAlpha - 10.0f * EffectiveInteract;
		const float RightElbowDeg = FMath::Lerp(FMath::Max(6.0f, BaseElbowDeg), 96.0f, FMath::Max(WalkieAlpha, SteamTrapAlpha * 0.85f));
		const FQuat TuckIn = MakeRotToward(ForwardAxis, -RightAxis, 16.0f * FMath::Max(WalkieAlpha, SteamTrapAlpha));
		ApplyCSDelta(RightForeArmIdx, TuckIn * MakeRotToward(RightForeDir, ForwardAxis, RightElbowDeg));
	}

	// 7. Upper Legs: grounded stance + walk stride + strafe spread + jump/landing/ledge/trap flex
	const float LeftHipDeg = -SinPhase * 28.0f * SpeedAlpha + 20.0f * AirAlpha + 22.0f * LedgeAlpha + 14.0f * LandingAlpha + 8.0f * SteamTrapAlpha;
	const float RightHipDeg = SinPhase * 28.0f * SpeedAlpha + 10.0f * AirAlpha + 16.0f * LedgeAlpha + 14.0f * LandingAlpha + 8.0f * SteamTrapAlpha;
	const float StrafeLegSpreadDeg = StrafeAlpha * 7.5f;
	ApplyCSDelta(LeftUpLegIdx,
		MakeRotToward(-UpAxis, ForwardAxis, LeftHipDeg) *
		MakeRotToward(-UpAxis, -RightAxis, FMath::Max(0.0f, -StrafeLegSpreadDeg) + 1.5f));
	ApplyCSDelta(RightUpLegIdx,
		MakeRotToward(-UpAxis, ForwardAxis, RightHipDeg) *
		MakeRotToward(-UpAxis, RightAxis, FMath::Max(0.0f, StrafeLegSpreadDeg) + 1.5f));

	// 8. Lower Legs (Knees): bend backward relative to actual shin direction
	if (LeftLegIdx.IsValid() && LeftFootIdx.IsValid())
	{
		const FVector LeftShinDir = (ComputeBoneCSLocationFast(Output.Pose, LeftFootIdx) - ComputeBoneCSLocationFast(Output.Pose, LeftLegIdx)).GetSafeNormal();
		const float LeftKneeDeg = 3.5f + 42.0f * FMath::Max(0.0f, -CosPhase) * SpeedAlpha + 30.0f * AirAlpha + 32.0f * LedgeAlpha + 24.0f * LandingAlpha + 12.0f * SteamTrapAlpha;
		ApplyCSDelta(LeftLegIdx, MakeRotToward(LeftShinDir, -ForwardAxis, LeftKneeDeg));
	}
	if (RightLegIdx.IsValid() && RightFootIdx.IsValid())
	{
		const FVector RightShinDir = (ComputeBoneCSLocationFast(Output.Pose, RightFootIdx) - ComputeBoneCSLocationFast(Output.Pose, RightLegIdx)).GetSafeNormal();
		const float RightKneeDeg = 3.5f + 42.0f * FMath::Max(0.0f, CosPhase) * SpeedAlpha + 22.0f * AirAlpha + 24.0f * LedgeAlpha + 24.0f * LandingAlpha + 12.0f * SteamTrapAlpha;
		ApplyCSDelta(RightLegIdx, MakeRotToward(RightShinDir, -ForwardAxis, RightKneeDeg));
	}

	// 9. Feet: counter-pitch during walk/air/landing
	ApplyCSDelta(LeftFootIdx, MakeRotToward(ForwardAxis, UpAxis, -SinPhase * 12.0f * SpeedAlpha - 14.0f * AirAlpha - 8.0f * LandingAlpha));
	ApplyCSDelta(RightFootIdx, MakeRotToward(ForwardAxis, UpAxis, SinPhase * 12.0f * SpeedAlpha - 10.0f * AirAlpha - 8.0f * LandingAlpha));

	return true;
}
