// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATGameState.h"
#include "Characters/ATPlayerBase.h"
#include "Core/ATPlayerController.h"
#include "Core/ATPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "MyProject.h"
#include "Net/UnrealNetwork.h"
#include "Systems/Notebook/ATNotebookComponent.h"
#include "TimerManager.h"

AATGameState::AATGameState()
{
	bReplicates = true;
}

void AATGameState::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		if (SessionSeed == 0)
		{
			SessionSeed = FMath::RandRange(10000, 99999999);
		}
		ActiveDifficulty = AATPlayerController::GetGlobalDifficulty();
		ChapterMetrics.ChapterIndex = ResolveChapterIndexFromWorld();
		ChapterMetrics.StartServerTime = GetAuthoritativeServerTime();
		ChapterMetrics.Difficulty = ActiveDifficulty;
		ChapterMetrics.MistakeCount = 0;
		ChapterMetrics.HintCount = 0;
		ChapterMetrics.FallCount = 0;

		UE_LOG(LogApartTogether, Log,
			TEXT("[PLAYTEST_METRIC] CHAPTER_START Chapter=%d Seed=%d Difficulty=%d ServerTime=%.2f"),
			ChapterMetrics.ChapterIndex, SessionSeed, static_cast<int32>(ActiveDifficulty), ChapterMetrics.StartServerTime);
	}
}

void AATGameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TM = World->GetTimerManager();
		TM.ClearTimer(AdaptiveHintTimerHandle);
		TM.ClearTimer(Ch04PactTimer1);
		TM.ClearTimer(Ch04PactTimer2);
		TM.ClearTimer(Ch05OverheatTimer);
		TM.ClearTimer(Ch05BalanceHoldTimer);
		TM.ClearTimer(Ch05EndingLine2Timer);
		for (FTimerHandle& Handle : Ch05ReunionTimers)
		{
			TM.ClearTimer(Handle);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AATGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AATGameState, Chapter1Stage);
	DOREPLIFETIME(AATGameState, Chapter2Stage);
	DOREPLIFETIME(AATGameState, Chapter3Stage);
	DOREPLIFETIME(AATGameState, Chapter4Stage);
	DOREPLIFETIME(AATGameState, Chapter5Stage);
	DOREPLIFETIME(AATGameState, Ch05Ending);
	DOREPLIFETIME(AATGameState, Ch05OverheatStartServerTime);
	DOREPLIFETIME(AATGameState, Ch05OverheatPausedAtServerTime);
	DOREPLIFETIME(AATGameState, Ch05OverheatPausedAccumulated);
	DOREPLIFETIME(AATGameState, Ch05OverheatDuration);
	DOREPLIFETIME(AATGameState, Ch05BalanceHoldStartServerTime);
	DOREPLIFETIME(AATGameState, Ch05BalanceHoldDuration);
	DOREPLIFETIME(AATGameState, CurrentPowerAllocation);
	DOREPLIFETIME(AATGameState, bHasActiveCheckpoint);
	DOREPLIFETIME(AATGameState, CurrentCheckpointTag);
	DOREPLIFETIME(AATGameState, CurrentCheckpointLocation);
	DOREPLIFETIME(AATGameState, CurrentCheckpointRotation);
	DOREPLIFETIME(AATGameState, bHasKaelCheckpoint);
	DOREPLIFETIME(AATGameState, KaelCheckpointTag);
	DOREPLIFETIME(AATGameState, KaelCheckpointLocation);
	DOREPLIFETIME(AATGameState, KaelCheckpointRotation);
	DOREPLIFETIME(AATGameState, bEirenInterludeReady);
	DOREPLIFETIME(AATGameState, bKaelInterludeReady);
	DOREPLIFETIME(AATGameState, SessionSeed);
	DOREPLIFETIME(AATGameState, ActiveDifficulty);
	DOREPLIFETIME(AATGameState, ActivePuzzleId);
	DOREPLIFETIME(AATGameState, ActivePuzzleMistakes);
	DOREPLIFETIME(AATGameState, PuzzleLockoutEndServerTime);
	DOREPLIFETIME(AATGameState, DiscoveredCh04TapeCount);
}

void AATGameState::SetChapter1Stage(EATChapter1Stage NewStage)
{
	if (!HasAuthority() || Chapter1Stage == NewStage)
	{
		return;
	}

	Chapter1Stage = NewStage;
	if (NewStage == EATChapter1Stage::Chapter1Complete)
	{
		ResetInterludeReadyAuthority();
		LogChapterCompletionMetricsAuthority(1);
	}
	OnRep_Chapter1Stage();
}

