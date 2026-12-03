# Third-Party Licenses & Audio Placeholder Inventory — *Apart Together*

This document tracks third-party asset packs referenced by the runtime project, currently active placeholder audio cues, and optional custom audio/music import targets.

---

## 1. Included Third-Party Runtime Assets

### `Content/Free_Sounds_Pack`
- **Source:** Fab / Unreal Engine Marketplace — *Free Sounds Pack*
- **Contents:** Sound Cues (`cue/*.uasset`) and Wave files (`wav/*.uasset`)
- **Current License Status:** Royalty-free Marketplace / Fab Standard License asset pack imported for prototyping and fallback SFX/ambient layers. No standalone `LICENSE.txt` file was shipped inside `Content/Free_Sounds_Pack/`.
- **Pre-Release Action Required:** Before commercial release (Steam / Epic Games Store), archive the Fab receipt / Marketplace license entitlement PDF alongside this repository and confirm attribution requirements under the Fab Standard License.

---

## 2. Active Placeholder Audio Cues (`Content/Free_Sounds_Pack/cue/*`)

The following cues are used as temporary runtime placeholders until bespoke steampunk-archaeological Foley / music assets are imported:

| System / Actor | Placeholder Cue Path | Notes / Replacement Goal |
| :--- | :--- | :--- |
| Ch01 / Ch03 / Ch05 Ambient Bed | `/Game/Free_Sounds_Pack/cue/Ambient_Wind_Loop_1_Cue` | Ch03 pitches down to `0.68x` (`UATAudioSubsystem`) to avoid water bubble artifacts |
| Ch02 / Ch04 Ambient Bed | `/Game/Free_Sounds_Pack/cue/Fire_Burning_Loop_2_Cue` | Boiler/furnace room placeholder rumble |
| Steam Tension Loop Fallback | `/Game/Free_Sounds_Pack/cue/Ambient_Wind_Loop_1_Cue` | Plays at `1.22x` pitch until `SFX_SteamTension_Loop` is imported |
| Chapter End / Finale Stinger Fallback | `/Game/Free_Sounds_Pack/cue/Magical_Interface_5-1_Cue` | Thematic replacement recommended (`MUS_Stinger_ChapterEnd`, `MUS_Stinger_Ending`) |
| Ch01 Dial Panel Solved | `/Game/Free_Sounds_Pack/cue/Magical_Interface_8-1_Cue` | Replace with brass ratchet/lock chime |
| Doors / Rail Cabin / Powered Barrier | `/Game/Free_Sounds_Pack/cue/Door_Open_4-1_Cue` | 3D attenuated via `Mechanical3DAttenuation` |
| Walkie-Talkie Squelch | `/Game/Free_Sounds_Pack/cue/Sci-Fi_Interface_8-1_Cue` | Replace Sci-Fi beep with analog brass radio squelch |
| UI Click / Lantern / Interaction | `/Game/Free_Sounds_Pack/cue/Interface_1-1_Cue`, `Interface_3-3_Cue`, `Whoosh_4-1_Cue`, `Book_Page_1-2_Cue` | 2D UI SFX via `UATAudioSubsystem::PlayUISFX` |
| Surface Footsteps (Stone / Metal / Wood / Glass) | `Rock_Impact_11_Cue`, `Shield_Metal_Impact_1-3_Cue`, `Wood_Move_2-1_Cue`, `Hit_Generic_2-1_Cue` | 3D attenuated via `Footstep3DAttenuation` |

---

## 3. Optional Custom Audio & Music Targets (Hooked in C++)

`UATAudioSubsystem` (`Source/MyProject/Private/Systems/Audio/ATAudioSubsystem.cpp`) automatically detects and plays the following optional assets via `FPackageName::DoesPackageExist` if you import them in the Unreal Editor:

- **Chapter Music (BGM):**
  - `/Game/ApartTogether/Audio/Music/MUS_Ch01` through `/Game/ApartTogether/Audio/Music/MUS_Ch05`
- **Cinematic Stingers:**
  - `/Game/ApartTogether/Audio/Music/MUS_Stinger_ChapterEnd`
  - `/Game/ApartTogether/Audio/Music/MUS_Stinger_Ending`
- **Custom Tension Loop:**
  - `/Game/ApartTogether/Audio/SFX/SFX_SteamTension_Loop`
- **Optional SoundMix & SoundClass Overrides:**
  - `/Game/ApartTogether/Audio/SM_UserVolumes`
  - `/Game/ApartTogether/Audio/SC_Music`, `/Game/ApartTogether/Audio/SC_SFX`, `/Game/ApartTogether/Audio/SC_Ambient`

---

## 4. Unused Marketplace Packs Excluded From Shipping Cook

The following directories remain untouched in the project Content folder for editor reference, and are excluded from Shipping builds via `Config/DefaultGame.ini` (`DirectoriesToNeverCook`) + `MapsToCook`:

- `/Game/Adventures_woman`
- `/Game/CR`
- `/Game/Fab`
- `/Game/Factory_Pack_V1`
- `/Game/NeonGrid`
- `/Game/UnrealBucket`
