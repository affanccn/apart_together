// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/ATTypes.h"
#include "ATWalkieTalkieComponent.generated.h"

class IATVoiceBackend;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWalkieTransmittingChanged, bool, bNewTransmitting);

/**
 * Walkie-talkie communication component decoupled from concrete voice SDKs via IATVoiceBackend.
 */
UCLASS(ClassGroup = (ApartTogether), Blueprintable, meta = (BlueprintSpawnableComponent))
class MYPROJECT_API UATWalkieTalkieComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UATWalkieTalkieComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Walkie")
	void StartTransmit();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Walkie")
	void StopTransmit();

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Walkie")
	void SendRadioSignal(FName SignalTag, const FText& MessageText);

	UFUNCTION(BlueprintCallable, Category = "ApartTogether|Walkie")
	void SetVoiceBackend(UObject* NewBackend);

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Walkie")
	bool IsTransmitting() const { return bIsTransmitting; }

	UFUNCTION(BlueprintPure, Category = "ApartTogether|Walkie")
	FName GetActiveBackendName() const;

	UPROPERTY(BlueprintAssignable, Category = "ApartTogether|Walkie")
	FOnWalkieTransmittingChanged OnTransmittingChanged;

protected:
	UFUNCTION()
	void OnRep_IsTransmitting();

	UFUNCTION(Server, Reliable)
	void Server_SetTransmitting(bool bNewTransmitting);

	UFUNCTION(Server, Reliable)
	void Server_SendRadioSignal(FName SignalTag, const FText& MessageText);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Walkie", meta = (MustImplement = "/Script/MyProject.ATVoiceBackend"))
	TSubclassOf<UObject> VoiceBackendClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ApartTogether|Walkie")
	FName DefaultChannelId = FName("Helyrion_Pair_01");

	UPROPERTY(ReplicatedUsing = OnRep_IsTransmitting, BlueprintReadOnly, Category = "ApartTogether|Walkie")
	bool bIsTransmitting = false;

private:
	void NotifyTransmittingStateChanged(bool bNewState);

	UPROPERTY(Transient)
	TObjectPtr<UObject> VoiceBackendObject;

	bool bLastNotifiedTransmitting = false;
	double LastRadioSignalServerTime = -10.0;

	IATVoiceBackend* GetVoiceBackendInterface() const;
};
