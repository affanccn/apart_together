// Copyright Epic Games, Inc. All Rights Reserved.

#include "Characters/ATPlayerBase.h"
#include "Camera/CameraComponent.h"
#include "Characters/ATCharacterAnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerState.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "MyProject.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Interaction/ATInteractionComponent.h"
#include "Systems/Notebook/ATNotebookComponent.h"
#include "Systems/WalkieTalkie/ATWalkieTalkieComponent.h"
#include "TimerManager.h"

AATPlayerBase::AATPlayerBase() {
  PrimaryActorTick.bCanEverTick = true;
  PrimaryActorTick.bStartWithTickEnabled = false;
  bReplicates = true;
  SetReplicateMovement(true);

  GetCapsuleComponent()->InitCapsuleSize(34.0f, 96.0f);

  FirstPersonCamera =
      CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
  FirstPersonCamera->SetupAttachment(GetCapsuleComponent());
  FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
  FirstPersonCamera->bUsePawnControlRotation = true;

  LanternLight =
      CreateDefaultSubobject<USpotLightComponent>(TEXT("LanternLight"));
  LanternLight->SetupAttachment(FirstPersonCamera);
  LanternLight->SetRelativeLocation(FVector(15.0f, 0.0f, -8.0f));
  LanternLight->Intensity = 3500.0f;
  LanternLight->AttenuationRadius = 420.0f;
  LanternLight->InnerConeAngle = 18.0f;
  LanternLight->OuterConeAngle = 36.0f;
  LanternLight->LightColor = FColor(255, 200, 130, 255);
  LanternLight->bUseInverseSquaredFalloff = false;
  LanternLight->LightFalloffExponent = 2.0f;
  LanternLight->SetVisibility(false);

  // Third-person representation visible to the partner through glass and
  // multi-floor views
  GetMesh()->SetOwnerNoSee(true);
  GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -95.0f),
                                            FRotator(0.0f, -90.0f, 0.0f));
  GetMesh()->SetAnimationMode(EAnimationMode::AnimationBlueprint);
  GetMesh()->SetAnimInstanceClass(UATCharacterAnimInstance::StaticClass());
  GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

  GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
  GetCharacterMovement()->AirControl = 0.25f;
  GetCharacterMovement()->MaxWalkSpeed = 380.0f;
  GetCharacterMovement()->JumpZVelocity = 350.0f;

  InteractionComponent = CreateDefaultSubobject<UATInteractionComponent>(
      TEXT("InteractionComponent"));
  WalkieTalkieComponent = CreateDefaultSubobject<UATWalkieTalkieComponent>(
      TEXT("WalkieTalkieComponent"));
  NotebookComponent =
      CreateDefaultSubobject<UATNotebookComponent>(TEXT("NotebookComponent"));
}

EATPlayerRole AATPlayerBase::GetPlayerRole() const {
  if (DefaultCharacterRole != EATPlayerRole::None) {
    return DefaultCharacterRole;
  }

  if (const AATPlayerState *ATPS = GetPlayerState<AATPlayerState>()) {
    return ATPS->GetPlayerRole();
  }

  return EATPlayerRole::None;
}

void AATPlayerBase::SetupPlayerInputComponent(
    UInputComponent *PlayerInputComponent) {
  Super::SetupPlayerInputComponent(PlayerInputComponent);

  UEnhancedInputComponent *EnhancedInput =
      Cast<UEnhancedInputComponent>(PlayerInputComponent);
  if (!EnhancedInput) {
    return;
  }

  if (JumpAction) {
    EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this,
                              &ACharacter::Jump);
    EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this,
                              &ACharacter::StopJumping);
  }

  if (MoveAction) {
    EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this,
                              &AATPlayerBase::MoveInput);
  }

  if (LookAction) {
    EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this,
                              &AATPlayerBase::LookInput);
  }

  if (MouseLookAction) {
    EnhancedInput->BindAction(MouseLookAction, ETriggerEvent::Triggered, this,
                              &AATPlayerBase::LookInput);
  }
}

void AATPlayerBase::MoveInput(const FInputActionValue &Value) {
  const FVector2D MovementVector = Value.Get<FVector2D>();
  DoMove(MovementVector.X, MovementVector.Y);
}

