// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Core/ATPlayerState.h"
#include "Characters/ATPlayerBase.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "MyProject.h"

AATGameMode::AATGameMode()
{
	GameStateClass = AATGameState::StaticClass();
	PlayerStateClass = AATPlayerState::StaticClass();
	PlayerControllerClass = AATPlayerController::StaticClass();
	DefaultPawnClass = AATPlayerBase::StaticClass();
}

void AATGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	const EATPlayerRole AssignedRole = AssignOrGetRoleForController(NewPlayer);
	UE_LOG(LogApartTogether, Log, TEXT("PostLogin: %s assigned role %d"), *GetNameSafe(NewPlayer), static_cast<int32>(AssignedRole));
}

EATPlayerRole AATGameMode::AssignOrGetRoleForController(AController* Controller)
{
	if (!Controller)
	{
		return EATPlayerRole::None;
	}

	AATPlayerState* ATPS = Controller->GetPlayerState<AATPlayerState>();
	if (!ATPS)
	{
		return EATPlayerRole::None;
	}

	if (ATPS->GetPlayerRole() != EATPlayerRole::None)
	{
		return ATPS->GetPlayerRole();
	}

	bool bEirenTaken = false;
	bool bKaelTaken = false;

	if (const AATGameState* ATGS = GetGameState<AATGameState>())
	{
		for (const APlayerState* PS : ATGS->PlayerArray)
		{
			if (const AATPlayerState* OtherPS = Cast<AATPlayerState>(PS))
			{
				if (OtherPS == ATPS)
				{
					continue;
				}
				if (OtherPS->GetPlayerRole() == EATPlayerRole::Eiren)
				{
					bEirenTaken = true;
				}
				else if (OtherPS->GetPlayerRole() == EATPlayerRole::Kael)
				{
					bKaelTaken = true;
				}
			}
		}
	}

	const EATPlayerRole ChosenRole = !bEirenTaken ? EATPlayerRole::Eiren : (!bKaelTaken ? EATPlayerRole::Kael : EATPlayerRole::Eiren);
	ATPS->SetPlayerRole(ChosenRole);
	return ChosenRole;
}

UClass* AATGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	const EATPlayerRole AssignedRole = AssignOrGetRoleForController(InController);

	if (AssignedRole == EATPlayerRole::Eiren && EirenPawnClass)
	{
		return EirenPawnClass.Get();
	}

	if (AssignedRole == EATPlayerRole::Kael && KaelPawnClass)
	{
		return KaelPawnClass.Get();
	}

	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

AActor* AATGameMode::FindPlayerStartByTag(FName TagName) const
{
	UWorld* World = GetWorld();
	if (!World || TagName.IsNone())
	{
		return nullptr;
	}

	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		APlayerStart* Start = *It;
		if (Start && Start->PlayerStartTag == TagName)
		{
			return Start;
		}
	}

	return nullptr;
}

AActor* AATGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	const EATPlayerRole AssignedRole = AssignOrGetRoleForController(Player);
	const FName DesiredTag = (AssignedRole == EATPlayerRole::Kael) ? KaelSpawnTag : EirenSpawnTag;

	if (AActor* TaggedStart = FindPlayerStartByTag(DesiredTag))
	{
		return TaggedStart;
	}

	return Super::ChoosePlayerStart_Implementation(Player);
}

void AATGameMode::HandleDebugSwitchRole(AATPlayerController* RequestingPC)
{
#if !UE_BUILD_SHIPPING
	if (!RequestingPC)
	{
		return;
	}

	if (GetNumPlayers() > 1)
	{
		UE_LOG(LogApartTogether, Warning, TEXT("DebugSwitchRole ignored: 2 or more players are connected."));
		return;
	}

	AATPlayerState* ATPS = RequestingPC->GetPlayerState<AATPlayerState>();
	AATPlayerBase* CurrentPawn = Cast<AATPlayerBase>(RequestingPC->GetPawn());
	UWorld* World = GetWorld();
	if (!ATPS || !World)
	{
		return;
	}

	const EATPlayerRole CurrentRole = (ATPS->GetPlayerRole() != EATPlayerRole::None)
		? ATPS->GetPlayerRole()
		: (CurrentPawn ? CurrentPawn->GetPlayerRole() : EATPlayerRole::Eiren);

	const EATPlayerRole TargetRole = (CurrentRole == EATPlayerRole::Eiren) ? EATPlayerRole::Kael : EATPlayerRole::Eiren;

	AATPlayerBase* TargetPawn = nullptr;
	for (TActorIterator<AATPlayerBase> It(World); It; ++It)
	{
		AATPlayerBase* Candidate = *It;
		if (Candidate && Candidate != CurrentPawn && Candidate->GetPlayerRole() == TargetRole)
		{
			TargetPawn = Candidate;
			break;
		}
	}

	if (!TargetPawn)
	{
		UClass* TargetClass = (TargetRole == EATPlayerRole::Eiren && EirenPawnClass)
			? EirenPawnClass.Get()
			: ((TargetRole == EATPlayerRole::Kael && KaelPawnClass) ? KaelPawnClass.Get() : DefaultPawnClass.Get());

		if (!TargetClass)
		{
			TargetClass = AATPlayerBase::StaticClass();
		}

		FTransform SpawnTransform = FTransform::Identity;
		const FName DesiredTag = (TargetRole == EATPlayerRole::Kael) ? KaelSpawnTag : EirenSpawnTag;
		if (AActor* TaggedStart = FindPlayerStartByTag(DesiredTag))
		{
			SpawnTransform = TaggedStart->GetActorTransform();
		}
		else if (CurrentPawn)
		{
			SpawnTransform = CurrentPawn->GetActorTransform();
			SpawnTransform.AddToTranslation(CurrentPawn->GetActorRightVector() * 300.0f);
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		TargetPawn = World->SpawnActor<AATPlayerBase>(TargetClass, SpawnTransform, SpawnParams);
	}

	if (TargetPawn)
	{
		ATPS->SetPlayerRole(TargetRole);
		RequestingPC->Possess(TargetPawn);
		UE_LOG(LogApartTogether, Log, TEXT("DebugSwitchRole: Switched solo player to role %d (%s)."), static_cast<int32>(TargetRole), *GetNameSafe(TargetPawn));
	}
#endif
}
