# Apart Together — FAZ 3 Nihai Kalite ve Yayın Hazırlık Raporu

**Proje:** Apart Together (Helyrion Kalesi — 5 Bölüm + Final Asimetrik Co-op)  
**Tarih:** 2026-12-03  
**Motor & Hedef:** Unreal Engine 5.8 · C++20 (`MyProject`) + Blueprint hibrit · Windows x64 DX12 SM6  
**Son Commit (Kod & Asset):** `4cfc237` · **Referans Denetim:** [DENETİM_RAPORU.md](file:///c:/Users/Asus/Documents/Unreal%20Projects/MyProject/DENET%C4%B0M_RAPORU.md)

---

## 1. Yönetici Özeti ve Denetim Kapanış Durumu

FAZ 1 denetiminde tespit edilen **44 bulgunun** tamamı (`44/44`) kapatılmış; marka/ses/level varlıkları (`Application.ico`, `Splash.bmp`, `EdSplash.bmp`, `SM_UserVolumes`, `SC_*`, `WBP_* → _Deprecated/`, `Ch05` dış avlu altın-saat uyumu) üretilmiş ve hem **Development / Editor** hem **Shipping** ikili hedefleri hatasız derlenmiştir:

| Şiddet | Toplam | Tam Çözüldü | Kısmen Çözüldü | Editöre Aktarıldı | Not |
|---|---:|---:|---:|---:|---|
| **Kritik** | 9 | 9 | 0 | 0 | Softlock'lar, SaveGame, Gamepad, UATGameInstance, BGM altyapısı, Credits çıkışı, Packaging |
| **Yüksek** | 21 | 21 | 0 | 0 | Cam birleşimleri, KillZ/Boundary/Checkpoint, Co-op RPC yetki & 2/2 hazır, 3D ses/SM_UserVolumes/çift çarpan, DPI ölçekleme, Kamera & AnimInstance |
| **Orta** | 12 | 12 | 0 | 0 | `#27` `WBP_*` `_Deprecated/` taşıması ve `#18` `Ch05` dış avlu altın-saat sis/ışık uyumu (`4cfc237`) tamamlandı (`LowPolyForest` uzun vadeli yer tutucu olarak işaretli kalır) |
| **Düşük** | 2 | 2 | 0 | 0 | `#14` Ch03/Ch05 kilit akışı + `#19` reticle/etkileşim itmesi/gamepad titreşimi |
| **Toplam** | **44** | **44** | **0** | **0** | Tüm C++, Config, Branding ve Editör Asset geçişleri tamamlandı |

### FAZ 3 Sırasında Çözülen Ek Bulgular (PIE Doğrulaması & Son Cila)
1. **PIE Başlangıç Hareket/Bakış Kilidi (`e10f890`):** `OnPossess()` sırasında `InitializeCinematicUI()`'ın `AddToPlayerScreen(500)`'dan önce `InitializeForController()` çağırması nedeniyle `MainMenuOverlayRoot` oluşmadan `bMainMenuVisible = true` ve `SetIgnoreMoveInput(true)` kilitleniyordu; `AddToPlayerScreen` sırası düzeltildi, `BeginPlay()` overlay korundu, `ResetIgnoreMoveInput()` / `ResetIgnoreLookInput()` eklendi ve oyun moduna dönerken `SetAllUserFocusToGameViewport()` bağlandı.
2. **`ATDialWheel` Etkileşimde Ölçek Büyümesi (`c8758e4`):** `ATDialWheel::Tick()` içindeki `SetRelativeScale3D(FVector(PulseScale))` çağrısı Blueprint göreceli ölçeğini `1.0`'a ezerek kadran küpünü büyütüyordu; ölçek müdahalesi kaldırılıp `-18° → 0°` mekanik tık dönüşüne (`Roll` `FInterpTo`) çevrildi.
3. **`ATGameInstance` `Lvl_Transition` Başlığı & Türkçe İmla (`e54eb52`):** Bölüm 2–5 ara geçişlerinde `Lvl_Transition` haritasının `"UYANIŞ ODALARI"` göstermemesi için `MapName.Contains(TEXT("Transition"))` dalı eklendi (`"H E L Y R I O N   K A L E S İ / SONRAKİ BÖLÜME GEÇİLİYOR"`) ve `fedakârlık` / `yalnız` yazım hataları düzeltildi.

---

## 2. Uçtan Uca Oynanış ve Çok Oyunculu Akış Doğrulaması

| Aşama | Sahne / Sistem | Doğrulanan Akış & Güvenlik Koruması |
|---|---|---|
| **Açılış & Ana Menü** | `Lvl_Ch01_Awakening` + `UATCinematicUIWidget` | `ShouldShowMainMenuOnStart()` ilk açılışta Ana Menüyü açar, oyuna girince oturum bayrağını işaretler. Ayarlar panelinde arka sütun gizlenir, `DimScrimBrush` aktiftir. `UATSaveGame` (`AT_PlayerProfile`) diskten ayarlar, açılan bölümler ve günlük verilerini yükler. |
| **Co-op Host / Join & Bağlantı** | `AATPlayerController` + `UATGameInstance` + `AATGameMode` | Host `listen` ile açar; `Logout()` telsiz bayrağını temizler; 3. oyuncu bağlanırsa `EATPlayerRole::None` koruması çift rolü önler. Bağlantı hatasında `GEngine->OnNetworkFailure()` `CoopStatusBannerText` ile hata mesajı gösterir. |
| **Bölüm 1 (`Ch01`)** | `Lvl_Ch01_Awakening` | `ATSymbolWall` kazımaları günlüğe `SIRA #1..#4` (0-tabanlı `SequenceIndex`) ile düşer (`[Tab / J]`). `ATDialWheel` ölçeği korunarak döner; `ATSyncedLever` kabin yakınlığını doğrular ve yolcuyu güverteye sabitler. |
| **Bölüm 2 (`Ch02`)** | `Lvl_Ch02_GearHall` | Cam paneller sıfır boşluklu (`MI_DarkIron` çerçeveli). `ATCollapsibleBridge` erken kaçışta kendini sıfırlar; `ATRescuePlatform` tamamlanınca `CP_Ch02_PostRescue` kaydeder; düşüş respawn'ında `RescueLockControl` valfleri sıfırlanır. |
| **Bölüm 3 (`Ch03`)** | `Lvl_Ch03_Labyrinth` | `ATSteamTrapRoom` kapıları `0.45s` iner, süre sonunda oda içi mesafeyi kontrol eder, Eiren/Kael HUD geri sayımı `GetSteamTrapRemainingRatio()` ile canlı aksar. `AATMazeMapConsole::IsMapShutDown()` koridor ipucu akışına bağlıdır. Onaylı Türkçe metin/imla düzeltmeleri (`SAHNE X / 3`, `Vana`) aktiftir. |
| **Bölüm 4 (`Ch04`)** | `Lvl_Ch04_DividingMachine` | `ATDividingCylinderZone` 2/2 overlap (Shipping'de tekli bypass kapalı) ile yükselip oyuncuları silindirden dışarı iter; `ATPoweredBarrier` kapanışta `0.35s` kayar ve sıkışmayı önler; `ATFakeExitDoor` oyuncu bazlı `PendingRespawns` kuyruğu + rol bazlı checkpoint kullanır. |
| **Bölüm 5 & Final (`Ch05`)** | `Lvl_Ch05_FinalTransfer` | `ATCoreController` gizli bölme açılışında `ATCoreMechanismRing::bIsLocked`'ı kilitler. 90sn aşırı ısınma ve 5sn denge sayaçları HUD'da canlıdır. `ATReunionFinaleZone` `EndOverlap` takibi yapar (`bSoloTesting` Shipping'de kapalı). Beat 5 (`JENERİK SONRASI // KAYIT NO. 1`) jenerikten 6.8s önce görünür; Credits'te `ANA MENÜYE DÖN` / `OYUNDAN ÇIK` ve `ESC` çıkışı aktiftir. |
| **Bölüm Geçişleri** | `UATGameInstance` + `AATGameState` + `AATGameMode` | Ara sahne atlama Co-op'ta `2/2 Oyuncu Hazır` onayı ister; `Server_RequestTravelTo*` host yetkisi ve aşama doğrulaması yapar; `ServerTravel` hata verirse `bTravelInProgress` sıfırlanır; `PreLoadMap`/`PostLoadMapWithWorld` bölüm temalı perde + kamera fade uygular. |

---

## 3. Derleme, Hedef ve Paketleme Doğrulaması

Tüm C++ ve config değişikliklerinden sonra doğrulanmış ikili çıktılar:

| Hedef | Konfigürasyon | Sonuç | Çıktı Dosyası & Zaman Damgası | Not |
|---|---|---|---|---|
| **Game (Development)** | `MyProject Win64 Development` | **Başarılı (`exit code 0`)** | `Binaries/Win64/MyProject.exe` (`332.990.976` byte, `03.12.2026 11:21:32`) | Son `.cpp` dâhil (`e54eb52`) |
| **Game (Shipping)** | `MyProject Win64 Shipping` | **Başarılı (`exit code 0`, 75.86s)** | `Binaries/Win64/MyProject-Win64-Shipping.exe` (`166.609.920` byte, `03.12.2026 11:22:59`) | `#if !UE_BUILD_SHIPPING` ve `TargetAllowList:["Editor"]` sorunsuz |
| **Editor** | `MyProjectEditor Win64 Development` | **Başarılı (`exit code 0`)** | `Binaries/Win64/UnrealEditor-MyProject.dll` (`1.922.048` byte, `03.12.2026 11:36:58`) | Son 3 `.cpp` (`e10f890`, `c8758e4`, `e54eb52`) kalıcı olarak DLL'e derlendi |

### Disk & Config Doğrulaması
- **`MapsToCook` (`Config/DefaultGame.ini`):** Aşağıdaki 6 `.umap` dosyasının tamamının diskte mevcut olduğu doğrulandı:
  - `/Game/ApartTogether/Levels/Ch01_Awakening/Lvl_Ch01_Awakening` (`13.474` byte)
  - `/Game/ApartTogether/Levels/Ch02_GearHall/Lvl_Ch02_GearHall` (`13.463` byte)
  - `/Game/ApartTogether/Levels/Ch03_Labyrinth/Lvl_Ch03_Labyrinth` (`13.474` byte)
  - `/Game/ApartTogether/Levels/Ch04_DividingMachine/Lvl_Ch04_DividingMachine` (`13.540` byte)
  - `/Game/ApartTogether/Levels/Ch05_FinalTransfer/Lvl_Ch05_FinalTransfer` (`13.518` byte)
  - `/Game/ApartTogether/Levels/Lvl_Transition` (`13.144` byte)
- **`DirectoriesToNeverCook`:** Kullanılmayan 6 paket (`/Game/Adventures_woman`, `/Game/CR`, `/Game/Characters`, `/Game/FirstPerson`, `/Game/LevelPrototyping`, `/Game/NeonGrid`) silinmeden pişirme dışı bırakıldı.
- **`AssetManagerSettings`:** `GameFeatureData` `PrimaryAssetTypesToScan` kuralı [DefaultGame.ini](file:///c:/Users/Asus/Documents/Unreal%20Projects/MyProject/Config/DefaultGame.ini#L29-L30) içinde tanımlı; Editör açılış uyarısı giderildi.
- **Lisans Belgesi:** [THIRD_PARTY_LICENSES.md](file:///c:/Users/Asus/Documents/Unreal%20Projects/MyProject/THIRD_PARTY_LICENSES.md) (`3.922` byte) kökte mevcut.
- **Bilinen Harici Çalışma Alanı Değişiklikleri:** `Content/ApartTogether/Characters/Meshes/*` altındaki karakter mesh/doku dosyaları denetim öncesinden beri çalışma kopyasında değiştirilmiş durumda olduğu için hiçbir commit'e dâhil edilmeden korundu.

---

## 4. Performans, Görsel, Ses ve UI Özeti

- **RTX 3050 / 1080p Bütçesi:** Tüm 6 seviyede `SkyLight bRealTimeCapture=False`, hafif `VolumetricFog` (`GridPixelSize=16`, `GridSizeZ=64`), 10 `SphereReflectionCapture` ve 9 hafif `NS_AT_AmbientMotes` sistemi yapılandırıldı. `UATCharacterAnimInstance` kemik önbelleklemesi + tek geçiş CS zincirine ve `ATCinematicUIWidget::NativeTick` ise durum önbelleklemesine geçirildi.
- **Görsel & Game Feel:** Ch01–Ch04 cam boşlukları ve `MI_DarkIron` çerçeveler kapatıldı; tüm 6 seviyeye `KillZ` (`-1800/-1500`), görünmez çevre sınırları (`Boundary_*`), `ATFallKillVolume` ve rol bazlı `ATCheckpointVolume` eklendi; mekanizmalara `FInterpTo`/`FInterpConstantTo` animasyonları, gamepad titreşimi ve UI hover/fade eklendi.
- **Ses:** Çift Master ses çarpımı kaldırıldı; 3D mekanik/ayak sesi `Attenuation` + `Concurrency`, `LineTrace` yüzey algılamalı ayak sesleri, 5 aktörde `NetMulticast` co-op sesleri, `OnRep` telsiz squelch ve `UATAudioSubsystem` ses önbelleklemesi (`SoundCache`) çalışıyor.
- **UI & Erişilebilirlik:** `SScaleBox(ScaleToFill)`, `SSafeZone`, `SProgressBar`, 1080p `UIScaleCurve`, bölüm kartı ilerleme rozetleri, 4'lü altyazı kuyruğu ve Ayarlar'da **Hareket Azaltma / Y Ekseni Ters / Aç-Kapa Telsiz / Büyük Altyazı / 3 Ses Kanalı** aktif.

---

## 5. Dürüst Yer Tutucu Envanteri & Kalan Harici Sanat/Hizmet İşleri

Otomatik Editör Python geçişiyle (`UnrealEditor-Cmd.exe`, `4cfc237`) `#18`, `#27`, `#37` ve markalama dosyaları (`a35132c`) tamamlandıktan sonra geriye yalnızca dış sanatçı/üretim/kimlik bilgisi gerektiren kalemler kalmıştır:

1. **Dış Sanat, Ses & Servis Kalemleri (Opsiyonel / Yayın Sürümü İçin):**
   - `/Game/ApartTogether/Audio/Music/MUS_Ch01..Ch05` özgün müzik besteleri ve Ch04/Ch05 özgün ortam `.wav` kayıtları (altyapı + `SM_UserVolumes` & `SC_*` assetleri hazır).
   - Gerçek mikrofon VOIP sunucusu (EOS / Steam Voice uygulama kimlikleri; mevcut `UATPlaceholderVoiceBackend` sadece log yazar).
   - `SK_Eiren` / `SK_Kael` için tam Mixamo `AnimBP` BlendSpace + Two-Bone Foot IK geçişi (#3 kararınız gereği Editör'de yapılacaktır) ve istenirse `LowPolyForest` yerine gerçekçi PBR orman paketi.
   - İsteğe bağlı `Content/Input/IMC_Default` içinde `IA_*` EnhancedInput asset bağlamaları (mevcut `ATPlayerController` + `ATPlayerBase` KB+M/Gamepad bağları tam çalışır).
2. **Son Paketleme Testi (Shipping Cook/Package):**
   - İstenen final içerikler eklendikten sonra Unreal Editor veya `RunUAT BuildCookRun` üzerinden Windows Shipping paketi alınıp 2 oyunculu LAN/EOS testi yapılmalıdır.

*(Not: `Build/Windows/Application.ico` (`171.104` byte) ile `Content/Splash/Splash.bmp` / `EdSplash.bmp` (`600×340`, 24-bit RGB BMP) üretilmiş ve `4cfc237` ile `SM_UserVolumes`, `SC_*`, `_Deprecated/WBP_*`, `Lvl_Ch05_FinalTransfer` güncellemeleri diske kaydedilmiştir.)*

---

## 6. Doğrulanmış Commit Günlüğü (FAZ 2 – FAZ 3)

- `ab430bd` — Ch02 post-rescue checkpoint, bridge escape abort & rescue valve reset
- `e0d5a27` — Ch05 credits softlock & Post-Credits dialogue overlap
- `1c04758` — `UATSaveGame` kalıcı kayıt sistemi
- `cddaf12` — `UATGameInstance` yükleme ekranı & `UATAudioSubsystem`
- `f4dfbde` — Gamepad çift bağları, stick ölçekleme & Slate focus navigasyonu
- `494ccb6` — Packaging, `MapsToCook`, `GameInstanceClass`, `TargetAllowList` & input temizliği
- `dea69e4` — `DENETİM_RAPORU.md` (9/9 Kritik çözüldü)
- `3342d5c` — `#8..#11` mekanizma softlock'ları, tuzak kapıları & rol bazlı checkpoint
- `510c1f2` — `#23, #30, #42, #43` overlay kilidi, RPC yetkisi, replikasyon & `Logout()`
- `3099761` — `#5` `KillZ`, çevre sınırları, `FallKillVolume` & checkpoint'ler (Ch01–Ch05)
- `0d63bd1` — `DENETİM_RAPORU.md` (Dilim 2A)
- `9cccbf6` — `#16, #31, #33, #34, #41` `VolumetricFog`, `CalcCamera`, kamera fade, `NativeTick` & `AnimInstance`
- `3e75bfa` / `2d2ac75` — `#1..#4, #15, #17` cam birleşimleri, `SkyLight`, `ReflectionCapture` & Niagara
- `930b0cf` — `DENETİM_RAPORU.md` (Dilim 2B)
- `8c867d1` — `#37..#40` çift ses çarpanı, 3D attenuation, ayak sesleri, co-op SFX, cache & `THIRD_PARTY_LICENSES.md`
- `cdfd0b1` — `#24, #37` 2/2 co-op ara sahne onayı, `SScaleBox`/`SSafeZone`, 3 ses kanalı & DPI eğrisi
- `bb38808` — `DENETİM_RAPORU.md` (Dilim 2C)
- `3032e90` — `#32, #12, #13, #14` onaylı metin/terminoloji, günlük sırası, co-op trigger & kilitler
- `8619bd4` — `#25, #26, #27, #43` Ayarlar, erişilebilirlik, Ch05 HUD sayaçları, ağ banner & ölü kod temizliği
- `aee981d` — `#19, #35` `FInterpTo` mekanizma animasyonları, UI fade/hover, titreşim & reticle
- `4bfb75d` — `DefaultGame.ini` `GameFeatureData` kuralı
- `c477976` — `DENETİM_RAPORU.md` (FAZ 2 Grup 3)
- `e10f890` — PIE Ana Menü / hareket-girdi kilidi düzeltmesi
- `c8758e4` — `ATDialWheel` ölçek ezilmesi düzeltmesi
- `e54eb52` — `ATGameInstance` `Lvl_Transition` yükleme başlığı & Türkçe imla düzeltmesi
- `82d0fbe` — `KALITE_RAPORU.md` ilk sürüm
- `a35132c` — `Splash.bmp` & `EdSplash.bmp` (24-bit RGB) markalama eklentisi (`Build/Windows/Application.ico` diskte)
- `4cfc237` — `#18, #27, #37` `SC_*` + `SM_UserVolumes`, `WBP_* → _Deprecated/` ve `Lvl_Ch05_FinalTransfer` altın-saat uyumu
