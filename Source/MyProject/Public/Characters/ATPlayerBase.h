// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/ATTypes.h"
#include "ATPlayerBase.generated.h"

class UCameraComponent;
class UInputAction;
class UPointLightComponent;
class USoundBase;
class USpotLightComponent;
class UATInteractionComponent;
class UATNotebookComponent;
class UATWalkieTalkieComponent;
struct FInputActionValue;

UCLASS()
class MYPROJECT_API AATPlayerBase : public ACharacter
{
	GENERATED_BODY()

public:
	AATPlayerBase();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void CalcCamera(float DeltaTime, struct FMinimalViewInfo& OutResult) override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void Jump() override;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|LedgeHang")
	void EnterLedgeHangAuthority(const FVector& AnchorWorldLocation, float CustomMaxStaminaSeconds = -1.0f);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|LedgeHang")
	void ForceExitLedgeHangAuthority(bool bDroppedByExhaustion);

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|LedgeHang")
	void RequestReleaseLedge();

	UFUNCTION(BlueprintPure, Category = "ApartTogether|LedgeHang")
	bool IsHangingOnLedge() const { return bIsHangingOnLedge; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|LedgeHang")
	float GetLedgeRemainingRatio() const;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Lantern")
	void SetLanternEnabledAuthority(bool bEnable);

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Lantern")
	void ToggleLantern();

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Lantern")
	bool IsLanternEnabled() const { return bLanternEnabled; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Lantern")
	void AddLanternBatteryAuthority(float CellsToAdd);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Lantern")
	float GetLanternBattery() const { return LanternBattery; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Lantern")
	float GetMaxLanternBattery() const { return MaxLanternBattery; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Lantern")
	bool IsLanternBatteryDrainActive() const { return bLanternBatteryDrainEnabled; }

	// ---- Stamina & Sprint ----
	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Movement")
	void SetSprinting(bool bEnable);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Movement")
	bool IsSprinting() const { return bIsSprinting; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Movement")
	float GetStaminaRatio() const { return MaxStamina > 0.0f ? FMath::Clamp(Stamina / MaxStamina, 0.0f, 1.0f) : 1.0f; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Movement")
	bool IsStaminaExhausted() const { return bStaminaExhausted; }

	// ---- Pneumatic Tube / Inventory Single Carried Item ----
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Inventory")
	void SetCarriedItemAuthority(FName ItemId, const FText& ItemLabel);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|Inventory")
	void ClearCarriedItemAuthority();

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Inventory")
	FName GetCarriedItemId() const { return CarriedItemId; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Inventory")
	FText GetCarriedItemLabel() const { return CarriedItemLabel; }

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "ApartTogether|SteamTrap")
	void SetSteamTrapTensionAuthority(bool bActive, float MaxSeconds = 22.0f);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|SteamTrap")
	bool IsInSteamTrap() const { return bInSteamTrap; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|SteamTrap")
	float GetSteamTrapRemainingRatio() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Components")
	UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Components")
	USpotLightComponent* GetLanternLight() const { return LanternLight; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Components")
	UATInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Components")
	UATWalkieTalkieComponent* GetWalkieTalkieComponent() const { return WalkieTalkieComponent; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Components")
	UATNotebookComponent* GetNotebookComponent() const { return NotebookComponent; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Role")
	EATPlayerRole GetPlayerRole() const;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Role")
	bool HasNotebookAccess() const { return bHasNotebookAccess; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Role")
	bool CanOperateMechanicalPanels() const { return bCanOperateMechanicalPanels; }

	void TriggerLocalInteractKick();

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayInteractGesture();

	UFUNCTION(Server, Unreliable)
	void Server_NotifyFootstep(FVector_NetQuantize FootLocation, uint8 SurfaceType, float Pitch);

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayFootstep3D(FVector_NetQuantize FootLocation, uint8 SurfaceType, float Pitch);

	float GetInteractGestureAlpha() const;
	float GetLandingImpactAlpha() const;

protected:
	void UpdatePartnerPresenceVisuals();
	void RefreshActorTickState();
	uint8 DetectFootstepSurfaceType() const;

	UFUNCTION()
	void HandleWalkieTransmittingChanged(bool bTransmitting);

	UFUNCTION()
	void OnRep_IsHangingOnLedge();

	UFUNCTION()
	void OnRep_LanternEnabled();

	UFUNCTION()
	void OnRep_LanternBattery();

	UFUNCTION()
	void OnRep_InSteamTrap();

	UFUNCTION(Server, Reliable)
	void Server_ReleaseLedge();

	UFUNCTION(Server, Reliable)
	void Server_ToggleLantern();

	UFUNCTION(Server, Reliable)
	void Server_SetSprinting(bool bNewSprinting);

	void OnLedgeStaminaExhausted();

	void MoveInput(const FInputActionValue& Value);
	void LookInput(const FInputActionValue& Value);
	void MouseLookInput(const FInputActionValue& Value);
	void DoMove(float Right, float Forward);
	void DoAim(float Yaw, float Pitch);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<USpotLightComponent> LanternLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UPointLightComponent> PartnerPresenceLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UPointLightComponent> WalkieBeaconLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UATInteractionComponent> InteractionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UATWalkieTalkieComponent> WalkieTalkieComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UATNotebookComponent> NotebookComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Role")
	EATPlayerRole DefaultCharacterRole = EATPlayerRole::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Role")
	bool bHasNotebookAccess = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Role")
	bool bCanOperateMechanicalPanels = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(ReplicatedUsing = OnRep_IsHangingOnLedge, BlueprintReadOnly, Category = "ApartTogether|LedgeHang")
	bool bIsHangingOnLedge = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|LedgeHang")
	double LedgeHangStartServerTime = -1.0;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ApartTogether|LedgeHang")
	float LedgeMaxStaminaSeconds = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> LedgeStrainSound;

	UPROPERTY(ReplicatedUsing = OnRep_LanternEnabled, BlueprintReadOnly, Category = "ApartTogether|Lantern")
	bool bLanternEnabled = false;

	UPROPERTY(ReplicatedUsing = OnRep_LanternBattery, BlueprintReadOnly, Category = "ApartTogether|Lantern")
	float LanternBattery = 3.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Lantern")
	float MaxLanternBattery = 3.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Lantern")
	bool bLanternBatteryDrainEnabled = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Inventory")
	FName CarriedItemId = NAME_None;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|Inventory")
	FText CarriedItemLabel;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Movement")
	float MaxStamina = 100.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Movement")
	float WalkSpeed = 380.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Movement")
	float SprintSpeed = 540.0f;

	float Stamina = 100.0f;
	bool bWantSprint = false;
	bool bIsSprinting = false;
	bool bStaminaExhausted = false;

	UPROPERTY(ReplicatedUsing = OnRep_InSteamTrap, BlueprintReadOnly, Category = "ApartTogether|SteamTrap")
	bool bInSteamTrap = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "ApartTogether|SteamTrap")
	double SteamTrapStartServerTime = -1.0;

	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ApartTogether|SteamTrap")
	float SteamTrapMaxSeconds = 22.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ApartTogether|Audio")
	TObjectPtr<USoundBase> SteamTrapPulseSound;

private:
	FTimerHandle LedgeExhaustionTimerHandle;
	double LastStrainSoundLocalTime = -10.0;
	double LastSteamPulseLocalTime = -10.0;
	float HeadBobPhase = 0.0f;
	float FootstepTimer = 0.1f;
	float InteractKickAlpha = 0.0f;
	double LastInteractGestureWorldTime = -10.0;
	double LastLandingWorldTime = -10.0;
	float LastLandingStrength = 0.0f;
	FVector ProceduralCameraLocOffset = FVector::ZeroVector;
	FRotator ProceduralCameraRotOffset = FRotator::ZeroRotator;
	bool bLanternAudioInitialized = false;
};
