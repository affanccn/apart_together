// Copyright Epic Games, Inc. All Rights Reserved.

#include "Characters/ATPlayerBase.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Characters/ATCharacterAnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Core/ATPlayerState.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "MyProject.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "Systems/Audio/ATAudioSubsystem.h"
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

  PartnerPresenceLight =
      CreateDefaultSubobject<UPointLightComponent>(TEXT("PartnerPresenceLight"));
  PartnerPresenceLight->SetupAttachment(GetCapsuleComponent());
  PartnerPresenceLight->SetRelativeLocation(FVector(0.0f, 0.0f, 30.0f));
  PartnerPresenceLight->Intensity = 3.2f;
  PartnerPresenceLight->AttenuationRadius = 260.0f;
  PartnerPresenceLight->bUseInverseSquaredFalloff = false;
  PartnerPresenceLight->LightFalloffExponent = 2.0f;
  PartnerPresenceLight->CastShadows = false;
  PartnerPresenceLight->bAffectsWorld = true;
  PartnerPresenceLight->SetVisibility(false);

  WalkieBeaconLight =
      CreateDefaultSubobject<UPointLightComponent>(TEXT("WalkieBeaconLight"));
  WalkieBeaconLight->SetupAttachment(GetCapsuleComponent());
  WalkieBeaconLight->SetRelativeLocation(FVector(22.0f, 16.0f, 48.0f));
  WalkieBeaconLight->Intensity = 0.0f;
  WalkieBeaconLight->AttenuationRadius = 110.0f;
  WalkieBeaconLight->bUseInverseSquaredFalloff = false;
  WalkieBeaconLight->LightFalloffExponent = 2.0f;
  WalkieBeaconLight->CastShadows = false;
  WalkieBeaconLight->LightColor = FColor(120, 255, 175, 255);
  WalkieBeaconLight->SetVisibility(false);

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
                              &AATPlayerBase::MouseLookInput);
  }
}

void AATPlayerBase::MoveInput(const FInputActionValue &Value) {
  const FVector2D MovementVector = Value.Get<FVector2D>();
  DoMove(MovementVector.X, MovementVector.Y);
}

void AATPlayerBase::LookInput(const FInputActionValue &Value) {
  const FVector2D LookAxisVector = Value.Get<FVector2D>();
  const float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
  DoAim(LookAxisVector.X * DeltaTime * 95.0f, LookAxisVector.Y * DeltaTime * 95.0f);
}

void AATPlayerBase::MouseLookInput(const FInputActionValue &Value) {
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
      bLanternBatteryDrainEnabled = true;
      LanternBattery = MaxLanternBattery;
      SetLanternEnabledAuthority(true);
    }
  }

  if (WalkieTalkieComponent) {
    WalkieTalkieComponent->OnTransmittingChanged.AddDynamic(
        this, &AATPlayerBase::HandleWalkieTransmittingChanged);
  }

  OnRep_LanternEnabled();
  OnRep_LanternBattery();
  bLanternAudioInitialized = true;
  UpdatePartnerPresenceVisuals();
  RefreshActorTickState();
}

void AATPlayerBase::EndPlay(const EEndPlayReason::Type EndPlayReason) {
  if (WalkieTalkieComponent) {
    WalkieTalkieComponent->OnTransmittingChanged.RemoveDynamic(
        this, &AATPlayerBase::HandleWalkieTransmittingChanged);
  }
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
  DOREPLIFETIME(AATPlayerBase, bLanternEnabled);
  DOREPLIFETIME(AATPlayerBase, LanternBattery);
  DOREPLIFETIME(AATPlayerBase, bLanternBatteryDrainEnabled);
  DOREPLIFETIME(AATPlayerBase, CarriedItemId);
  DOREPLIFETIME(AATPlayerBase, CarriedItemLabel);
  DOREPLIFETIME(AATPlayerBase, bInSteamTrap);
  DOREPLIFETIME(AATPlayerBase, SteamTrapStartServerTime);
  DOREPLIFETIME(AATPlayerBase, SteamTrapMaxSeconds);
}

