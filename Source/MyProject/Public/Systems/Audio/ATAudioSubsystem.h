// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ATAudioSubsystem.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundBase;
class USoundClass;
class USoundConcurrency;
class USoundMix;
class UWorld;

/**
 * Centralized game-instance audio manager handling chapter ambient loops,
 * dynamic music layer / placeholder handling, pause ducking, tension layers,
 * shared 3D attenuation/concurrency, cached cue loading, and cross-chapter stingers
 * without double-attenuating MasterVolume.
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
	void ApplyMixVolumes(float InMusicVolume, float InSFXVolume, float InAmbientVolume);

	float GetMusicMixScale() const { return MusicMixScale; }
	float GetSFXMixScale() const { return SFXMixScale; }
	float GetAmbientMixScale() const { return AmbientMixScale; }

	/** Loads and caches a sound cue/wave on first request to eliminate hot-path LoadObject stalls. */
	USoundBase* GetOrLoadSound(const TCHAR* ObjectPath);

	static UATAudioSubsystem* Get(const UObject* WorldContextObject);
	static USoundBase* GetOrLoadSoundCached(const UObject* WorldContextObject, const TCHAR* ObjectPath);

	/** Plays a 2D UI sound scaled only by SFXMixScale (never doubled by MasterVolume). */
	static void PlayUISFX(const UObject* WorldContextObject, const TCHAR* AssetPath, float Volume = 0.50f, float Pitch = 1.0f);

	/** Plays a 3D world sound with shared mechanical attenuation & concurrency, scaled by SFXMixScale. */
	static void PlayWorldSFX(const UObject* WorldContextObject, USoundBase* Sound, const FVector& Location, float Volume = 1.0f, float Pitch = 1.0f);

	/** Plays a cached 3D world sound by asset path. */
	static void PlayWorldSFXByPath(const UObject* WorldContextObject, const TCHAR* AssetPath, const FVector& Location, float Volume = 1.0f, float Pitch = 1.0f);

	/** Plays a surface-matched 3D footstep cue (0=Stone, 1=Metal, 2=Wood, 3=Glass). */
	static void PlayFootstep3D(const UObject* WorldContextObject, uint8 SurfaceType, const FVector& Location, float Volume = 0.24f, float Pitch = 1.0f);

	/** Stops and cleans up active persistent audio components. */
	void StopAllAudio();

private:
	static int32 ResolveChapterIndexFromMapName(const FString& MapName);
	static USoundBase* TryLoadOptionalProjectSound(const TCHAR* ObjectPath, bool& bOutAssetPresent);
	void RefreshOptionalSoundMixOverrides();

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> AmbientComp;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MusicComp;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> TensionComp;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> Mechanical3DAttenuation;

	UPROPERTY(Transient)
	TObjectPtr<USoundAttenuation> Footstep3DAttenuation;

	UPROPERTY(Transient)
	TObjectPtr<USoundConcurrency> SharedMechanicalConcurrency;

	UPROPERTY(Transient)
	TObjectPtr<USoundConcurrency> SharedFootstepConcurrency;

	UPROPERTY(Transient)
	TObjectPtr<USoundMix> OptionalUserSoundMix;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> OptionalMusicClass;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> OptionalSFXClass;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> OptionalAmbientClass;

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<USoundBase>> SoundCache;

	FString ActiveAmbientMapKey;
	int32 ActiveMusicChapter = 0;

	float AmbientBaseVolume = 0.16f;
	float MusicBaseVolume = 0.42f;
	float AmbientMixScale = 0.90f;
	float MusicMixScale = 0.80f;
	float SFXMixScale = 1.0f;
	float PauseDuckMultiplier = 1.0f;
	bool bLoggedMissingMusicPlaceholder = false;
	bool bSoundMixPushed = false;
};