void AATGameState::SetChapter2Stage(EATChapter2Stage NewStage)
{
	if (!HasAuthority() || Chapter2Stage == NewStage)
	{
		return;
	}

	Chapter2Stage = NewStage;
	if (NewStage == EATChapter2Stage::Chapter2Complete)
	{
		ResetInterludeReadyAuthority();
		LogChapterCompletionMetricsAuthority(2);
	}
	OnRep_Chapter2Stage();
}

void AATGameState::SetChapter3Stage(EATChapter3Stage NewStage)
{
	if (!HasAuthority() || Chapter3Stage == NewStage)
	{
		return;
	}

	Chapter3Stage = NewStage;
	if (NewStage == EATChapter3Stage::Chapter3Complete)
	{
		ResetInterludeReadyAuthority();
		LogChapterCompletionMetricsAuthority(3);
	}
	OnRep_Chapter3Stage();
}

void AATGameState::SetChapter4Stage(EATChapter4Stage NewStage)
{
	if (!HasAuthority() || Chapter4Stage == NewStage)
	{
		return;
	}

	Chapter4Stage = NewStage;
	if (NewStage == EATChapter4Stage::Chapter4Complete)
	{
		ResetInterludeReadyAuthority();
		LogChapterCompletionMetricsAuthority(4);
	}
	OnRep_Chapter4Stage();
}

void AATGameState::SetChapter5Stage(EATChapter5Stage NewStage)
{
	if (!HasAuthority() || Chapter5Stage == NewStage)
	{
		return;
	}

	Chapter5Stage = NewStage;
	OnRep_Chapter5Stage();
}

float AATGameState::GetCh05RemainingOverheatSeconds() const
{
	if (Ch05OverheatStartServerTime < 0.0)
	{
		return Ch05OverheatDuration;
	}
	const double EffectiveNow = (Ch05OverheatPausedAtServerTime >= 0.0)
		? Ch05OverheatPausedAtServerTime
		: GetAuthoritativeServerTime();
	const double Elapsed = FMath::Max(0.0, EffectiveNow - Ch05OverheatStartServerTime - Ch05OverheatPausedAccumulated);
	return FMath::Max(0.0f, Ch05OverheatDuration - static_cast<float>(Elapsed));
}

float AATGameState::GetCh05BalanceHoldProgress() const
{
	if (Ch05BalanceHoldStartServerTime < 0.0)
	{
		return 0.0f;
	}
	const double Elapsed = FMath::Max(0.0, GetAuthoritativeServerTime() - Ch05BalanceHoldStartServerTime);
	return FMath::Clamp(static_cast<float>(Elapsed) / FMath::Max(0.1f, Ch05BalanceHoldDuration), 0.0f, 1.0f);
}

void AATGameState::StartCh05FinalDecisionAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	if (Chapter5Stage == EATChapter5Stage::FinalDecision ||
		Chapter5Stage == EATChapter5Stage::BalanceAchieved ||
		Chapter5Stage == EATChapter5Stage::ReunionFinale ||
		Chapter5Stage == EATChapter5Stage::BadEndingLocked)
	{
		return;
	}

	ResetCh05DecisionAuthority();
}

