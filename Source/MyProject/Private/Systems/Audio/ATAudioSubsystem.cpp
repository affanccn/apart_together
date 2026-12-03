// Copyright Epic Games, Inc. All Rights Reserved.

#include "Systems/Audio/ATAudioSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "MyProject.h"
#include "Sound/SoundBase.h"

void UATAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}

void UATAudioSubsystem::Deinitialize()
{
	StopAllAudio();
	Super::Deinitialize();
}

int32 UATAudioSubsystem::ResolveChapterIndexFromMapName(const FString& MapName)
{
	if (MapName.Contains(TEXT("Ch05"))) { return 5; }
	if (MapName.Contains(TEXT("Ch04"))) { return 4; }
	if (MapName.Contains(TEXT("Ch03"))) { return 3; }
	if (MapName.Contains(TEXT("Ch02"))) { return 2; }
	return 1;
}

USoundBase* UATAudioSubsystem::TryLoadOptionalProjectSound(const TCHAR* ObjectPath, bool& bOutAssetPresent)
{
	bOutAssetPresent = false;
	if (!ObjectPath)
	{
		return nullptr;
	}

	const FString ObjectStr(ObjectPath);
	FString PackageStr = ObjectStr;
	int32 DotIdx = INDEX_NONE;
	if (ObjectStr.FindChar(TEXT('.'), DotIdx))
	{
		PackageStr = ObjectStr.Left(DotIdx);
	}

	if (!FPackageName::DoesPackageExist(PackageStr))
	{
		return nullptr;
	}

	bOutAssetPresent = true;
	return LoadObject<USoundBase>(nullptr, ObjectPath);
}

void UATAudioSubsystem::SyncChapterAudioForWorld(const UWorld* World)
{
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const FString MapKey = World->GetMapName();
	const int32 ChapterIndex = ResolveChapterIndexFromMapName(MapKey);

	if (!IsValid(AmbientComp) || !AmbientComp->IsPlaying() || ActiveAmbientMapKey != MapKey)
	{
		PlayChapterAmbient(ChapterIndex, MapKey);
	}

	if (!IsValid(MusicComp) || !MusicComp->IsPlaying() || ActiveMusicChapter != ChapterIndex)
	{
		PlayChapterMusic(ChapterIndex);
	}
}

void UATAudioSubsystem::PlayChapterAmbient(int32 ChapterIndex, const FString& MapKey)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (IsValid(AmbientComp))
	{
		AmbientComp->FadeOut(0.45f, 0.0f);
		AmbientComp = nullptr;
	}
	else
	{
		AmbientComp = nullptr;
	}

	// Replace Underwater_01_Cue in Ch03 with pitched deep cavern wind echo so there are no bubble artifacts.
	const TCHAR* CuePath = TEXT("/Game/Free_Sounds_Pack/cue/Ambient_Wind_Loop_1_Cue.Ambient_Wind_Loop_1_Cue");
	float PitchMultiplier = 1.0f;
	AmbientBaseVolume = 0.16f;

	switch (ChapterIndex)
	{
	case 2:
		CuePath = TEXT("/Game/Free_Sounds_Pack/cue/Fire_Burning_Loop_2_Cue.Fire_Burning_Loop_2_Cue");
		AmbientBaseVolume = 0.14f;
		PitchMultiplier = 0.94f;
		break;
	case 3:
		CuePath = TEXT("/Game/Free_Sounds_Pack/cue/Ambient_Wind_Loop_1_Cue.Ambient_Wind_Loop_1_Cue");
		AmbientBaseVolume = 0.14f;
		PitchMultiplier = 0.68f;
		break;
	case 4:
		CuePath = TEXT("/Game/Free_Sounds_Pack/cue/Fire_Burning_Loop_2_Cue.Fire_Burning_Loop_2_Cue");
		AmbientBaseVolume = 0.12f;
		PitchMultiplier = 0.78f;
		break;
	case 5:
		CuePath = TEXT("/Game/Free_Sounds_Pack/cue/Ambient_Wind_Loop_1_Cue.Ambient_Wind_Loop_1_Cue");
		AmbientBaseVolume = 0.15f;
		PitchMultiplier = 0.85f;
		break;
	default:
		break;
	}

	if (USoundBase* AmbientSound = LoadObject<USoundBase>(nullptr, CuePath))
	{
		const float EffectiveVol = AmbientBaseVolume * AmbientMixScale * PauseDuckMultiplier;
		AmbientComp = UGameplayStatics::SpawnSound2D(World, AmbientSound, EffectiveVol, PitchMultiplier);
		if (AmbientComp)
		{
			AmbientComp->bAutoDestroy = false;
			AmbientComp->bIsUISound = true;
			AmbientComp->FadeIn(0.65f, EffectiveVol);
			ActiveAmbientMapKey = MapKey;
		}
	}
}

