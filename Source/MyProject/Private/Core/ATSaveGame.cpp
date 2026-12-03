// Copyright Epic Games, Inc. All Rights Reserved.

#include "Core/ATSaveGame.h"
#include "Kismet/GameplayStatics.h"

const FString UATSaveGame::DefaultSlotName = TEXT("AT_PlayerProfile");

UATSaveGame* UATSaveGame::LoadOrCreate()
{
	if (UGameplayStatics::DoesSaveGameExist(DefaultSlotName, DefaultUserIndex))
	{
		if (UATSaveGame* Loaded = Cast<UATSaveGame>(UGameplayStatics::LoadGameFromSlot(DefaultSlotName, DefaultUserIndex)))
		{
			Loaded->MouseSensitivity = FMath::Clamp(Loaded->MouseSensitivity, 0.3f, 2.5f);
			Loaded->MasterVolume = FMath::Clamp(Loaded->MasterVolume, 0.0f, 1.0f);
			Loaded->MusicVolume = FMath::Clamp(Loaded->MusicVolume, 0.0f, 1.0f);
			Loaded->SFXVolume = FMath::Clamp(Loaded->SFXVolume, 0.0f, 1.0f);
			Loaded->AmbientVolume = FMath::Clamp(Loaded->AmbientVolume, 0.0f, 1.0f);
			Loaded->GraphicsPreset = FMath::Clamp(Loaded->GraphicsPreset, 0, 2);
			Loaded->DifficultyIndex = FMath::Clamp(Loaded->DifficultyIndex, 0, 2);
			Loaded->HighestUnlockedChapter = FMath::Clamp(Loaded->HighestUnlockedChapter, 1, 5);
			Loaded->LastPlayedChapter = FMath::Clamp(Loaded->LastPlayedChapter, 1, 5);
			return Loaded;
		}
	}

	return Cast<UATSaveGame>(UGameplayStatics::CreateSaveGameObject(UATSaveGame::StaticClass()));
}

bool UATSaveGame::SaveProfile(UATSaveGame* Profile)
{
	if (!Profile)
	{
		return false;
	}

	Profile->MouseSensitivity = FMath::Clamp(Profile->MouseSensitivity, 0.3f, 2.5f);
	Profile->MasterVolume = FMath::Clamp(Profile->MasterVolume, 0.0f, 1.0f);
	Profile->MusicVolume = FMath::Clamp(Profile->MusicVolume, 0.0f, 1.0f);
	Profile->SFXVolume = FMath::Clamp(Profile->SFXVolume, 0.0f, 1.0f);
	Profile->AmbientVolume = FMath::Clamp(Profile->AmbientVolume, 0.0f, 1.0f);
	Profile->GraphicsPreset = FMath::Clamp(Profile->GraphicsPreset, 0, 2);
	Profile->DifficultyIndex = FMath::Clamp(Profile->DifficultyIndex, 0, 2);
	Profile->HighestUnlockedChapter = FMath::Clamp(Profile->HighestUnlockedChapter, 1, 5);
	Profile->LastPlayedChapter = FMath::Clamp(Profile->LastPlayedChapter, 1, 5);

	return UGameplayStatics::SaveGameToSlot(Profile, DefaultSlotName, DefaultUserIndex);
}

void UATSaveGame::MergeNotebookEntries(const TArray<FATNotebookEntry>& InEntries)
{
	for (const FATNotebookEntry& Candidate : InEntries)
	{
		if (Candidate.EntryId.IsNone())
		{
			continue;
		}

		const bool bExists = SavedNotebookEntries.ContainsByPredicate([&Candidate](const FATNotebookEntry& Existing)
		{
			return Existing.EntryId == Candidate.EntryId;
		});

		if (!bExists)
		{
			SavedNotebookEntries.Add(Candidate);
		}
	}
}

bool UATSaveGame::UnlockAchievement(FName AchievementId)
{
	if (AchievementId.IsNone() || UnlockedAchievements.Contains(AchievementId))
	{
		return false;
	}

	UnlockedAchievements.Add(AchievementId);
	return true;
}