void AATGameState::SubmitCh05FinalChoiceAuthority(EATPlayerRole InRole, EATFinalChoice Choice)
{
	if (!HasAuthority() || (InRole != EATPlayerRole::Eiren && InRole != EATPlayerRole::Kael))
	{
		return;
	}

	if (Chapter5Stage == EATChapter5Stage::Intro ||
		Chapter5Stage == EATChapter5Stage::CoreAlignment)
	{
		Multicast_BroadcastDialogue(
			FText::FromString(TEXT("\u00c7EK\u0130RDEK")),
			FText::FromString(TEXT("\u00d6nce \u00c7ekirdek Halkalar\u0131n\u0131 ve Pistonlar\u0131 hizalay\u0131n.")),
			3.5f);
		return;
	}

	if (Chapter5Stage == EATChapter5Stage::SecretBayOpen)
	{
		StartCh05FinalDecisionAuthority();
	}

	if (Chapter5Stage == EATChapter5Stage::BadEndingLocked)
	{
		ResetCh05DecisionAuthority();
		return;
	}

	if (Chapter5Stage != EATChapter5Stage::FinalDecision)
	{
		return;
	}

	if ((GetAuthoritativeServerTime() - Ch05DecisionResetServerTime) < 1.5)
	{
		return;
	}

	if (InRole == EATPlayerRole::Eiren)
	{
		EirenFinalChoice = Choice;
	}
	else
	{
		KaelFinalChoice = Choice;
	}

	if (EirenFinalChoice == EATFinalChoice::SelfSacrifice || KaelFinalChoice == EATFinalChoice::SelfSacrifice)
	{
		TriggerBadEndingAuthority(
			EATCh05EndingType::BadC_Sacrifice,
			TEXT("Fedak\u00e2rl\u0131k kaydedildi. E\u015fitsizlik."));
		return;
	}

	if (EirenFinalChoice == EATFinalChoice::OpenOwnDoor && KaelFinalChoice == EATFinalChoice::OpenOwnDoor)
	{
		TriggerBadEndingAuthority(
			EATCh05EndingType::BadA_MutualSelfishness,
			TEXT("G\u00fcvensizlik yine kazand\u0131."));
		return;
	}

	if ((EirenFinalChoice == EATFinalChoice::OpenOwnDoor && (KaelFinalChoice == EATFinalChoice::Balance || KaelFinalChoice == EATFinalChoice::Wait)) ||
		(KaelFinalChoice == EATFinalChoice::OpenOwnDoor && (EirenFinalChoice == EATFinalChoice::Balance || EirenFinalChoice == EATFinalChoice::Wait)))
	{
		TriggerBadEndingAuthority(
			EATCh05EndingType::BadB_OneSidedBetrayal,
			TEXT("Kale, tek ki\u015fiyi reddeder."));
		return;
	}

	UWorld* World = GetWorld();
	if (EirenFinalChoice == EATFinalChoice::Balance && KaelFinalChoice == EATFinalChoice::Balance)
	{
		if (Ch05BalanceHoldStartServerTime < 0.0)
		{
			Ch05BalanceHoldStartServerTime = GetAuthoritativeServerTime();
			Ch05OverheatPausedAtServerTime = Ch05BalanceHoldStartServerTime;
			if (World)
			{
				World->GetTimerManager().PauseTimer(Ch05OverheatTimer);
				World->GetTimerManager().SetTimer(
					Ch05BalanceHoldTimer,
					this,
					&AATGameState::CompleteBalanceEndingAuthority,
					FMath::Max(0.5f, Ch05BalanceHoldDuration),
					false);
			}
			Multicast_BroadcastDialogue(
				FText::FromString(TEXT("\u00c7EK\u0130RDEK")),
				FText::FromString(TEXT("Denge kuruluyor\u2026 5 saniye boyunca birbirinize g\u00fcvenin.")),
				5.0f);
		}
	}
	else
	{
		Ch05BalanceHoldStartServerTime = -1.0;
		if (Ch05OverheatPausedAtServerTime >= 0.0)
		{
			Ch05OverheatPausedAccumulated += FMath::Max(0.0, GetAuthoritativeServerTime() - Ch05OverheatPausedAtServerTime);
			Ch05OverheatPausedAtServerTime = -1.0;
		}
		if (World)
		{
			World->GetTimerManager().ClearTimer(Ch05BalanceHoldTimer);
			World->GetTimerManager().UnPauseTimer(Ch05OverheatTimer);
		}
	}
}

void AATGameState::ResetCh05DecisionAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	if (Chapter5Stage == EATChapter5Stage::BalanceAchieved ||
		Chapter5Stage == EATChapter5Stage::ReunionFinale)
	{
		return;
	}

	Ch05DecisionResetServerTime = GetAuthoritativeServerTime();

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TM = World->GetTimerManager();
		TM.ClearTimer(Ch05OverheatTimer);
		TM.ClearTimer(Ch05BalanceHoldTimer);
		TM.ClearTimer(Ch05EndingLine2Timer);

		TM.SetTimer(
			Ch05OverheatTimer,
			this,
			&AATGameState::OnCh05OverheatTimeout,
			FMath::Max(5.0f, Ch05OverheatDuration),
			false);
	}

	EirenFinalChoice = EATFinalChoice::None;
	KaelFinalChoice = EATFinalChoice::None;
	Ch05BalanceHoldStartServerTime = -1.0;
	Ch05OverheatPausedAtServerTime = -1.0;
	Ch05OverheatPausedAccumulated = 0.0;
	Ch05OverheatStartServerTime = GetAuthoritativeServerTime();

	if (Ch05Ending != EATCh05EndingType::None)
	{
		Ch05Ending = EATCh05EndingType::None;
		OnRep_Ch05Ending();
	}

	SetChapter5Stage(EATChapter5Stage::FinalDecision);

	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("\u00c7EK\u0130RDEK")),
		FText::FromString(TEXT("A\u015f\u0131r\u0131 \u0131s\u0131nma ba\u015flad\u0131: 90 saniye. Son karar\u0131n\u0131z\u0131 verin.")),
		5.5f);
}

void AATGameState::OnCh05OverheatTimeout()
{
	if (!HasAuthority() || Chapter5Stage != EATChapter5Stage::FinalDecision)
	{
		return;
	}

	TriggerBadEndingAuthority(
		EATCh05EndingType::BadD_Timeout,
		TEXT("Karars\u0131zl\u0131k da bir karard\u0131r."));
}