void UATAudioSubsystem::PlayChapterMusic(int32 ChapterIndex)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (IsValid(MusicComp))
	{
		MusicComp->FadeOut(0.65f, 0.0f);
		MusicComp = nullptr;
	}
	else
	{
		MusicComp = nullptr;
	}

	const FString MusicPath = FString::Printf(
		TEXT("/Game/ApartTogether/Audio/Music/MUS_Ch%02d.MUS_Ch%02d"),
		FMath::Clamp(ChapterIndex, 1, 5),
		FMath::Clamp(ChapterIndex, 1, 5));

	bool bExists = false;
	if (USoundBase* MusicAsset = TryLoadOptionalProjectSound(*MusicPath, bExists))
	{
		const float EffectiveVol = MusicBaseVolume * MusicMixScale * PauseDuckMultiplier;
		MusicComp = UGameplayStatics::SpawnSound2D(World, MusicAsset, EffectiveVol, 1.0f);
		if (MusicComp)
		{
			MusicComp->bAutoDestroy = false;
			MusicComp->bIsUISound = true;
			MusicComp->FadeIn(1.1f, EffectiveVol);
			ActiveMusicChapter = ChapterIndex;
		}
	}
	else if (!bExists && !bLoggedMissingMusicPlaceholder)
	{
		bLoggedMissingMusicPlaceholder = true;
		UE_LOG(LogApartTogether, Log, TEXT("UATAudioSubsystem: Optional music track (%s) not imported yet; ambient bed active."), *MusicPath);
	}
}

void UATAudioSubsystem::SetPausedDucking(bool bPaused)
{
	PauseDuckMultiplier = bPaused ? 0.38f : 1.0f;

	if (IsValid(AmbientComp) && AmbientComp->IsPlaying())
	{
		AmbientComp->AdjustVolume(0.25f, AmbientBaseVolume * AmbientMixScale * PauseDuckMultiplier);
	}
	if (IsValid(MusicComp) && MusicComp->IsPlaying())
	{
		MusicComp->AdjustVolume(0.25f, MusicBaseVolume * MusicMixScale * PauseDuckMultiplier);
	}
}

void UATAudioSubsystem::SetTensionLayerActive(bool bActive, float Intensity)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!bActive)
	{
		if (IsValid(TensionComp))
		{
			TensionComp->FadeOut(0.5f, 0.0f);
		}
		TensionComp = nullptr;
		return;
	}

	bool bExists = false;
	USoundBase* TensionAsset = TryLoadOptionalProjectSound(
		TEXT("/Game/ApartTogether/Audio/SFX/SFX_SteamTension_Loop.SFX_SteamTension_Loop"),
		bExists);

	if (!TensionAsset)
	{
		TensionAsset = LoadObject<USoundBase>(nullptr, TEXT("/Game/Free_Sounds_Pack/cue/Ambient_Wind_Loop_1_Cue.Ambient_Wind_Loop_1_Cue"));
	}

	if (TensionAsset && !IsValid(TensionComp))
	{
		const float Vol = FMath::Clamp(Intensity, 0.1f, 1.0f) * 0.22f * AmbientMixScale;
		TensionComp = UGameplayStatics::SpawnSound2D(World, TensionAsset, Vol, 1.22f);
		if (TensionComp)
		{
			TensionComp->bAutoDestroy = false;
			TensionComp->bIsUISound = true;
			TensionComp->FadeIn(0.4f, Vol);
		}
	}
}

void UATAudioSubsystem::PlayStoryStinger(const UObject* WorldContextObject, FName StingerTag)
{
	if (!WorldContextObject)
	{
		return;
	}

	const TCHAR* CustomPath = (StingerTag == FName(TEXT("Ending")))
		? TEXT("/Game/ApartTogether/Audio/Music/MUS_Stinger_Ending.MUS_Stinger_Ending")
		: TEXT("/Game/ApartTogether/Audio/Music/MUS_Stinger_ChapterEnd.MUS_Stinger_ChapterEnd");

	bool bExists = false;
	USoundBase* Sound = TryLoadOptionalProjectSound(CustomPath, bExists);
	if (!Sound)
	{
		Sound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Free_Sounds_Pack/cue/Magical_Interface_5-1_Cue.Magical_Interface_5-1_Cue"));
	}

	if (Sound)
	{
		UGameplayStatics::PlaySound2D(WorldContextObject, Sound, 0.45f * MusicMixScale);
	}
}

void UATAudioSubsystem::ApplyMixVolumes(float InMusicVolume, float InAmbientVolume)
{
	MusicMixScale = FMath::Clamp(InMusicVolume, 0.0f, 1.0f);
	AmbientMixScale = FMath::Clamp(InAmbientVolume, 0.0f, 1.0f);

	if (IsValid(AmbientComp) && AmbientComp->IsPlaying())
	{
		AmbientComp->SetVolumeMultiplier(AmbientBaseVolume * AmbientMixScale * PauseDuckMultiplier);
	}
	if (IsValid(MusicComp) && MusicComp->IsPlaying())
	{
		MusicComp->SetVolumeMultiplier(MusicBaseVolume * MusicMixScale * PauseDuckMultiplier);
	}
}

void UATAudioSubsystem::StopAllAudio()
{
	if (IsValid(AmbientComp))
	{
		AmbientComp->Stop();
		AmbientComp->DestroyComponent();
	}
	AmbientComp = nullptr;

	if (IsValid(MusicComp))
	{
		MusicComp->Stop();
		MusicComp->DestroyComponent();
	}
	MusicComp = nullptr;

	if (IsValid(TensionComp))
	{
		TensionComp->Stop();
		TensionComp->DestroyComponent();
	}
	TensionComp = nullptr;

	ActiveAmbientMapKey.Reset();
	ActiveMusicChapter = 0;
}