void AATPlayerBase::LookInput(const FInputActionValue &Value) {
  const FVector2D LookAxisVector = Value.Get<FVector2D>();
  DoAim(LookAxisVector.X, LookAxisVector.Y);
}

void AATPlayerBase::BeginPlay() {
  Super::BeginPlay();

  if (USkeletalMeshComponent *MeshComp = GetMesh()) {
    if (MeshComp->GetAnimationMode() != EAnimationMode::AnimationBlueprint ||
        MeshComp->GetAnimClass() != UATCharacterAnimInstance::StaticClass()) {
      MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
      MeshComp->SetAnimInstanceClass(UATCharacterAnimInstance::StaticClass());
    }
    MeshComp->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
  }

  if (HasAuthority()) {
    const UWorld *World = GetWorld();
    const FString MapName = World ? World->GetMapName() : FString();
    if (MapName.Contains(TEXT("Ch03")) &&
        GetPlayerRole() == EATPlayerRole::Eiren) {
      SetLanternEnabledAuthority(true);
    }
  }

  OnRep_LanternEnabled();
}

void AATPlayerBase::EndPlay(const EEndPlayReason::Type EndPlayReason) {
  if (UWorld *World = GetWorld()) {
    World->GetTimerManager().ClearTimer(LedgeExhaustionTimerHandle);
  }
  Super::EndPlay(EndPlayReason);
}

void AATPlayerBase::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty> &OutLifetimeProps) const {
  Super::GetLifetimeReplicatedProps(OutLifetimeProps);

  DOREPLIFETIME(AATPlayerBase, bIsHangingOnLedge);
  DOREPLIFETIME(AATPlayerBase, LedgeHangStartServerTime);
  DOREPLIFETIME(AATPlayerBase, LedgeMaxStaminaSeconds);
  DOREPLIFETIME(AATPlayerBase, LedgeAnchorLocation);
  DOREPLIFETIME(AATPlayerBase, bLanternEnabled);
  DOREPLIFETIME(AATPlayerBase, bInSteamTrap);
  DOREPLIFETIME(AATPlayerBase, SteamTrapStartServerTime);
  DOREPLIFETIME(AATPlayerBase, SteamTrapMaxSeconds);
}

void AATPlayerBase::PossessedBy(AController *NewController) {
  Super::PossessedBy(NewController);

  if (NotebookComponent) {
    NotebookComponent->SyncFromPlayerStateAuthority();
  }
}

void AATPlayerBase::Jump() {
  if (bIsHangingOnLedge) {
    RequestReleaseLedge();
    return;
  }
  Super::Jump();
}

float AATPlayerBase::GetLedgeRemainingRatio() const {
  if (!bIsHangingOnLedge || LedgeHangStartServerTime < 0.0 ||
      LedgeMaxStaminaSeconds <= 0.0f) {
    return 1.0f;
  }

  const UWorld *World = GetWorld();
  const AATGameState *GS =
      World ? World->GetGameState<AATGameState>() : nullptr;
  const double Now =
      GS ? GS->GetAuthoritativeServerTime()
         : (World ? World->GetTimeSeconds() : LedgeHangStartServerTime);
  const double Elapsed = FMath::Max(0.0, Now - LedgeHangStartServerTime);
  return FMath::Clamp(
      1.0f - static_cast<float>(Elapsed /
                                static_cast<double>(LedgeMaxStaminaSeconds)),
      0.0f, 1.0f);
}