void AATGameState::TriggerBadEndingAuthority(EATCh05EndingType EndingType, const TCHAR* CoreMessage)
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TM = World->GetTimerManager();
		TM.ClearTimer(Ch05OverheatTimer);
		TM.ClearTimer(Ch05BalanceHoldTimer);
		TM.ClearTimer(Ch05EndingLine2Timer);
	}

	Ch05BalanceHoldStartServerTime = -1.0;
	Ch05OverheatPausedAtServerTime = -1.0;
	Ch05OverheatPausedAccumulated = 0.0;
	Ch05Ending = EndingType;
	OnRep_Ch05Ending();
	SetChapter5Stage(EATChapter5Stage::BadEndingLocked);

	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("\u00c7EK\u0130RDEK")),
		FText::FromString(FString(CoreMessage) + TEXT(" (Herhangi bir konsola dokunarak son kontrol noktas\u0131ndan tekrar deneyin.)")),
		7.5f);
}

void AATGameState::CompleteBalanceEndingAuthority()
{
	if (!HasAuthority() || Chapter5Stage != EATChapter5Stage::FinalDecision)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TM = World->GetTimerManager();
		TM.ClearTimer(Ch05OverheatTimer);
		TM.ClearTimer(Ch05BalanceHoldTimer);
		TM.SetTimer(Ch05EndingLine2Timer, this, &AATGameState::PlayCh05EndingLine2, 6.0f, false);
	}

	Ch05Ending = EATCh05EndingType::Good_Balance;
	OnRep_Ch05Ending();
	SetChapter5Stage(EATChapter5Stage::BalanceAchieved);

	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("\u00c7EK\u0130RDEK")),
		FText::FromString(TEXT("\u0130ki zihin\u2026 ayn\u0131 karar\u0131 verdi. Ayr\u0131l\u0131kla d\u00f6n\u00fc\u015ft\u00fcr\u00fclemeyenler\u2026 birlikte \u00e7\u0131kmaya lay\u0131kt\u0131r.")),
		6.0f);
}

void AATGameState::PlayCh05EndingLine2()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("KALE")),
		FText::FromString(TEXT("T\u00fcm kap\u0131lar a\u00e7\u0131ld\u0131, cam tavan y\u00fckseliyor \u2014 b\u00fcy\u00fck kavu\u015fma meydan\u0131na y\u00fcr\u00fcy\u00fcn.")),
		6.0f);
}

void AATGameState::TriggerReunionFinaleSequenceAuthority()
{
	if (!HasAuthority() || bCh05FinaleStarted)
	{
		return;
	}

	bCh05FinaleStarted = true;
	SetChapter5Stage(EATChapter5Stage::ReunionFinale);
	LogChapterCompletionMetricsAuthority(5);

	if (UWorld* World = GetWorld())
	{
		FTimerManager& TM = World->GetTimerManager();
		TM.SetTimer(Ch05ReunionTimers[0], this, &AATGameState::PlayCh05ReunionBeat1, 0.5f, false);
		TM.SetTimer(Ch05ReunionTimers[1], this, &AATGameState::PlayCh05ReunionBeat2, 5.2f, false);
		TM.SetTimer(Ch05ReunionTimers[2], this, &AATGameState::PlayCh05ReunionBeat3, 10.0f, false);
		TM.SetTimer(Ch05ReunionTimers[3], this, &AATGameState::PlayCh05ReunionBeat4, 14.5f, false);
		TM.SetTimer(Ch05ReunionTimers[4], this, &AATGameState::PlayCh05ReunionBeat5, 19.0f, false);
		TM.SetTimer(Ch05ReunionTimers[5], this, &AATGameState::PlayCh05FinaleCredits, 25.8f, false);
	}
}

void AATGameState::PlayCh05ReunionBeat1()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("KAEL")),
		FText::FromString(TEXT("\u015eu an bile 'bir tuzak var m\u0131?' diye d\u00fc\u015f\u00fcn\u00fcyorum.")),
		4.5f);
}

void AATGameState::PlayCh05ReunionBeat2()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("EIREN")),
		FText::FromString(TEXT("Varsa bile\u2026 art\u0131k yaln\u0131z de\u011filiz.")),
		4.5f);
}

void AATGameState::PlayCh05ReunionBeat3()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("\u00c7EK\u0130RDEK")),
		FText::FromString(TEXT("Aktar\u0131m tamamland\u0131. Ba\u011flant\u0131 sonland\u0131r\u0131ld\u0131.")),
		4.2f);
}

