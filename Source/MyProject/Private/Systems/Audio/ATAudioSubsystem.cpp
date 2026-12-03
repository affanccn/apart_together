// Copyright Epic Games, Inc. All Rights Reserved.

#include "Systems/Audio/ATAudioSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "MyProject.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundMix.h"

namespace ATAudioDefaults
{
	static const TCHAR* StoneFootstepCue = TEXT("/Game/Free_Sounds_Pack/cue/Rock_Impact_11_Cue.Rock_Impact_11_Cue");
	static const TCHAR* MetalFootstepCue = TEXT("/Game/Free_Sounds_Pack/cue/Shield_Metal_Impact_1-3_Cue.Shield_Metal_Impact_1-3_Cue");
	static const TCHAR* WoodFootstepCue = TEXT("/Game/Free_Sounds_Pack/cue/Wood_Move_2-1_Cue.Wood_Move_2-1_Cue");
	static const TCHAR* GlassFootstepCue = TEXT("/Game/Free_Sounds_Pack/cue/Hit_Generic_2-1_Cue.Hit_Generic_2-1_Cue");
}

void UATAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	Mechanical3DAttenuation = NewObject<USoundAttenuation>(this);
	if (Mechanical3DAttenuation)
	{
		Mechanical3DAttenuation->Attenuation.bAttenuate = true;
		Mechanical3DAttenuation->Attenuation.bSpatialize = true;
		Mechanical3DAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
		Mechanical3DAttenuation->Attenuation.AttenuationShapeExtents = FVector(260.0f, 0.0f, 0.0f);
		Mechanical3DAttenuation->Attenuation.FalloffDistance = 1750.0f;
		Mechanical3DAttenuation->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
	}

	Footstep3DAttenuation = NewObject<USoundAttenuation>(this);
	if (Footstep3DAttenuation)
	{
		Footstep3DAttenuation->Attenuation.bAttenuate = true;
		Footstep3DAttenuation->Attenuation.bSpatialize = true;
		Footstep3DAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
		Footstep3DAttenuation->Attenuation.AttenuationShapeExtents = FVector(120.0f, 0.0f, 0.0f);
		Footstep3DAttenuation->Attenuation.FalloffDistance = 950.0f;
		Footstep3DAttenuation->Attenuation.DistanceAlgorithm = EAttenuationDistanceModel::Logarithmic;
	}

	SharedMechanicalConcurrency = NewObject<USoundConcurrency>(this);
	if (SharedMechanicalConcurrency)
	{
		SharedMechanicalConcurrency->Concurrency.MaxCount = 4;
		SharedMechanicalConcurrency->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
	}

	SharedFootstepConcurrency = NewObject<USoundConcurrency>(this);
	if (SharedFootstepConcurrency)
	{
		SharedFootstepConcurrency->Concurrency.MaxCount = 3;
		SharedFootstepConcurrency->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
	}

	auto TryLoadMixObj = []<typename T>(const TCHAR* ObjectPath) -> T*
	{
		const FString ObjStr(ObjectPath);
		int32 DotIdx = INDEX_NONE;
		const FString PkgStr = ObjStr.FindChar(TEXT('.'), DotIdx) ? ObjStr.Left(DotIdx) : ObjStr;
		return FPackageName::DoesPackageExist(PkgStr) ? LoadObject<T>(nullptr, ObjectPath) : nullptr;
	};

	OptionalUserSoundMix = TryLoadMixObj.template operator()<USoundMix>(TEXT("/Game/ApartTogether/Audio/SM_UserVolumes.SM_UserVolumes"));
	OptionalMusicClass = TryLoadMixObj.template operator()<USoundClass>(TEXT("/Game/ApartTogether/Audio/SC_Music.SC_Music"));
	OptionalSFXClass = TryLoadMixObj.template operator()<USoundClass>(TEXT("/Game/ApartTogether/Audio/SC_SFX.SC_SFX"));
	OptionalAmbientClass = TryLoadMixObj.template operator()<USoundClass>(TEXT("/Game/ApartTogether/Audio/SC_Ambient.SC_Ambient"));
}

