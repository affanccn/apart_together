// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/ATTypes.h"
#include "GameFramework/SaveGame.h"
#include "ATSaveGame.generated.h"

/**
 * Persistent player profile and progression save object for Apart Together.
 * Stores user settings (sensitivity, audio levels, graphics preset),
 * chapter progression (highest unlocked & last played chapter), and
 * discovered notebook clue entries.
 */
UCLASS()
class MYPROJECT_API UATSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	static const FString DefaultSlotName;
	static constexpr int32 DefaultUserIndex = 0;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Settings")
	float MouseSensitivity = 1.0f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Settings")
	float MasterVolume = 0.85f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Settings")
	float MusicVolume = 0.80f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Settings")
	float SFXVolume = 1.0f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Settings")
	float AmbientVolume = 0.90f;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Settings")
	int32 GraphicsPreset = 1;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Gameplay")
	int32 DifficultyIndex = 1;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Progression")
	TArray<FName> UnlockedAchievements;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Accessibility")
	bool bReduceMotion = false;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Accessibility")
	bool bInvertY = false;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Accessibility")
	bool bToggleWalkie = false;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Accessibility")
	bool bLargeSubtitles = false;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Progression")
	int32 HighestUnlockedChapter = 1;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Progression")
	int32 LastPlayedChapter = 1;

	UPROPERTY(SaveGame, BlueprintReadWrite, Category = "ApartTogether|Notebook")
	TArray<FATNotebookEntry> SavedNotebookEntries;

	/** Loads the existing player profile or allocates a fresh one with default values. */
	static UATSaveGame* LoadOrCreate();

	/** Saves the provided profile synchronously to the default local slot. */
	static bool SaveProfile(UATSaveGame* Profile);

	/** Merges unique notebook entries by EntryId without discarding previously saved clues. */
	void MergeNotebookEntries(const TArray<FATNotebookEntry>& InEntries);

	/** Unlocks an achievement persistently if not already unlocked. Returns true if newly added. */
	bool UnlockAchievement(FName AchievementId);
};