void AATGameState::PlayCh05ReunionBeat4()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("MAREN & ILYA")),
		FText::FromString(TEXT("Te\u015fekk\u00fcrler.")),
		4.2f);
}

void AATGameState::PlayCh05ReunionBeat5()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("JENER\u0130K SONRASI // KAYIT NO. 1")),
		FText::FromString(TEXT("Kay\u0131t No. 1 \u2014 Ba\u015far\u0131l\u0131. Eiren'in cebindeki pusula titreyip uzak bir \u015fehrin y\u00f6n\u00fcn\u00fc g\u00f6sterdi.")),
		6.5f);
}

void AATGameState::PlayCh05FinaleCredits()
{
	Multicast_NotifyFinaleCreditsReady();
}

void AATGameState::Multicast_NotifyFinaleCreditsReady_Implementation()
{
	OnCh05FinaleCreditsReady.Broadcast();
}

void AATGameState::SetPowerAllocationAuthority(EATPowerAllocation NewAllocation)
{
	if (!HasAuthority() || CurrentPowerAllocation == NewAllocation)
	{
		return;
	}

	CurrentPowerAllocation = NewAllocation;
	OnRep_PowerAllocation();
}

void AATGameState::MarkCh04TapeHeardAuthority(EATPlayerRole ListenerRole)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ListenerRole == EATPlayerRole::Kael)
	{
		bCh04KaelTapeHeard = true;
	}
	else if (ListenerRole == EATPlayerRole::Eiren)
	{
		bCh04EirenTapeHeard = true;
	}

	if (!bCh04PactPlayed && bCh04KaelTapeHeard && bCh04EirenTapeHeard)
	{
		bCh04PactPlayed = true;
		if (Chapter4Stage == EATChapter4Stage::Intro || Chapter4Stage == EATChapter4Stage::PowerSharing)
		{
			SetChapter4Stage(EATChapter4Stage::TapesDiscovered);
		}

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(Ch04PactTimer1, this, &AATGameState::PlayCh04PactLine1, 5.5f, false);
			World->GetTimerManager().SetTimer(Ch04PactTimer2, this, &AATGameState::PlayCh04PactLine2, 11.2f, false);
		}
	}
}

void AATGameState::PlayCh04PactLine1()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("KAEL")),
		FText::FromString(TEXT("Eiren. Ben\u2026 hi\u00e7bir yere tek ba\u015f\u0131ma gitmeyece\u011fim. \u00c7\u0131k\u0131\u015f varsa, ikimiz i\u00e7in var. Yoksa, ikimize de yok.")),
		5.5f);
}

void AATGameState::PlayCh04PactLine2()
{
	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("EIREN")),
		FText::FromString(TEXT("\u2026O zaman bu kale yanl\u0131\u015f ki\u015fileri se\u00e7ti. \u00c7\u00fcnk\u00fc biz birbirimizi satmay\u0131z.")),
		5.0f);
}

void AATGameState::SetCheckpointAuthority(FName InTag, const FVector& InLocation, const FRotator& InRotation)
{
	SetCheckpointForRoleAuthority(EATPlayerRole::Eiren, InTag, InLocation, InRotation);
}

void AATGameState::SetCheckpointForRoleAuthority(EATPlayerRole InRole, FName InTag, const FVector& InLocation, const FRotator& InRotation)
{
	if (!HasAuthority())
	{
		return;
	}

	if (InRole == EATPlayerRole::Eiren || InRole == EATPlayerRole::None)
	{
		bHasActiveCheckpoint = true;
		CurrentCheckpointTag = InTag;
		CurrentCheckpointLocation = InLocation;
		CurrentCheckpointRotation = InRotation;
	}

	if (InRole == EATPlayerRole::Kael || InRole == EATPlayerRole::None)
	{
		bHasKaelCheckpoint = true;
		KaelCheckpointTag = InTag;
		KaelCheckpointLocation = InLocation;
		KaelCheckpointRotation = InRotation;
	}
}

bool AATGameState::HasCheckpointForRole(EATPlayerRole InRole) const
{
	if (InRole == EATPlayerRole::Kael)
	{
		return bHasKaelCheckpoint;
	}
	return bHasActiveCheckpoint;
}

FVector AATGameState::GetCheckpointLocationForRole(EATPlayerRole InRole) const
{
	return (InRole == EATPlayerRole::Kael) ? KaelCheckpointLocation : CurrentCheckpointLocation;
}

FRotator AATGameState::GetCheckpointRotationForRole(EATPlayerRole InRole) const
{
	return (InRole == EATPlayerRole::Kael) ? KaelCheckpointRotation : CurrentCheckpointRotation;
}

void AATGameState::OnRep_Chapter1Stage()
{
	OnChapter1StageChanged.Broadcast(Chapter1Stage);
}