void AATPlayerBase::EnterLedgeHangAuthority(const FVector &AnchorWorldLocation,
                                            float CustomMaxStaminaSeconds) {
  if (!HasAuthority()) {
    return;
  }

  if (CustomMaxStaminaSeconds > 0.0f) {
    LedgeMaxStaminaSeconds = CustomMaxStaminaSeconds;
  }

  UWorld *World = GetWorld();
  const AATGameState *GS =
      World ? World->GetGameState<AATGameState>() : nullptr;

  LedgeAnchorLocation = AnchorWorldLocation;
  LedgeHangStartServerTime = GS ? GS->GetAuthoritativeServerTime()
                                : (World ? World->GetTimeSeconds() : 0.0);
  bIsHangingOnLedge = true;

  SetActorLocation(LedgeAnchorLocation, false, nullptr,
                   ETeleportType::TeleportPhysics);
  if (UCharacterMovementComponent *CMC = GetCharacterMovement()) {
    CMC->StopMovementImmediately();
    CMC->SetMovementMode(MOVE_None);
  }

  if (World) {
    World->GetTimerManager().ClearTimer(LedgeExhaustionTimerHandle);
    World->GetTimerManager().SetTimer(LedgeExhaustionTimerHandle, this,
                                      &AATPlayerBase::OnLedgeStaminaExhausted,
                                      FMath::Max(1.0f, LedgeMaxStaminaSeconds),
                                      false);
  }

  OnRep_IsHangingOnLedge();
}

void AATPlayerBase::ForceExitLedgeHangAuthority(bool bDroppedByExhaustion) {
  if (!HasAuthority() || !bIsHangingOnLedge) {
    return;
  }

  if (UWorld *World = GetWorld()) {
    World->GetTimerManager().ClearTimer(LedgeExhaustionTimerHandle);
  }

  bIsHangingOnLedge = false;
  LedgeHangStartServerTime = -1.0;

  if (UCharacterMovementComponent *CMC = GetCharacterMovement()) {
    CMC->SetMovementMode(MOVE_Falling);
    if (bDroppedByExhaustion) {
      CMC->Velocity = FVector(0.0f, 0.0f, -200.0f);
    }
  }

  OnRep_IsHangingOnLedge();
}

void AATPlayerBase::OnLedgeStaminaExhausted() {
  ForceExitLedgeHangAuthority(true);
}

void AATPlayerBase::RequestReleaseLedge() {
  if (!IsLocallyControlled() || !bIsHangingOnLedge) {
    return;
  }

  Server_ReleaseLedge();
}

void AATPlayerBase::Server_ReleaseLedge_Implementation() {
  ForceExitLedgeHangAuthority(false);
}

void AATPlayerBase::OnRep_IsHangingOnLedge() {
  SetActorTickEnabled(bIsHangingOnLedge || bInSteamTrap);
  if (!bIsHangingOnLedge && !bInSteamTrap && FirstPersonCamera) {
    FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
    FirstPersonCamera->SetRelativeRotation(FRotator::ZeroRotator);
  }
}

void AATPlayerBase::SetLanternEnabledAuthority(bool bEnable) {
  if (!HasAuthority() || bLanternEnabled == bEnable) {
    return;
  }

  bLanternEnabled = bEnable;
  OnRep_LanternEnabled();
}

void AATPlayerBase::ToggleLantern() {
  if (!IsLocallyControlled()) {
    return;
  }

  Server_ToggleLantern();
}

void AATPlayerBase::Server_ToggleLantern_Implementation() {
  SetLanternEnabledAuthority(!bLanternEnabled);
}

void AATPlayerBase::OnRep_LanternEnabled() {
  if (LanternLight) {
    LanternLight->SetVisibility(bLanternEnabled);
  }
}

void AATPlayerBase::SetSteamTrapTensionAuthority(bool bActive,
                                                 float MaxSeconds) {
  if (!HasAuthority()) {
    return;
  }

  if (bActive && MaxSeconds > 0.0f) {
    SteamTrapMaxSeconds = MaxSeconds;
  }

  const UWorld *World = GetWorld();
  const AATGameState *GS =
      World ? World->GetGameState<AATGameState>() : nullptr;

  bInSteamTrap = bActive;
  SteamTrapStartServerTime =
      bActive ? (GS ? GS->GetAuthoritativeServerTime()
                    : (World ? World->GetTimeSeconds() : 0.0))
              : -1.0;

  OnRep_InSteamTrap();
}

void AATPlayerBase::OnRep_InSteamTrap() {
  SetActorTickEnabled(bIsHangingOnLedge || bInSteamTrap);
  if (!bInSteamTrap && !bIsHangingOnLedge && FirstPersonCamera) {
    FirstPersonCamera->SetRelativeLocation(FVector(0.0f, 0.0f, 64.0f));
    FirstPersonCamera->SetRelativeRotation(FRotator::ZeroRotator);
  }
}