void AATPlayerBase::PossessedBy(AController *NewController) {
  Super::PossessedBy(NewController);

  if (NotebookComponent) {
    NotebookComponent->SyncFromPlayerStateAuthority();
  }
  UpdatePartnerPresenceVisuals();
  RefreshActorTickState();
}

void AATPlayerBase::OnRep_Controller() {
  Super::OnRep_Controller();
  UpdatePartnerPresenceVisuals();
  RefreshActorTickState();
}

void AATPlayerBase::RefreshActorTickState() {
  const bool bTransmitting =
      WalkieTalkieComponent && WalkieTalkieComponent->IsTransmitting();
  const bool bDrainBatteryOnServer =
      HasAuthority() && bLanternBatteryDrainEnabled && bLanternEnabled;
  SetActorTickEnabled(bIsHangingOnLedge || bInSteamTrap || IsLocallyControlled() ||
                      bTransmitting || bDrainBatteryOnServer);
}

void AATPlayerBase::HandleWalkieTransmittingChanged(bool bTransmitting) {
  RefreshActorTickState();
  if (WalkieBeaconLight) {
    WalkieBeaconLight->SetVisibility(bTransmitting && !IsLocallyControlled());
  }
}

void AATPlayerBase::UpdatePartnerPresenceVisuals() {
  const bool bShowRemotePresence = !IsLocallyControlled();
  if (PartnerPresenceLight) {
    const FColor RoleColor = (GetPlayerRole() == EATPlayerRole::Kael)
                                 ? FColor(140, 210, 255, 255)
                                 : FColor(255, 200, 128, 255);
    PartnerPresenceLight->SetLightColor(RoleColor);
    PartnerPresenceLight->SetIntensity(bLanternEnabled ? 5.5f : 3.2f);
    PartnerPresenceLight->SetVisibility(bShowRemotePresence);
  }
}

void AATPlayerBase::TriggerLocalInteractKick() {
  if (IsLocallyControlled()) {
    InteractKickAlpha = 1.0f;
  }
}

void AATPlayerBase::Multicast_PlayInteractGesture_Implementation() {
  if (const UWorld *World = GetWorld()) {
    LastInteractGestureWorldTime = World->GetTimeSeconds();
  }
}

float AATPlayerBase::GetInteractGestureAlpha() const {
  const UWorld *World = GetWorld();
  if (!World || LastInteractGestureWorldTime < 0.0) {
    return 0.0f;
  }

  const double Elapsed = World->GetTimeSeconds() - LastInteractGestureWorldTime;
  if (Elapsed < 0.0 || Elapsed > 0.45) {
    return 0.0f;
  }

  return FMath::Sin(UE_PI * static_cast<float>(Elapsed / 0.45));
}

void AATPlayerBase::Landed(const FHitResult &Hit) {
  Super::Landed(Hit);

  if (const UWorld *World = GetWorld()) {
    LastLandingWorldTime = World->GetTimeSeconds();
    const float FallSpeed = FMath::Max(0.0f, -GetVelocity().Z);
    LastLandingStrength = FMath::Clamp(FallSpeed / 550.0f, 0.25f, 1.0f);

    if (IsLocallyControlled() && FallSpeed > 260.0f) {
      const uint8 SurfaceType = DetectFootstepSurfaceType();
      const FVector FootLoc = GetActorLocation() - FVector(0.0f, 0.0f, 84.0f);
      const float Pitch = FMath::FRandRange(0.84f, 0.96f);
      const float Vol = FMath::Lerp(0.20f, 0.38f, LastLandingStrength);
      UATAudioSubsystem::PlayFootstep3D(this, SurfaceType, FootLoc, Vol, Pitch);
      Server_NotifyFootstep(FootLoc, SurfaceType, Pitch);
      if (AATPlayerController *ATPC = Cast<AATPlayerController>(GetController())) {
        ATPC->PlayRumble(FMath::Lerp(0.15f, 0.45f, LastLandingStrength), 0.14f);
      }
    }
  }
}