void AATGameState::OnRep_Chapter2Stage()
{
	OnChapter2StageChanged.Broadcast(Chapter2Stage);
}

void AATGameState::OnRep_Chapter3Stage()
{
	OnChapter3StageChanged.Broadcast(Chapter3Stage);
}

void AATGameState::OnRep_Chapter4Stage()
{
	OnChapter4StageChanged.Broadcast(Chapter4Stage);
}

void AATGameState::OnRep_Chapter5Stage()
{
	OnChapter5StageChanged.Broadcast(Chapter5Stage);
}

void AATGameState::OnRep_Ch05Ending()
{
	OnCh05EndingChanged.Broadcast(Ch05Ending);
}

void AATGameState::OnRep_PowerAllocation()
{
	OnPowerAllocationChanged.Broadcast(CurrentPowerAllocation);
}

void AATGameState::SetInterludeReadyAuthority(EATPlayerRole InRole, bool bReady)
{
	if (!HasAuthority())
	{
		return;
	}

	bool bChanged = false;
	if (InRole == EATPlayerRole::Eiren && bEirenInterludeReady != bReady)
	{
		bEirenInterludeReady = bReady;
		bChanged = true;
	}
	else if (InRole == EATPlayerRole::Kael && bKaelInterludeReady != bReady)
	{
		bKaelInterludeReady = bReady;
		bChanged = true;
	}

	if (bChanged)
	{
		OnRep_InterludeReady();
	}
}

void AATGameState::ResetInterludeReadyAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	bEirenInterludeReady = false;
	bKaelInterludeReady = false;
	OnRep_InterludeReady();
}

int32 AATGameState::GetInterludeReadyCount() const
{
	return (bEirenInterludeReady ? 1 : 0) + (bKaelInterludeReady ? 1 : 0);
}

int32 AATGameState::GetInterludeRequiredCount() const
{
	const UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Standalone)
	{
		return 1;
	}

	int32 ActiveRoleCount = 0;
	for (const APlayerState* PS : PlayerArray)
	{
		if (const AATPlayerState* ATPS = Cast<AATPlayerState>(PS))
		{
			const EATPlayerRole PlayerRole = ATPS->GetPlayerRole();
			if (PlayerRole == EATPlayerRole::Eiren || PlayerRole == EATPlayerRole::Kael)
			{
				++ActiveRoleCount;
			}
		}
	}

	return FMath::Clamp(ActiveRoleCount, 1, 2);
}

bool AATGameState::IsRoleInterludeReady(EATPlayerRole InRole) const
{
	if (InRole == EATPlayerRole::Eiren)
	{
		return bEirenInterludeReady;
	}
	if (InRole == EATPlayerRole::Kael)
	{
		return bKaelInterludeReady;
	}
	return false;
}

void AATGameState::OnRep_InterludeReady()
{
	OnInterludeReadyChanged.Broadcast(GetInterludeReadyCount(), GetInterludeRequiredCount());
}

void AATGameState::Multicast_BroadcastRadioSignal_Implementation(const FATWalkieSignal& Signal)
{
	OnRadioSignalBroadcast.Broadcast(Signal);
}

void AATGameState::Multicast_BroadcastDialogue_Implementation(const FText& SpeakerName, const FText& DialogueLine, float Duration)
{
	OnDialogueBroadcast.Broadcast(SpeakerName, DialogueLine, Duration);
}

int32 AATGameState::ResolveChapterIndexFromWorld() const
{
	const UWorld* World = GetWorld();
	const FString MapName = World ? World->GetMapName() : FString();
	if (MapName.Contains(TEXT("Ch05"))) { return 5; }
	if (MapName.Contains(TEXT("Ch04"))) { return 4; }
	if (MapName.Contains(TEXT("Ch03"))) { return 3; }
	if (MapName.Contains(TEXT("Ch02"))) { return 2; }
	return 1;
}

void AATGameState::SetDifficultyAuthority(EATDifficulty NewDifficulty)
{
	if (!HasAuthority())
	{
		return;
	}
	ActiveDifficulty = NewDifficulty;
	ChapterMetrics.Difficulty = NewDifficulty;
}

FRandomStream AATGameState::GetSeededRandomStream(int32 Salt) const
{
	const int32 EffectiveSeed = (SessionSeed != 0) ? SessionSeed : 13579;
	return FRandomStream(EffectiveSeed ^ (Salt * 7919) ^ (ResolveChapterIndexFromWorld() * 313));
}

