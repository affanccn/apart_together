// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ATAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;
class UWorld;

/**
 * Centralized game-instance audio manager handling chapter ambient loops,
 * dynamic music layer / placeholder handling, pause ducking, tension layers,
 * and cross-chapter stingers without double-attenuating MasterVolume.
 */
UCLASS()
class MYPROJECT_API UATAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Syncs ambient loop and optional chapter music to the given world's chapter map. */
	void SyncChapterAudioForWorld(const UWorld* World);

	/** Plays chapter-specific ambient loop (with fade crossfade) for chapter 1..5. */
	void PlayChapterAmbient(int32 ChapterIndex, const FString& MapKey);

	/** Plays chapter background music if imported into /Game/ApartTogether/Audio/Music/. */
	void PlayChapterMusic(int32 ChapterIndex);

	/** Soft-ducks ambient & music loops when Pause / Overlay UI opens. */
	void SetPausedDucking(bool bPaused);

	/** Activates or fades out high-tension audio stinger layer (e.g. SteamTrap / FinalDecision). */
	void SetTensionLayerActive(bool bActive, float Intensity = 1.0f);

	/** Plays a 2D story/cinematic stinger by semantic tag. */
	void PlayStoryStinger(const UObject* WorldContextObject, FName StingerTag);

	/** Updates mix bus scaling factors without doubling FAudioDevice primary volume. */
	void ApplyMixVolumes(float InMusicVolume, float InAmbientVolume);

	/** Stops and cleans up active persistent audio components. */
	void StopAllAudio();

private:
	static int32 ResolveChapterIndexFromMapName(const FString& MapName);
	static USoundBase* TryLoadOptionalProjectSound(const TCHAR* ObjectPath, bool& bOutAssetPresent);

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AmbientComp;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicComp;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> TensionComp;

	FString ActiveAmbientMapKey;
	int32 ActiveMusicChapter = 0;

	float AmbientBaseVolume = 0.16f;
	float MusicBaseVolume = 0.42f;
	float AmbientMixScale = 0.90f;
	float MusicMixScale = 0.80f;
	float PauseDuckMultiplier = 1.0f;
	bool bLoggedMissingMusicPlaceholder = false;
};