void UATAudioSubsystem::Deinitialize()
{
	StopAllAudio();
	SoundCache.Reset();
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

	if (USoundBase* AmbientSound = GetOrLoadSound(CuePath))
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
		TensionAsset = GetOrLoadSound(TEXT("/Game/Free_Sounds_Pack/cue/Ambient_Wind_Loop_1_Cue.Ambient_Wind_Loop_1_Cue"));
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
		Sound = GetOrLoadSound(TEXT("/Game/Free_Sounds_Pack/cue/Magical_Interface_5-1_Cue.Magical_Interface_5-1_Cue"));
	}

	if (Sound)
	{
		UGameplayStatics::PlaySound2D(WorldContextObject, Sound, 0.45f * MusicMixScale);
	}
}

USoundBase* UATAudioSubsystem::GetOrLoadSound(const TCHAR* ObjectPath)
{
	if (!ObjectPath || ObjectPath[0] == TEXT('\0'))
	{
		return nullptr;
	}

	const FString Key(ObjectPath);
	if (const TObjectPtr<USoundBase>* Cached = SoundCache.Find(Key))
	{
		if (IsValid(*Cached))
		{
			return Cached->Get();
		}
	}

	if (USoundBase* Loaded = LoadObject<USoundBase>(nullptr, ObjectPath))
	{
		SoundCache.Add(Key, Loaded);
		return Loaded;
	}

	return nullptr;
}

UATAudioSubsystem* UATAudioSubsystem::Get(const UObject* WorldContextObject)
{
	if (!WorldContextObject)
	{
		return nullptr;
	}

	if (UGameInstance* GI = UGameplayStatics::GetGameInstance(WorldContextObject))
	{
		return GI->GetSubsystem<UATAudioSubsystem>();
	}
	return nullptr;
}

USoundBase* UATAudioSubsystem::GetOrLoadSoundCached(const UObject* WorldContextObject, const TCHAR* ObjectPath)
{
	if (UATAudioSubsystem* Sub = Get(WorldContextObject))
	{
		return Sub->GetOrLoadSound(ObjectPath);
	}
	return ObjectPath ? LoadObject<USoundBase>(nullptr, ObjectPath) : nullptr;
}

void UATAudioSubsystem::PlayUISFX(const UObject* WorldContextObject, const TCHAR* AssetPath, float Volume, float Pitch)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World || World->GetNetMode() == NM_DedicatedServer || !AssetPath)
	{
		return;
	}

	UATAudioSubsystem* Sub = Get(WorldContextObject);
	USoundBase* Sound = Sub ? Sub->GetOrLoadSound(AssetPath) : LoadObject<USoundBase>(nullptr, AssetPath);
	if (!Sound)
	{
		return;
	}

	const float MixScale = Sub ? Sub->SFXMixScale : 1.0f;
	const float FinalVol = FMath::Max(0.0f, Volume * MixScale);
	if (FinalVol > KINDA_SMALL_NUMBER)
	{
		UGameplayStatics::PlaySound2D(WorldContextObject, Sound, FinalVol, Pitch);
	}
}

void UATAudioSubsystem::PlayWorldSFX(const UObject* WorldContextObject, USoundBase* Sound, const FVector& Location, float Volume, float Pitch)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World || World->GetNetMode() == NM_DedicatedServer || !Sound)
	{
		return;
	}

	UATAudioSubsystem* Sub = Get(WorldContextObject);
	const float MixScale = Sub ? Sub->SFXMixScale : 1.0f;
	const float FinalVol = FMath::Max(0.0f, Volume * MixScale);
	if (FinalVol <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		WorldContextObject,
		Sound,
		Location,
		FinalVol,
		Pitch,
		0.0f,
		Sub ? Sub->Mechanical3DAttenuation.Get() : nullptr,
		Sub ? Sub->SharedMechanicalConcurrency.Get() : nullptr);
}