void AATPlayerBase::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);

  if (bIsHangingOnLedge && IsLocallyControlled() && FirstPersonCamera) {
    const float Remaining = GetLedgeRemainingRatio();
    const float Fatigue = 1.0f - Remaining;
    const double TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

    const float ShakeAmp = FMath::Lerp(0.35f, 3.2f, Fatigue * Fatigue);
    const float RollAmp = FMath::Lerp(0.25f, 2.4f, Fatigue);
    const float OffsetY = FMath::Sin(TimeSec * 23.0) * ShakeAmp;
    const float OffsetZ = FMath::Cos(TimeSec * 31.0) * (ShakeAmp * 0.75f);
    const float RollDeg = FMath::Sin(TimeSec * 14.5) * RollAmp;

    FirstPersonCamera->SetRelativeLocation(
        FVector(0.0f, OffsetY, 64.0f + OffsetZ));
    FirstPersonCamera->SetRelativeRotation(FRotator(0.0f, 0.0f, RollDeg));

    const float PulseInterval = FMath::Lerp(3.2f, 0.85f, Fatigue);
    if (LedgeStrainSound &&
        (TimeSec - LastStrainSoundLocalTime) >= PulseInterval) {
      LastStrainSoundLocalTime = TimeSec;
      UGameplayStatics::PlaySound2D(this, LedgeStrainSound,
                                    FMath::Lerp(0.45f, 1.0f, Fatigue));
    }
  } else if (bInSteamTrap && IsLocallyControlled() && FirstPersonCamera) {
    const UWorld *World = GetWorld();
    const AATGameState *GS =
        World ? World->GetGameState<AATGameState>() : nullptr;
    const double Now = GS ? GS->GetAuthoritativeServerTime()
                          : (World ? World->GetTimeSeconds() : 0.0);
    const double Elapsed = (SteamTrapStartServerTime >= 0.0)
                               ? FMath::Max(0.0, Now - SteamTrapStartServerTime)
                               : 0.0;
    const float SafeMax = FMath::Max(1.0f, SteamTrapMaxSeconds);
    const float Fatigue = FMath::Clamp(
        static_cast<float>(Elapsed / static_cast<double>(SafeMax)), 0.0f, 1.0f);

    const float PitchAmp = FMath::Lerp(0.20f, 2.20f, Fatigue);
    const float RollAmp = FMath::Lerp(0.15f, 1.80f, Fatigue);
    const double TimeSec = World ? World->GetTimeSeconds() : 0.0;

    const float PitchDeg = FMath::Sin(TimeSec * 11.5) * PitchAmp;
    const float RollDeg = FMath::Cos(TimeSec * 15.0) * RollAmp;
    const float SwayY =
        FMath::Sin(TimeSec * 9.0) * FMath::Lerp(0.25f, 1.6f, Fatigue);

    FirstPersonCamera->SetRelativeLocation(FVector(0.0f, SwayY, 64.0f));
    FirstPersonCamera->SetRelativeRotation(FRotator(PitchDeg, 0.0f, RollDeg));

    const float PulseInterval = FMath::Lerp(2.2f, 0.50f, Fatigue);
    if (SteamTrapPulseSound &&
        (TimeSec - LastSteamPulseLocalTime) >= PulseInterval) {
      LastSteamPulseLocalTime = TimeSec;
      UGameplayStatics::PlaySound2D(this, SteamTrapPulseSound,
                                    FMath::Lerp(0.40f, 1.0f, Fatigue));
    }
  }
}

void AATPlayerBase::DoMove(float Right, float Forward) {
  if (bIsHangingOnLedge) {
    return;
  }

  if (GetController()) {
    AddMovementInput(GetActorRightVector(), Right);
    AddMovementInput(GetActorForwardVector(), Forward);
  }
}

void AATPlayerBase::DoAim(float Yaw, float Pitch) {
  if (GetController()) {
    AddControllerYawInput(Yaw);
    AddControllerPitchInput(Pitch);
  }
}
