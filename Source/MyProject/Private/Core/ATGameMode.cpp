// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATGameMode.h"
#include "Core/ATGameState.h"
#include "Core/ATPlayerController.h"
#include "Core/ATPlayerState.h"
#include "Characters/ATPlayerBase.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerStart.h"
#include "Levels/Ch02/ATCollapsibleBridge.h"
#include "Levels/Ch02/ATRescuePlatform.h"
#include "Levels/Ch02/ATSteamValve.h"
#include "Levels/Ch03/ATSteamTrapRoom.h"
#include "MyProject.h"

AATGameMode::AATGameMode()
{
	bUseSeamlessTravel = true;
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

void AATGameMode::Logout(AController* Exiting)
{
	if (Exiting)
	{
		if (AATPlayerState* ATPS = Exiting->GetPlayerState<AATPlayerState>())
		{
			ATPS->SetIsTalkingOnRadio(false);
		}
		UE_LOG(LogApartTogether, Log, TEXT("Logout: %s disconnected cleanly."), *GetNameSafe(Exiting));
	}
	Super::Logout(Exiting);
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

	if (bEirenTaken && bKaelTaken)
	{
		UE_LOG(LogApartTogether, Warning, TEXT("AssignOrGetRoleForController: Both Eiren and Kael slots are occupied; %s receives None."), *GetNameSafe(Controller));
		return EATPlayerRole::None;
	}

	const EATPlayerRole ChosenRole = !bEirenTaken ? EATPlayerRole::Eiren : EATPlayerRole::Kael;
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

bool AATGameMode::ExecuteServerTravelAuthority(const FString& MapPath)
{
	if (bTravelInProgress || MapPath.IsEmpty())
	{
		return false;
	}

	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return false;
	}

	bTravelInProgress = true;
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		if (AATPlayerController* ATPC = Cast<AATPlayerController>(It->Get()))
		{
			ATPC->Client_PlayCameraFade(0.0f, 1.0f, 0.35f, FLinearColor::Black, true);
		}
	}

	const FString TravelURL = FString::Printf(TEXT("%s?listen"), *MapPath);
	UE_LOG(LogApartTogether, Log, TEXT("ExecuteServerTravelAuthority: ServerTravel -> %s"), *TravelURL);
	if (!World->ServerTravel(TravelURL, false))
	{
		bTravelInProgress = false;
		UE_LOG(LogApartTogether, Error, TEXT("ExecuteServerTravelAuthority: ServerTravel failed for %s; reset bTravelInProgress."), *TravelURL);
		return false;
	}
	return true;
}

bool AATGameMode::TravelToChapterByIndexAuthority(int32 ChapterIndex)
{
	switch (ChapterIndex)
	{
	case 1: return ExecuteServerTravelAuthority(Chapter1MapPath);
	case 2: return ExecuteServerTravelAuthority(Chapter2MapPath);
	case 3: return ExecuteServerTravelAuthority(Chapter3MapPath);
	case 4: return ExecuteServerTravelAuthority(Chapter4MapPath);
	case 5: return ExecuteServerTravelAuthority(Chapter5MapPath);
	default: return false;
	}
}

void AATGameMode::TravelToChapter2Authority()
{
	ExecuteServerTravelAuthority(Chapter2MapPath);
}

void AATGameMode::TravelToChapter3Authority()
{
	ExecuteServerTravelAuthority(Chapter3MapPath);
}

void AATGameMode::TravelToChapter4Authority()
{
	ExecuteServerTravelAuthority(Chapter4MapPath);
}

void AATGameMode::TravelToChapter5Authority()
{
	ExecuteServerTravelAuthority(Chapter5MapPath);
}