void UATAudioSubsystem::PlayWorldSFXByPath(const UObject* WorldContextObject, const TCHAR* AssetPath, const FVector& Location, float Volume, float Pitch)
{
	if (!AssetPath)
	{
		return;
	}

	if (USoundBase* Sound = GetOrLoadSoundCached(WorldContextObject, AssetPath))
	{
		PlayWorldSFX(WorldContextObject, Sound, Location, Volume, Pitch);
	}
}

void UATAudioSubsystem::PlayFootstep3D(const UObject* WorldContextObject, uint8 SurfaceType, const FVector& Location, float Volume, float Pitch)
{
	const UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const TCHAR* CuePath = ATAudioDefaults::StoneFootstepCue;
	float AdjustedPitch = Pitch;
	float AdjustedVolume = Volume;
	switch (SurfaceType)
	{
	case 1: // Metal
		CuePath = ATAudioDefaults::MetalFootstepCue;
		AdjustedPitch *= 1.08f;
		AdjustedVolume *= 0.85f;
		break;
	case 2: // Wood
		CuePath = ATAudioDefaults::WoodFootstepCue;
		AdjustedPitch *= 1.02f;
		break;
	case 3: // Glass / Crystal
		CuePath = ATAudioDefaults::GlassFootstepCue;
		AdjustedPitch *= 1.24f;
		AdjustedVolume *= 0.80f;
		break;
	default:
		break;
	}

	UATAudioSubsystem* Sub = Get(WorldContextObject);
	USoundBase* Sound = Sub ? Sub->GetOrLoadSound(CuePath) : LoadObject<USoundBase>(nullptr, CuePath);
	if (!Sound)
	{
		return;
	}

	const float MixScale = Sub ? Sub->SFXMixScale : 1.0f;
	const float FinalVol = FMath::Max(0.0f, AdjustedVolume * MixScale);
	if (FinalVol <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	UGameplayStatics::PlaySoundAtLocation(
		WorldContextObject,
		Sound,
		Location,
		FinalVol,
		AdjustedPitch,
		0.0f,
		Sub ? Sub->Footstep3DAttenuation.Get() : nullptr,
		Sub ? Sub->SharedFootstepConcurrency.Get() : nullptr);
}

void UATAudioSubsystem::RefreshOptionalSoundMixOverrides()
{
	UWorld* World = GetWorld();
	if (!World || !OptionalUserSoundMix)
	{
		return;
	}

	if (!bSoundMixPushed)
	{
		UGameplayStatics::PushSoundMixModifier(World, OptionalUserSoundMix);
		bSoundMixPushed = true;
	}

	if (OptionalMusicClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, OptionalUserSoundMix, OptionalMusicClass, MusicMixScale, 1.0f, 0.1f, true);
	}
	if (OptionalSFXClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, OptionalUserSoundMix, OptionalSFXClass, SFXMixScale, 1.0f, 0.1f, true);
	}
	if (OptionalAmbientClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, OptionalUserSoundMix, OptionalAmbientClass, AmbientMixScale, 1.0f, 0.1f, true);
	}
}

void UATAudioSubsystem::ApplyMixVolumes(float InMusicVolume, float InSFXVolume, float InAmbientVolume)
{
	MusicMixScale = FMath::Clamp(InMusicVolume, 0.0f, 1.0f);
	SFXMixScale = FMath::Clamp(InSFXVolume, 0.0f, 1.0f);
	AmbientMixScale = FMath::Clamp(InAmbientVolume, 0.0f, 1.0f);

	if (IsValid(AmbientComp) && AmbientComp->IsPlaying())
	{
		AmbientComp->SetVolumeMultiplier(AmbientBaseVolume * AmbientMixScale * PauseDuckMultiplier);
	}
	if (IsValid(MusicComp) && MusicComp->IsPlaying())
	{
		MusicComp->SetVolumeMultiplier(MusicBaseVolume * MusicMixScale * PauseDuckMultiplier);
	}
	if (IsValid(TensionComp) && TensionComp->IsPlaying())
	{
		TensionComp->SetVolumeMultiplier(0.22f * AmbientMixScale);
	}

	RefreshOptionalSoundMixOverrides();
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
