// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATPlayerState.h"
#include "Net/UnrealNetwork.h"

AATPlayerState::AATPlayerState()
{
	bReplicates = true;
}

void AATPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATPlayerState, PlayerRole);
	DOREPLIFETIME(AATPlayerState, bIsTalkingOnRadio);
}

void AATPlayerState::SetPlayerRole(EATPlayerRole NewRole)
{
	if (!HasAuthority() || PlayerRole == NewRole)
	{
		return;
	}

	PlayerRole = NewRole;
	OnRep_PlayerRole();
}

void AATPlayerState::SetIsTalkingOnRadio(bool bTalking)
{
	if (!HasAuthority() || bIsTalkingOnRadio == bTalking)
	{
		return;
	}

	bIsTalkingOnRadio = bTalking;
	OnRep_IsTalkingOnRadio();
}

void AATPlayerState::OnRep_PlayerRole()
{
	OnPlayerRoleChanged.Broadcast(PlayerRole);
}

void AATPlayerState::OnRep_IsTalkingOnRadio()
{
	OnRadioTalkStateChanged.Broadcast(bIsTalkingOnRadio);
}
