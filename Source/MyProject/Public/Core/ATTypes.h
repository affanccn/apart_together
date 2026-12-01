// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "ATTypes.generated.h"

UENUM(BlueprintType)
enum class EATPlayerRole : uint8
{
	None UMETA(DisplayName = "None"),
	Eiren UMETA(DisplayName = "Eiren"),
	Kael UMETA(DisplayName = "Kael")
};

UENUM(BlueprintType)
enum class EATChapter1Stage : uint8
{
	Awakening UMETA(DisplayName = "Awakening"),
	CellsUnlocked UMETA(DisplayName = "Cells Unlocked"),
	GlassEncounter UMETA(DisplayName = "Glass Encounter"),
	CabinsSeparated UMETA(DisplayName = "Cabins Separated"),
	Chapter1Complete UMETA(DisplayName = "Chapter 1 Complete")
};

UENUM(BlueprintType)
enum class EATChapter2Stage : uint8
{
	Intro UMETA(DisplayName = "Intro"),
	GearBridgePuzzle UMETA(DisplayName = "Gear Bridge Puzzle"),
	BridgeCollapsed UMETA(DisplayName = "Bridge Collapsed"),
	RescueComplete UMETA(DisplayName = "Rescue Complete"),
	Chapter2Complete UMETA(DisplayName = "Chapter 2 Complete")
};

UENUM(BlueprintType)
enum class EATChapter3Stage : uint8
{
	Intro UMETA(DisplayName = "Intro"),
	MazeNavigation UMETA(DisplayName = "Maze Navigation"),
	SteamTrapActive UMETA(DisplayName = "Steam Trap Active"),
	CenterEncounter UMETA(DisplayName = "Center Encounter"),
	Chapter3Complete UMETA(DisplayName = "Chapter 3 Complete")
};

UENUM(BlueprintType)
enum class EATChapter4Stage : uint8
{
	Intro UMETA(DisplayName = "Intro"),
	PowerSharing UMETA(DisplayName = "Power Sharing"),
	TapesDiscovered UMETA(DisplayName = "Tapes Discovered"),
	FinalSeparation UMETA(DisplayName = "Final Separation"),
	Chapter4Complete UMETA(DisplayName = "Chapter 4 Complete")
};

UENUM(BlueprintType)
enum class EATPowerAllocation : uint8
{
	Balanced UMETA(DisplayName = "Balanced"),
	EirenFull UMETA(DisplayName = "Eiren Full"),
	KaelFull UMETA(DisplayName = "Kael Full")
};

UENUM(BlueprintType)
enum class EATChapter5Stage : uint8
{
	Intro UMETA(DisplayName = "Intro"),
	CoreAlignment UMETA(DisplayName = "Core Alignment"),
	SecretBayOpen UMETA(DisplayName = "Secret Bay Open"),
	FinalDecision UMETA(DisplayName = "Final Decision"),
	BadEndingLocked UMETA(DisplayName = "Bad Ending Locked"),
	BalanceAchieved UMETA(DisplayName = "Balance Achieved"),
	ReunionFinale UMETA(DisplayName = "Reunion Finale")
};

UENUM(BlueprintType)
enum class EATFinalChoice : uint8
{
	None UMETA(DisplayName = "None"),
	OpenOwnDoor UMETA(DisplayName = "Open Own Door"),
	SelfSacrifice UMETA(DisplayName = "Self Sacrifice"),
	Wait UMETA(DisplayName = "Wait"),
	Balance UMETA(DisplayName = "Balance")
};

UENUM(BlueprintType)
enum class EATCh05EndingType : uint8
{
	None UMETA(DisplayName = "None"),
	BadA_MutualSelfishness UMETA(DisplayName = "Bad A - Mutual Selfishness"),
	BadB_OneSidedBetrayal UMETA(DisplayName = "Bad B - One-Sided Betrayal"),
	BadC_Sacrifice UMETA(DisplayName = "Bad C - Sacrifice"),
	BadD_Timeout UMETA(DisplayName = "Bad D - Timeout"),
	Good_Balance UMETA(DisplayName = "Good - Balance")
};

UENUM(BlueprintType)
enum class EATLockDirection : uint8
{
	Left UMETA(DisplayName = "Left"),
	Center UMETA(DisplayName = "Center"),
	Right UMETA(DisplayName = "Right")
};

UENUM(BlueprintType)
enum class EATSymbolId : uint8
{
	None UMETA(DisplayName = "None"),
	Gear UMETA(DisplayName = "Gear (Disli)"),
	Steam UMETA(DisplayName = "Steam (Buhar)"),
	Scale UMETA(DisplayName = "Scale (Terazi)"),
	Key UMETA(DisplayName = "Key (Anahtar)")
};

USTRUCT(BlueprintType)
struct MYPROJECT_API FATNotebookEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Notebook")
	FName EntryId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Notebook")
	FText Title;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Notebook")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Notebook")
	EATSymbolId RelatedSymbol = EATSymbolId::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Notebook")
	int32 SequenceIndex = -1;
};

USTRUCT(BlueprintType)
struct MYPROJECT_API FATWalkieSignal
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Walkie")
	EATPlayerRole SenderRole = EATPlayerRole::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Walkie")
	FName SignalTag = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Walkie")
	FText MessageText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ApartTogether|Walkie")
	double ServerTimestamp = 0.0;
};