void AATGameMode::TravelToNextChapterAuthority()
{
	const UWorld* World = GetWorld();
	const AATGameState* ATGS = World ? World->GetGameState<AATGameState>() : nullptr;
	if (!ATGS)
	{
		return;
	}

	if (ATGS->GetChapter4Stage() == EATChapter4Stage::Chapter4Complete)
	{
		TravelToChapter5Authority();
	}
	else if (ATGS->GetChapter3Stage() == EATChapter3Stage::Chapter3Complete)
	{
		TravelToChapter4Authority();
	}
	else if (ATGS->GetChapter2Stage() == EATChapter2Stage::Chapter2Complete)
	{
		TravelToChapter3Authority();
	}
	else if (ATGS->GetChapter1Stage() == EATChapter1Stage::Chapter1Complete)
	{
		TravelToChapter2Authority();
	}
}

void AATGameMode::HandlePlayerFallRespawn(AATPlayerBase* FallenPlayer)
{
	UWorld* World = GetWorld();
	if (!World || !FallenPlayer)
	{
		return;
	}

	FallenPlayer->ForceExitLedgeHangAuthority(false);
	FallenPlayer->SetSteamTrapTensionAuthority(false, 0.0f);

	if (UCharacterMovementComponent* CMC = FallenPlayer->GetCharacterMovement())
	{
		CMC->StopMovementImmediately();
		CMC->SetMovementMode(MOVE_Walking);
	}

	FVector TargetLoc = FallenPlayer->GetActorLocation();
	FRotator TargetRot = FallenPlayer->GetActorRotation();

	AATGameState* ATGS = World->GetGameState<AATGameState>();
	const EATPlayerRole PlayerRole = FallenPlayer->GetPlayerRole();
	if (ATGS)
	{
		ATGS->RecordPlayerFallMetricAuthority();
	}

	if (ATGS && ATGS->HasCheckpointForRole(PlayerRole))
	{
		TargetLoc = ATGS->GetCheckpointLocationForRole(PlayerRole);
		TargetRot = ATGS->GetCheckpointRotationForRole(PlayerRole);
	}
	else
	{
		const FName DesiredTag = (PlayerRole == EATPlayerRole::Kael) ? KaelSpawnTag : EirenSpawnTag;
		if (AActor* Start = FindPlayerStartByTag(DesiredTag))
		{
			TargetLoc = Start->GetActorLocation();
			TargetRot = Start->GetActorRotation();
		}
	}

	FallenPlayer->TeleportTo(TargetLoc, TargetRot, false, true);
	if (AController* Ctrl = FallenPlayer->GetController())
	{
		Ctrl->SetControlRotation(TargetRot);
		if (AATPlayerController* ATPC = Cast<AATPlayerController>(Ctrl))
		{
			ATPC->Client_PlayCameraFade(1.0f, 0.0f, 0.55f, FLinearColor::Black, false);
		}
	}

	if (PlayerRole == EATPlayerRole::Eiren)
	{
		const EATChapter2Stage Ch2Stage = ATGS ? ATGS->GetChapter2Stage() : EATChapter2Stage::Intro;
		if (Ch2Stage != EATChapter2Stage::RescueComplete && Ch2Stage != EATChapter2Stage::Chapter2Complete)
		{
			if (ATGS && Ch2Stage == EATChapter2Stage::BridgeCollapsed)
			{
				ATGS->SetChapter2Stage(EATChapter2Stage::GearBridgePuzzle);
			}

			for (TActorIterator<AATCollapsibleBridge> It(World); It; ++It)
			{
				if (AATCollapsibleBridge* Bridge = *It)
				{
					Bridge->ResetBridgeAuthority();
				}
			}

			for (TActorIterator<AATRescuePlatform> It(World); It; ++It)
			{
				if (AATRescuePlatform* Platform = *It)
				{
					Platform->ResetRescuePlatformAuthority();
				}
			}

			for (TActorIterator<AATSteamValve> It(World); It; ++It)
			{
				if (AATSteamValve* Valve = *It)
				{
					if (Valve->GetValveMode() == EATValveMode::RescueLockControl)
					{
						Valve->ResetValveAuthority();
					}
				}
			}
		}

		for (TActorIterator<AATSteamTrapRoom> It(World); It; ++It)
		{
			if (AATSteamTrapRoom* TrapRoom = *It)
			{
				if (TrapRoom->IsTrapActive())
				{
					TrapRoom->ResetTrapAuthority();
				}
			}
		}
	}
}
