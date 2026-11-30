// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/ATTypes.h"
#include "ATPlayerBase.generated.h"

class UCameraComponent;
class UInputAction;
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

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Components")
	UCameraComponent* GetFirstPersonCamera() const { return FirstPersonCamera; }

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

protected:
	void MoveInput(const FInputActionValue& Value);
	void LookInput(const FInputActionValue& Value);
	void DoMove(float Right, float Forward);
	void DoAim(float Yaw, float Pitch);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ApartTogether|Components")
	TObjectPtr<UCameraComponent> FirstPersonCamera;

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
};