uint8 AATPlayerBase::DetectFootstepSurfaceType() const {
  const UWorld *World = GetWorld();
  if (!World) {
    return 0;
  }

  FHitResult Hit;
  FCollisionQueryParams Params(SCENE_QUERY_STAT(ATFootstepSurface), false, this);
  const FVector Start = GetActorLocation();
  const FVector End = Start - FVector(0.0f, 0.0f, 145.0f);
  if (!World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params)) {
    return 0;
  }

  FString SurfaceTokens;
  if (const UPrimitiveComponent *Comp = Hit.GetComponent()) {
    if (const UMaterialInterface *Mat = Comp->GetMaterial(0)) {
      SurfaceTokens += Mat->GetName().ToLower();
      SurfaceTokens += TEXT(" ");
    }
    SurfaceTokens += Comp->GetName().ToLower();
    SurfaceTokens += TEXT(" ");
  }
  if (const AActor *HitActor = Hit.GetActor()) {
    SurfaceTokens += HitActor->GetName().ToLower();
  }

  if (SurfaceTokens.Contains(TEXT("glass")) ||
      SurfaceTokens.Contains(TEXT("water")) ||
      SurfaceTokens.Contains(TEXT("crystal")) ||
      SurfaceTokens.Contains(TEXT("window"))) {
    return 3; // Glass
  }
  if (SurfaceTokens.Contains(TEXT("metal")) ||
      SurfaceTokens.Contains(TEXT("iron")) ||
      SurfaceTokens.Contains(TEXT("brass")) ||
      SurfaceTokens.Contains(TEXT("steel")) ||
      SurfaceTokens.Contains(TEXT("gear")) ||
      SurfaceTokens.Contains(TEXT("pipe")) ||
      SurfaceTokens.Contains(TEXT("rail")) ||
      SurfaceTokens.Contains(TEXT("grate")) ||
      SurfaceTokens.Contains(TEXT("bridge")) ||
      SurfaceTokens.Contains(TEXT("cabin")) ||
      SurfaceTokens.Contains(TEXT("cylinder"))) {
    return 1; // Metal
  }
  if (SurfaceTokens.Contains(TEXT("wood")) ||
      SurfaceTokens.Contains(TEXT("plank")) ||
      SurfaceTokens.Contains(TEXT("crate")) ||
      SurfaceTokens.Contains(TEXT("timber"))) {
    return 2; // Wood
  }

  return 0; // Stone / Default
}

void AATPlayerBase::Server_NotifyFootstep_Implementation(
    FVector_NetQuantize FootLocation, uint8 SurfaceType, float Pitch) {
  Multicast_PlayFootstep3D(FootLocation, SurfaceType, FMath::Clamp(Pitch, 0.7f, 1.4f));
}

void AATPlayerBase::Multicast_PlayFootstep3D_Implementation(
    FVector_NetQuantize FootLocation, uint8 SurfaceType, float Pitch) {
  if (!IsLocallyControlled()) {
    UATAudioSubsystem::PlayFootstep3D(this, SurfaceType, FootLocation, 0.24f, Pitch);
  }
}

float AATPlayerBase::GetLandingImpactAlpha() const {
  const UWorld *World = GetWorld();
  if (!World || LastLandingWorldTime < 0.0) {
    return 0.0f;
  }

  const double Elapsed = World->GetTimeSeconds() - LastLandingWorldTime;
  if (Elapsed < 0.0 || Elapsed > 0.32) {
    return 0.0f;
  }

  return FMath::Sin(UE_PI * static_cast<float>(Elapsed / 0.32)) * LastLandingStrength;
}