void AATGameState::BeginPuzzleTrackingAuthority(FName PuzzleId, const FText& AdaptiveHintTitle, const FText& AdaptiveHintBody)
{
	if (!HasAuthority() || PuzzleId.IsNone())
	{
		return;
	}

	if (ActivePuzzleId != PuzzleId)
	{
		ActivePuzzleId = PuzzleId;
		ActivePuzzleMistakes = 0;
		PuzzleLockoutEndServerTime = -1.0;
		bAdaptiveHintDeliveredForActivePuzzle = false;
	}

	PendingAdaptiveHintTitle = AdaptiveHintTitle;
	PendingAdaptiveHintBody = AdaptiveHintBody;

	if (UWorld* World = GetWorld())
	{
		const FATDifficultyConfig DiffCfg = GetDifficultyConfig();
		World->GetTimerManager().ClearTimer(AdaptiveHintTimerHandle);
		World->GetTimerManager().SetTimer(
			AdaptiveHintTimerHandle,
			this,
			&AATGameState::OnAdaptiveHintTimerElapsed,
			FMath::Max(15.0f, DiffCfg.HintTimeSeconds),
			false);
	}
}

void AATGameState::ResetPuzzleMistakesAuthority(FName PuzzleId)
{
	if (!HasAuthority())
	{
		return;
	}

	if (!PuzzleId.IsNone() && ActivePuzzleId != PuzzleId)
	{
		return;
	}

	ActivePuzzleMistakes = 0;
	PuzzleLockoutEndServerTime = -1.0;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AdaptiveHintTimerHandle);
	}
}

bool AATGameState::RegisterPuzzleMistakeAuthority(FName PuzzleId, const FText& ReasonText)
{
	if (!HasAuthority())
	{
		return false;
	}

	if (IsPuzzleLockedOut())
	{
		return true;
	}

	if (!PuzzleId.IsNone() && ActivePuzzleId != PuzzleId)
	{
		ActivePuzzleId = PuzzleId;
		ActivePuzzleMistakes = 0;
		bAdaptiveHintDeliveredForActivePuzzle = false;
	}

	++ActivePuzzleMistakes;
	++ChapterMetrics.MistakeCount;

	const FATDifficultyConfig DiffCfg = GetDifficultyConfig();
	UE_LOG(LogApartTogether, Log,
		TEXT("[PLAYTEST_METRIC] MISTAKE Chapter=%d Puzzle=%s ActiveMistakes=%d/%d TotalMistakes=%d"),
		ChapterMetrics.ChapterIndex, *PuzzleId.ToString(), ActivePuzzleMistakes,
		DiffCfg.MaxMistakesBeforeLockout, ChapterMetrics.MistakeCount);

	if (!bAdaptiveHintDeliveredForActivePuzzle && ActivePuzzleMistakes >= DiffCfg.HintMistakeThreshold)
	{
		TriggerAdaptiveHintAuthority(TEXT("MistakeThreshold"));
	}

	if (ActivePuzzleMistakes >= DiffCfg.MaxMistakesBeforeLockout)
	{
		ActivePuzzleMistakes = 0;
		PuzzleLockoutEndServerTime = GetAuthoritativeServerTime() + static_cast<double>(DiffCfg.LockoutSeconds);
		Multicast_BroadcastDialogue(
			FText::FromString(TEXT("S\u0130STEM ALARMI")),
			FText::Format(
				FText::FromString(TEXT("{0} \u2014 Hata limiti doldu! Panel {1} saniye kilitlendi.")),
				ReasonText,
				FText::AsNumber(FMath::RoundToInt(DiffCfg.LockoutSeconds))),
			4.5f);
		return true;
	}

	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("UYARI")),
		FText::Format(
			FText::FromString(TEXT("{0} ({1}/{2} hata)")),
			ReasonText,
			FText::AsNumber(ActivePuzzleMistakes),
			FText::AsNumber(DiffCfg.MaxMistakesBeforeLockout)),
		3.0f);
	return false;
}

bool AATGameState::IsPuzzleLockedOut() const
{
	return PuzzleLockoutEndServerTime > GetAuthoritativeServerTime();
}

float AATGameState::GetPuzzleLockoutRemainingSeconds() const
{
	if (PuzzleLockoutEndServerTime <= 0.0)
	{
		return 0.0f;
	}
	return FMath::Max(0.0f, static_cast<float>(PuzzleLockoutEndServerTime - GetAuthoritativeServerTime()));
}

void AATGameState::OnAdaptiveHintTimerElapsed()
{
	TriggerAdaptiveHintAuthority(TEXT("StallTimer"));
}

