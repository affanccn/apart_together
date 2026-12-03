// Copyright Epic Games, Inc. All Rights Reserved.

#include "Systems/WalkieTalkie/ATWalkieTalkieComponent.h"
#include "Systems/WalkieTalkie/ATVoiceBackend.h"
#include "Systems/Audio/ATAudioSubsystem.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "MyProject.h"

UATWalkieTalkieComponent::UATWalkieTalkieComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
	VoiceBackendClass = UATPlaceholderVoiceBackend::StaticClass();
}

void UATWalkieTalkieComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!VoiceBackendObject && VoiceBackendClass && VoiceBackendClass->ImplementsInterface(UATVoiceBackend::StaticClass()))
	{
		UObject* NewBackend = NewObject<UObject>(this, VoiceBackendClass);
		SetVoiceBackend(NewBackend);
	}
}

void UATWalkieTalkieComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IATVoiceBackend* Backend = GetVoiceBackendInterface())
	{
		Backend->StopCapture();
	}

	bIsTransmitting = false;
	bLastNotifiedTransmitting = false;

	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		if (OwnerPawn->HasAuthority())
		{
			if (AATPlayerState* ATPS = OwnerPawn->GetPlayerState<AATPlayerState>())
			{
				ATPS->SetIsTalkingOnRadio(false);
			}
		}
	}

	Super::EndPlay(EndPlayReason);
}

void UATWalkieTalkieComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UATWalkieTalkieComponent, bIsTransmitting);
}

void UATWalkieTalkieComponent::SetVoiceBackend(UObject* NewBackend)
{
	if (!NewBackend || !NewBackend->Implements<UATVoiceBackend>())
	{
		UE_LOG(LogApartTogether, Warning, TEXT("SetVoiceBackend rejected: object does not implement UATVoiceBackend."));
		return;
	}

	VoiceBackendObject = NewBackend;
	if (IATVoiceBackend* Backend = GetVoiceBackendInterface())
	{
		Backend->InitializeVoice(this);
		Backend->SetChannelId(DefaultChannelId);
	}
}

IATVoiceBackend* UATWalkieTalkieComponent::GetVoiceBackendInterface() const
{
	return Cast<IATVoiceBackend>(VoiceBackendObject.Get());
}

FName UATWalkieTalkieComponent::GetActiveBackendName() const
{
	if (const IATVoiceBackend* Backend = GetVoiceBackendInterface())
	{
		return Backend->GetBackendName();
	}
	return NAME_None;
}

void UATWalkieTalkieComponent::NotifyTransmittingStateChanged(bool bNewState)
{
	if (bLastNotifiedTransmitting == bNewState)
	{
		return;
	}

	bLastNotifiedTransmitting = bNewState;
	OnTransmittingChanged.Broadcast(bNewState);

	const UWorld* World = GetWorld();
	if (World && World->GetNetMode() != NM_DedicatedServer)
	{
		UATAudioSubsystem::PlayUISFX(
			this,
			TEXT("/Game/Free_Sounds_Pack/cue/Sci-Fi_Interface_8-1_Cue.Sci-Fi_Interface_8-1_Cue"),
			bNewState ? 0.26f : 0.20f,
			bNewState ? 1.18f : 0.86f);
	}
}

void UATWalkieTalkieComponent::StartTransmit()
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	UE_LOG(LogApartTogether, Log, TEXT("WalkieTalkie: StartTransmit (%s)"), *GetNameSafe(GetOwner()));

	if (IATVoiceBackend* Backend = GetVoiceBackendInterface())
	{
		Backend->StartCapture();
	}

	NotifyTransmittingStateChanged(true);

	if (!bIsTransmitting)
	{
		Server_SetTransmitting(true);
	}
}

void UATWalkieTalkieComponent::StopTransmit()
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	UE_LOG(LogApartTogether, Log, TEXT("WalkieTalkie: StopTransmit (%s)"), *GetNameSafe(GetOwner()));

	if (IATVoiceBackend* Backend = GetVoiceBackendInterface())
	{
		Backend->StopCapture();
	}

	NotifyTransmittingStateChanged(false);

	if (bIsTransmitting || GetOwner()->GetLocalRole() < ROLE_Authority)
	{
		Server_SetTransmitting(false);
	}
}

void UATWalkieTalkieComponent::Server_SetTransmitting_Implementation(bool bNewTransmitting)
{
	if (bIsTransmitting == bNewTransmitting)
	{
		return;
	}

	bIsTransmitting = bNewTransmitting;

	if (const APawn* OwnerPawn = Cast<APawn>(GetOwner()))
	{
		if (AATPlayerState* ATPS = OwnerPawn->GetPlayerState<AATPlayerState>())
		{
			ATPS->SetIsTalkingOnRadio(bIsTransmitting);
		}
	}

	OnRep_IsTransmitting();
}

void UATWalkieTalkieComponent::OnRep_IsTransmitting()
{
	NotifyTransmittingStateChanged(bIsTransmitting);
}

void UATWalkieTalkieComponent::SendRadioSignal(FName SignalTag, const FText& MessageText)
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	Server_SendRadioSignal(SignalTag, MessageText);
}

void UATWalkieTalkieComponent::Server_SendRadioSignal_Implementation(FName SignalTag, const FText& MessageText)
{
	UWorld* World = GetWorld();
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!World || !OwnerPawn)
	{
		return;
	}

	AATGameState* ATGS = World->GetGameState<AATGameState>();
	const AATPlayerState* ATPS = OwnerPawn->GetPlayerState<AATPlayerState>();
	if (!ATGS)
	{
		return;
	}

	const double NowTime = ATGS->GetServerWorldTimeSeconds();
	if ((NowTime - LastRadioSignalServerTime) < 0.5)
	{
		return;
	}
	LastRadioSignalServerTime = NowTime;

	FATWalkieSignal Signal;
	Signal.SenderRole = ATPS ? ATPS->GetPlayerRole() : EATPlayerRole::None;
	Signal.SignalTag = SignalTag;
	Signal.MessageText = MessageText;
	Signal.ServerTimestamp = NowTime;

	ATGS->Multicast_BroadcastRadioSignal(Signal);
}