void AATPlayerBase::CalcCamera(float DeltaTime, FMinimalViewInfo &OutResult) {
  Super::CalcCamera(DeltaTime, OutResult);

  if (IsLocallyControlled()) {
    if (!ProceduralCameraRotOffset.IsNearlyZero()) {
      OutResult.Rotation =
          (FQuat(OutResult.Rotation) * FQuat(ProceduralCameraRotOffset)).Rotator();
    }
    if (!ProceduralCameraLocOffset.IsNearlyZero()) {
      OutResult.Location += OutResult.Rotation.RotateVector(ProceduralCameraLocOffset);
    }
  }
}

void AATPlayerBase::Jump() {
  if (bIsHangingOnLedge) {
    RequestReleaseLedge();
    return;
  }

  if (bStaminaExhausted || Stamina < 15.0f) {
    if (AATPlayerController *ATPC = Cast<AATPlayerController>(GetController())) {
      ATPC->PlayRumble(0.08f, 0.08f);
    }
    return;
  }

  if (CanJump()) {
    Stamina = FMath::Max(0.0f, Stamina - 22.0f);
    if (Stamina < 5.0f) {
      bStaminaExhausted = true;
      SetSprinting(false);
    }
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

  LedgeHangStartServerTime = GS ? GS->GetAuthoritativeServerTime()
                                : (World ? World->GetTimeSeconds() : 0.0);
  bIsHangingOnLedge = true;

  SetActorLocation(AnchorWorldLocation, false, nullptr,
                   ETeleportType::TeleportPhysics);
  if (AATPlayerController *ATPC = Cast<AATPlayerController>(GetController())) {
    ATPC->Client_PlayCameraFade(0.60f, 0.0f, 0.28f, FLinearColor::Black, false);
  }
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
  RefreshActorTickState();
  if (!bIsHangingOnLedge && !bInSteamTrap) {
    ProceduralCameraLocOffset = FVector::ZeroVector;
    ProceduralCameraRotOffset = FRotator::ZeroRotator;
  }
}

void AATPlayerBase::SetLanternEnabledAuthority(bool bEnable) {
  if (!HasAuthority() || bLanternEnabled == bEnable) {
    return;
  }

  bLanternEnabled = bEnable;
  OnRep_LanternEnabled();
  bLanternAudioInitialized = true;
  UpdatePartnerPresenceVisuals();
  RefreshActorTickState();
}

void AATPlayerBase::ToggleLantern() {
  if (!IsLocallyControlled() || !HasNotebookAccess()) {
    return;
  }

  Server_ToggleLantern();
}

void AATPlayerBase::Server_ToggleLantern_Implementation() {
  if (!HasNotebookAccess()) {
    UE_LOG(LogApartTogether, Warning,
           TEXT("Server_ToggleLantern rejected for %s: role lacks lantern/notebook access."),
           *GetNameSafe(this));
    return;
  }
  SetLanternEnabledAuthority(!bLanternEnabled);
}

void AATPlayerBase::OnRep_LanternEnabled() {
  if (LanternLight) {
    LanternLight->SetVisibility(bLanternEnabled);
  }
  UpdatePartnerPresenceVisuals();

  if (bLanternAudioInitialized && IsLocallyControlled()) {
    UATAudioSubsystem::PlayUISFX(
        this,
        TEXT("/Game/Free_Sounds_Pack/cue/Interface_1-1_Cue.Interface_1-1_Cue"),
        0.34f, bLanternEnabled ? 1.12f : 0.88f);
  }
}

void AATPlayerBase::OnRep_LanternBattery() {
  if (LanternLight) {
    const bool bDepleted = bLanternBatteryDrainEnabled && (LanternBattery <= 0.01f);
    LanternLight->SetIntensity(bDepleted ? 525.0f : 3500.0f);
  }
}

void AATPlayerBase::AddLanternBatteryAuthority(float CellsToAdd) {
  if (!HasAuthority() || CellsToAdd <= 0.0f) {
    return;
  }

  LanternBattery = FMath::Clamp(LanternBattery + CellsToAdd, 0.0f, MaxLanternBattery);
  OnRep_LanternBattery();
}

void AATPlayerBase::SetSprinting(bool bEnable) {
  bWantSprint = bEnable;
  const bool bCanSprintNow =
      bWantSprint && !bStaminaExhausted && !bIsHangingOnLedge && !bInSteamTrap && (Stamina > 5.0f);
  if (bIsSprinting == bCanSprintNow) {
    return;
  }

  bIsSprinting = bCanSprintNow;
  if (UCharacterMovementComponent *CMC = GetCharacterMovement()) {
    CMC->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
  }
  if (IsLocallyControlled() && !HasAuthority()) {
    Server_SetSprinting(bIsSprinting);
  }
}

void AATPlayerBase::Server_SetSprinting_Implementation(bool bNewSprinting) {
  bIsSprinting = bNewSprinting;
  if (UCharacterMovementComponent *CMC = GetCharacterMovement()) {
    CMC->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
  }
}

void AATPlayerBase::SetCarriedItemAuthority(FName ItemId, const FText &ItemLabel) {
  if (!HasAuthority()) {
    return;
  }
  CarriedItemId = ItemId;
  CarriedItemLabel = ItemLabel;
}

void AATPlayerBase::ClearCarriedItemAuthority() {
  if (!HasAuthority()) {
    return;
  }
  CarriedItemId = NAME_None;
  CarriedItemLabel = FText::GetEmpty();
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

float AATPlayerBase::GetSteamTrapRemainingRatio() const {
  if (!bInSteamTrap || SteamTrapStartServerTime < 0.0 ||
      SteamTrapMaxSeconds <= 0.0f) {
    return 1.0f;
  }

  const UWorld *World = GetWorld();
  const AATGameState *GS =
      World ? World->GetGameState<AATGameState>() : nullptr;
  const double Now =
      GS ? GS->GetAuthoritativeServerTime()
         : (World ? World->GetTimeSeconds() : SteamTrapStartServerTime);
  const double Elapsed = FMath::Max(0.0, Now - SteamTrapStartServerTime);
  return FMath::Clamp(
      1.0f - static_cast<float>(Elapsed /
                                static_cast<double>(SteamTrapMaxSeconds)),
      0.0f, 1.0f);
}

void AATPlayerBase::OnRep_InSteamTrap() {
  RefreshActorTickState();
  if (!bInSteamTrap && !bIsHangingOnLedge) {
    ProceduralCameraLocOffset = FVector::ZeroVector;
    ProceduralCameraRotOffset = FRotator::ZeroRotator;
  }
}

void AATPlayerBase::Tick(float DeltaTime) {
  Super::Tick(DeltaTime);

  if (HasAuthority() && bLanternBatteryDrainEnabled && bLanternEnabled &&
      LanternBattery > 0.0f) {
    const float PrevBattery = LanternBattery;
    LanternBattery = FMath::Max(0.0f, LanternBattery - (DeltaTime / 90.0f));
    if ((PrevBattery > 0.01f && LanternBattery <= 0.01f) ||
        (FMath::FloorToInt(PrevBattery) != FMath::FloorToInt(LanternBattery))) {
      OnRep_LanternBattery();
    }
  }

  if (IsLocallyControlled()) {
    const UCharacterMovementComponent *CMC = GetCharacterMovement();
    const float HorizSpeedSq = FVector(GetVelocity().X, GetVelocity().Y, 0.0f).SizeSquared();
    const bool bMovingFast = CMC && !CMC->IsFalling() && HorizSpeedSq > (200.0f * 200.0f);
    if (bWantSprint && bIsSprinting && bMovingFast) {
      Stamina = FMath::Max(0.0f, Stamina - DeltaTime * 22.0f);
      if (Stamina <= 0.0f) {
        bStaminaExhausted = true;
        SetSprinting(false);
      }
    } else {
      const float RegenRate = (CMC && CMC->IsFalling()) ? 0.0f : 16.0f;
      Stamina = FMath::Min(MaxStamina, Stamina + DeltaTime * RegenRate);
      if (bStaminaExhausted && Stamina >= 25.0f) {
        bStaminaExhausted = false;
      }
    }
  }

  const bool bTransmitting =
      WalkieTalkieComponent && WalkieTalkieComponent->IsTransmitting();
  if (WalkieBeaconLight) {
    const bool bShowBeacon = bTransmitting && !IsLocallyControlled();
    WalkieBeaconLight->SetVisibility(bShowBeacon);
    if (bShowBeacon) {
      const double NowSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
      WalkieBeaconLight->SetIntensity(
          3.5f + 1.5f * static_cast<float>(FMath::Sin(NowSec * 14.0)));
    }
  }

  const bool bReduceMotion = AATPlayerController::GetGlobalReduceMotion();

  if (bIsHangingOnLedge && IsLocallyControlled() && FirstPersonCamera) {
    const float Remaining = GetLedgeRemainingRatio();
    const float Fatigue = 1.0f - Remaining;
    const double TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

    if (bReduceMotion) {
      ProceduralCameraLocOffset = FVector::ZeroVector;
      ProceduralCameraRotOffset = FRotator::ZeroRotator;
    } else {
      const float ShakeAmp = FMath::Lerp(0.35f, 3.2f, Fatigue * Fatigue);
      const float RollAmp = FMath::Lerp(0.25f, 2.4f, Fatigue);
      const float OffsetY = FMath::Sin(TimeSec * 23.0) * ShakeAmp;
      const float OffsetZ = FMath::Cos(TimeSec * 31.0) * (ShakeAmp * 0.75f);
      const float RollDeg = FMath::Sin(TimeSec * 14.5) * RollAmp;

      ProceduralCameraLocOffset = FVector(0.0f, OffsetY, OffsetZ);
      ProceduralCameraRotOffset = FRotator(0.0f, 0.0f, RollDeg);
    }

    const float PulseInterval = FMath::Lerp(3.2f, 0.85f, Fatigue);
    if (LedgeStrainSound &&
        (TimeSec - LastStrainSoundLocalTime) >= PulseInterval) {
      LastStrainSoundLocalTime = TimeSec;
      UGameplayStatics::PlaySound2D(
          this, LedgeStrainSound,
          FMath::Lerp(0.45f, 1.0f, Fatigue) * AATPlayerController::GetGlobalSFXVolume());
      if (AATPlayerController *ATPC = Cast<AATPlayerController>(GetController())) {
        ATPC->PlayRumble(FMath::Lerp(0.12f, 0.35f, Fatigue), 0.10f);
      }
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

    if (bReduceMotion) {
      ProceduralCameraLocOffset = FVector::ZeroVector;
      ProceduralCameraRotOffset = FRotator::ZeroRotator;
    } else {
      const float PitchDeg = FMath::Sin(TimeSec * 11.5) * PitchAmp;
      const float RollDeg = FMath::Cos(TimeSec * 15.0) * RollAmp;
      const float SwayY =
          FMath::Sin(TimeSec * 9.0) * FMath::Lerp(0.25f, 1.6f, Fatigue);

      ProceduralCameraLocOffset = FVector(0.0f, SwayY, 0.0f);
      ProceduralCameraRotOffset = FRotator(PitchDeg, 0.0f, RollDeg);
    }

    const float PulseInterval = FMath::Lerp(2.2f, 0.50f, Fatigue);
    if (SteamTrapPulseSound &&
        (TimeSec - LastSteamPulseLocalTime) >= PulseInterval) {
      LastSteamPulseLocalTime = TimeSec;
      UGameplayStatics::PlaySound2D(
          this, SteamTrapPulseSound,
          FMath::Lerp(0.40f, 1.0f, Fatigue) * AATPlayerController::GetGlobalSFXVolume());
    }
  } else if (IsLocallyControlled() && FirstPersonCamera) {
    InteractKickAlpha = FMath::FInterpTo(InteractKickAlpha, 0.0f, DeltaTime, 12.0f);
    const float LandingAlpha = GetLandingImpactAlpha();
    const UCharacterMovementComponent *CMC = GetCharacterMovement();
    const FVector Vel = GetVelocity();
    const float HorizSpeed = FVector(Vel.X, Vel.Y, 0.0f).Size();
    const bool bWalkingOnGround = CMC && !CMC->IsFalling() && HorizSpeed > 65.0f;

    if (bWalkingOnGround) {
      const float MaxSpd = FMath::Max(1.0f, CMC->MaxWalkSpeed);
      const float SpeedRatio = FMath::Clamp(HorizSpeed / MaxSpd, 0.25f, 1.0f);
      HeadBobPhase += DeltaTime * FMath::Lerp(6.4f, 9.6f, SpeedRatio);
      HeadBobPhase = FMath::Fmod(HeadBobPhase, UE_TWO_PI);

      const float BobZ = bReduceMotion ? 0.0f : FMath::Abs(FMath::Sin(HeadBobPhase)) * 2.0f * SpeedRatio;
      const float BobY = bReduceMotion ? 0.0f : FMath::Cos(HeadBobPhase * 0.5f) * 1.0f * SpeedRatio;
      const float BobRoll = bReduceMotion ? 0.0f : FMath::Sin(HeadBobPhase * 0.5f) * 0.30f * SpeedRatio;

      ProceduralCameraLocOffset = bReduceMotion
          ? FVector::ZeroVector
          : FVector(InteractKickAlpha * 1.8f, BobY, BobZ - 5.5f * LandingAlpha);
      ProceduralCameraRotOffset = bReduceMotion
          ? FRotator::ZeroRotator
          : FRotator(-1.3f * InteractKickAlpha - 1.8f * LandingAlpha, 0.0f, BobRoll);

      FootstepTimer -= DeltaTime;
      if (FootstepTimer <= 0.0f) {
        FootstepTimer = FMath::Lerp(0.56f, 0.38f, SpeedRatio);
        const uint8 SurfaceType = DetectFootstepSurfaceType();
        const FVector FootLoc = GetActorLocation() - FVector(0.0f, 0.0f, 84.0f);
        const float Pitch = FMath::FRandRange(0.88f, 1.14f);
        UATAudioSubsystem::PlayFootstep3D(this, SurfaceType, FootLoc, 0.22f, Pitch);
        Server_NotifyFootstep(FootLoc, SurfaceType, Pitch);
      }
    } else {
      FootstepTimer = 0.08f;
      const FVector TargetLoc = bReduceMotion
          ? FVector::ZeroVector
          : FVector(InteractKickAlpha * 1.8f, 0.0f, -5.5f * LandingAlpha);
      const FRotator TargetRot = bReduceMotion
          ? FRotator::ZeroRotator
          : FRotator(-1.3f * InteractKickAlpha - 1.8f * LandingAlpha, 0.0f, 0.0f);
      ProceduralCameraLocOffset =
          FMath::VInterpTo(ProceduralCameraLocOffset, TargetLoc, DeltaTime, 14.0f);
      ProceduralCameraRotOffset =
          FMath::RInterpTo(ProceduralCameraRotOffset, TargetRot, DeltaTime, 14.0f);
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
    const float Sens = AATPlayerController::GetGlobalMouseSensitivity();
    const float EffectivePitch = AATPlayerController::GetGlobalInvertY() ? -Pitch : Pitch;
    AddControllerYawInput(Yaw * Sens);
    AddControllerPitchInput(EffectivePitch * Sens);
  }
}