void AATGameState::TriggerAdaptiveHintAuthority(const FString& TriggerReason)
{
	if (!HasAuthority() || bAdaptiveHintDeliveredForActivePuzzle)
	{
		return;
	}

	if (PendingAdaptiveHintBody.IsEmpty() && PendingAdaptiveHintTitle.IsEmpty())
	{
		return;
	}

	bAdaptiveHintDeliveredForActivePuzzle = true;
	++ChapterMetrics.HintCount;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AdaptiveHintTimerHandle);
		const FName HintEntryId = FName(*FString::Printf(TEXT("Hint_%s"), *ActivePuzzleId.ToString()));
		FATNotebookEntry HintEntry;
		HintEntry.EntryId = HintEntryId;
		HintEntry.Title = PendingAdaptiveHintTitle.IsEmpty()
			? FText::FromString(TEXT("Ek Saha Notu (\u0130pucu)"))
			: PendingAdaptiveHintTitle;
		HintEntry.Description = PendingAdaptiveHintBody;
		HintEntry.RelatedSymbol = EATSymbolId::None;
		HintEntry.SequenceIndex = -1;

		for (TActorIterator<AATPlayerBase> It(World); It; ++It)
		{
			if (AATPlayerBase* Player = *It)
			{
				if (Player->HasNotebookAccess() && Player->GetNotebookComponent())
				{
					Player->GetNotebookComponent()->AddEntryAuthority(HintEntry);
				}
			}
		}
	}

	UE_LOG(LogApartTogether, Log,
		TEXT("[PLAYTEST_METRIC] ADAPTIVE_HINT Chapter=%d Puzzle=%s Reason=%s TotalHints=%d"),
		ChapterMetrics.ChapterIndex, *ActivePuzzleId.ToString(), *TriggerReason, ChapterMetrics.HintCount);

	Multicast_BroadcastDialogue(
		FText::FromString(TEXT("NOT DEFTER\u0130")),
		FText::FromString(TEXT("Yeni bir uyarlanabilir ipucu sayfas\u0131 eklendi [Tab / J].")),
		4.0f);
}

void AATGameState::RecordPlayerFallMetricAuthority()
{
	if (!HasAuthority())
	{
		return;
	}

	++ChapterMetrics.FallCount;
	UE_LOG(LogApartTogether, Log,
		TEXT("[PLAYTEST_METRIC] FALL Chapter=%d TotalFalls=%d"),
		ChapterMetrics.ChapterIndex, ChapterMetrics.FallCount);
}

void AATGameState::LogChapterCompletionMetricsAuthority(int32 CompletedChapterIndex)
{
	if (!HasAuthority())
	{
		return;
	}

	const double ElapsedSeconds = FMath::Max(0.0, GetAuthoritativeServerTime() - ChapterMetrics.StartServerTime);
	UE_LOG(LogApartTogether, Log,
		TEXT("[PLAYTEST_METRIC] CHAPTER_COMPLETE Chapter=%d ElapsedSec=%.1f ElapsedMin=%.2f Mistakes=%d Hints=%d Falls=%d Difficulty=%d Seed=%d"),
		CompletedChapterIndex,
		ElapsedSeconds,
		ElapsedSeconds / 60.0,
		ChapterMetrics.MistakeCount,
		ChapterMetrics.HintCount,
		ChapterMetrics.FallCount,
		static_cast<int32>(ActiveDifficulty),
		SessionSeed);
}

void AATGameState::SetDiscoveredCh04TapeCountAuthority(int32 NewCount)
{
	if (HasAuthority())
	{
		DiscoveredCh04TapeCount = FMath::Max(DiscoveredCh04TapeCount, NewCount);
	}
}

void AATGameState::UnlockAchievementAuthority(FName AchievementId, const FText& AchievementTitle)
{
	if (!HasAuthority() || AchievementId.IsNone() || SessionUnlockedAchievements.Contains(AchievementId))
	{
		return;
	}

	SessionUnlockedAchievements.Add(AchievementId);
	UE_LOG(LogApartTogether, Log,
		TEXT("[PLAYTEST_METRIC] ACHIEVEMENT_UNLOCKED Id=%s Chapter=%d"),
		*AchievementId.ToString(), ChapterMetrics.ChapterIndex);
	Multicast_NotifyAchievementUnlocked(AchievementId, AchievementTitle);
}

void AATGameState::Multicast_NotifyAchievementUnlocked_Implementation(FName AchievementId, const FText& AchievementTitle)
{
	if (UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (AATPlayerController* ATPC = Cast<AATPlayerController>(It->Get()))
			{
				if (ATPC->IsLocalController())
				{
					ATPC->UnlockAchievementInProfile(AchievementId);
				}
			}
		}
	}

	OnAchievementUnlocked.Broadcast(AchievementId, AchievementTitle);
	OnDialogueBroadcast.Broadcast(
		FText::FromString(TEXT("BA\u015eARIM A\u00c7ILDI")),
		AchievementTitle,
		5.5f);
}
