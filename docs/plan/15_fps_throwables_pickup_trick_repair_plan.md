# FPS Bomba, Pickup ve Silah Trick Onarım Planı

Tarih: 5 Kasım 2026. Durum: plan hazır; kod değişikliği bu turda yapılmadı. Başlangıç: `e7fea5d`.
Kapsam: [11a](11a_fps_combat_feedback.md) throwable davranışı, [11b](11b_fps_animation_interactions.md) etkileşim sözleşmesi ve son `704a101` teslimatının üç doğrulanmış hatası.
Mevcut passing testler kapı dışına çıkarılmaz; yeni davranış eski sözleşmeleri değiştirdiğinde testler önce güncellenir.
Kullanıcıya ait `docs/validation/*` ve `test_sanitizer_probe*` diff'leri bu işin commit'ine alınmaz.

## 1. Doğrulanan kök nedenler

| Kod | Belirti | Kök neden | Dayanak |
| :--- | :--- | :--- | :--- |
| B1 | Bomba sessizce kayboluyor | İnfilak mantıksal olarak işleniyor; ses, VFX ve kamera olayı üretilmiyor | `FpsThrowableExplosionBatch` yalnız hasar/flash tüketicisine gidiyor |
| B2 | Flashbang etkisiz | `throw_speed = 12.0` ve `fuse_seconds = 2.4` oyuncudan yaklaşık 25 m uzaklaştırıyor; `flash_radius = 11.0` dışında kalıyor | `[fps.throwable]` tek ortak değer |
| P1 | Silah alınamıyor | Pickup oyuncudan `forward_offset = 4.0` ileride, `reach_distance = 3.0` | `[fps.pickup]` |
| P2 | Pickup reddediliyor | Dört silah başta açık ve cephaneleri dolu; `fps_weapon_pickups_interact` işlemi reddediyor | `fps_weapon_pickups.c` |
| P3 | İki ayrı giriş yolu | `FpsWeaponPickupWorld.interact_held` kapı/buzdolabı/sedye `E` rising-edge dispatch'inden bağımsız | `fps_game_items.c`, `fps_weapon_pickups.c` |
| T1 | Kollar silahla birlikte 720° dönüyor | Tek dönüş hem silah hem kol transformuna uygulanıyor | `fps_viewmodel_anim.c`, `fps_weapon_pose.c` |
| T2 | Titrek görüntü | X ve Z eksenlerinde eşzamanlı Euler dönüşü | `fps_weapon_pose.c` |

## 2. Kesin iş sırası ve bağımlılıklar

| Sıra | Paket | Kapatır | Ön koşul | Somut sonuç |
| :--- | :--- | :--- | :--- | :--- |
| 1 | A00 | Hepsi | Yok | Bozuk davranışı yakalayan başarısız regresyon testleri ve taban ölçüm |
| 2 | A01 | B1 | A00 | Tek seferlik `FpsThrowableDetonation` olayı ve ses/VFX/kamera tüketicileri |
| 3 | A02 | B2 | A01 | Tür başına fırlatma/fitil ayarı, flash körlüğü, canavar körlük durumu |
| 4 | A03 | P1,P2,P3 | A00 | Pickup'lar ortak focus değerlendirmesinde, merkezi `E` dispatch'i |
| 5 | A04 | P2 | A03 | Başlangıç loadout'u, ilk alım/ammo alım/dolu durumu ve tooltip metinleri |
| 6 | A05 | T1,T2 | A00 | Ayrı silah/kol transformları ve aşamalı trick timeline'ı |
| 7 | A06 | Hepsi | A01–A05 | 30/60/144 FPS determinizmi, Debug/Release/ASan, compliance |
| 8 | A07 | Teslimat | A06 | Paket içi GPU snapshot'ları ve güncel `HospitalFPS.exe` |

Bir paketin kodu bittiğinde ilgili test veya kanıt eksikse paket kısmi sayılır; sonraki paket sessizce onu kapatamaz.

## 3. A00 Başarısız regresyon testleri ve taban

- Mevcut `test_fps_throwables`, `test_fps_weapon_pickups`, `test_fps_viewmodel_anim` ve `test_fps_weapon_pose` kapsamı okunur; eksik davranışlar için yeni vakalar önce kırmızı koşturulur.
- Flashbang fırlatma simülasyonu: varsayılan değerlerle patlama noktasının oyuncuya uzaklığı ölçülür ve `flash_radius` dışında kaldığı sayısal olarak kaydedilir.
- Pickup başlangıç durumu: `forward_offset` konumunun `reach_distance` dışında olduğu ve dört silahın açık/dolu olduğu testle kanıtlanır.
- Trick: silah ve kol rotasyonlarının aynı açıyı paylaştığı ve bitişte grip sapmasının ölçüldüğü karakterizasyon testi eklenir.
- Taban: Debug CTest sayıları, compliance çıktısı ve mevcut `HospitalFPS.exe` SHA256 kaydedilir.

## 4. A01 Bomba patlamalarını görünür kıl

### 4.1 Olay sözleşmesi

- `fps_throwables_step` her fitil bitişinde tam bir kez `FpsThrowableDetonation` üretir: pozisyon, tür, yarıçap, kaynak kimliği, jenerasyon ve tick.
- Aynı olay hasar, flash, ses, VFX ve kamera sarsıntısının tek girdisidir; hiçbir tüketici konumu kendisi yeniden hesaplamaz.
- Mevcut `FpsThrowableExplosionBatch` genişletilir; ayrı ikinci bir olay listesi açılmaz (DRY).
- Olay `FpsGameEventStream` içine yazılır; yazma kapasite yetersizliği `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED` döner.
- Bomba modeli ve havuz slotu yalnızca olay başarıyla yazıldıktan sonra serbest bırakılır; yazma hatasında slot aktif kalır ve sonraki adımda tekrar denenir.
- Jenerasyon kontrolü aynı slotun yeniden kullanımında çift patlamayı reddeder.

### 4.2 El bombası geri bildirimi

- Ses: `fps_audio.manifest` içine patlama klibi eklenir; `fps_audio_playback` olaydaki konumdan 3B spatial ses çalar.
- VFX: kısa ömürlü patlama ışığı, ateş/duman parçacıkları ve zemin izi `fps_effects` yolundan çizilir; parçacık havuzu sabit kapasitelidir.
- Kamera: mesafeye bağlı düşen kısa sarsıntı; `reduced_motion` açıkken kapalı.
- Ayar anahtarları: `grenade_light_radius`, `grenade_light_seconds`, `grenade_particle_count`, `grenade_shake_amplitude`, `grenade_shake_seconds`, `grenade_shake_radius`.

### 4.3 Flashbang geri bildirimi

- Parlama küresi (additive, kısa ömür), patlama sesi ve ekran beyazlaması aynı olaydan çıkar.
- Beyazlama şiddeti `distance_falloff × line_of_sight_factor` ile ölçeklenir; görüş hattı yoksa kısmi (`occluded_factor`), tamamen arkada ise sıfıra yakın değer.
- Bakış yönü ağırlığı: oyuncu patlamaya dönükse tam, arkasını dönmüşse azaltılmış.
- Ayar anahtarları: `flash_light_radius`, `flash_sphere_seconds`, `flash_occluded_factor`, `flash_facing_weight`, `flash_fade_seconds`.

### 4.4 Modül bölümü

- Yeni `fps_throwable_detonation` (olay üretimi) ve `fps_throwable_feedback` (ses/VFX/kamera dağıtımı) modülleri `src/game/` altında `.h/.c` çifti ve `tests/game/` karşılıklarıyla eklenir.
- Her dosya 300 satır altında kalır; `fps_throwables.c` büyürse tuning yükleme `fps_throwable_tuning` modülüne ayrılır.
- Hiçbir sihirli sayı kodda kalmaz; sabitler `*_defs.h` ve `fps_interactions.cfg` içinde.

## 5. A02 Fırlatma dengesi ve körlük

### 5.1 Tür başına fırlatma ayarı

- `[fps.throwable]` ortak `throw_speed`/`fuse_seconds` yerine tür başına anahtarlar: `grenade_throw_speed`, `grenade_upward_speed`, `grenade_fuse_seconds`, `flash_throw_speed`, `flash_upward_speed`, `flash_fuse_seconds`.
- Aday başlangıç değerleri: el bombası hız 9.0, fitil 2.0; flashbang hız 7.0, fitil 1.4. Nihai değerler A02 simülasyon testiyle seçilir.
- Hedef kural: flashbang patlama noktasının oyuncuya yatay uzaklığı `flash_radius` değerinin en çok yüzde 60'ı; el bombası uzaklığı `grenade_radius` değerinin en az 1.2 katı olacak şekilde güvenli ama kullanılabilir menzil.
- Yüklemede doğrulama: `fuse × speed` ürünü ile `drag` hesabı sınır dışına çıkıyorsa yapılandırma `ENGINE_RESULT_ERR_INVALID_ARGUMENT` ile reddedilir.
- Simülasyon testi hem düz zeminde hem duvara çarpan fırlatmada menzil sınırını doğrular.

### 5.2 Canavar körlüğü

- Yeni `FpsMonsterBlindness` durumu: kalan süre ve etki jenerasyonu; canavar başına sabit alan, heap yok.
- Flash etkisi canavara mesafe ve görüş hattı ile ölçeklenen `blind_seconds` kadar körlük verir.
- Kör canavar hedef seçmez, saldırı penceresi açmaz ve devam eden saldırıyı iptal eder; navigasyon son bilinen noktaya doğru yavaşlayarak gider.
- Süre bitince normal AI'ya döner; ölü canavar körlük almaz.
- Ayar anahtarları: `monster_blind_seconds`, `monster_blind_speed_factor`, `monster_blind_min_falloff`.
- Körlük `fps_monster_world` içinde tek yerde uygulanır; AI, saldırı ve görsel animasyon bu durumu okur.

## 6. A03 Pickup'ı gerçek etkileşim sistemine bağla

### 6.1 Focus birleşimi

- `fps_interaction_focus` aday listesi pickup'ları kapı, buzdolabı ve sedye ile aynı koni/mesafe/görüş hattı/histerezis değerlendirmesine alır.
- `fps_weapon_pickups_evaluate` ayrı focus üretmek yerine aday üretici olur; seçim tek yerde yapılır.
- Pickup adayları en yakın bakış hizalamasıyla yarışır; kapı ve pickup üst üste olduğunda mevcut öncelik kuralı geçerlidir.

### 6.2 Merkezi E dispatch

- `FpsWeaponPickupWorld.interact_held` alanı ve `interact_down` parametresi silinir; `fps_game_items.c` içindeki ayrı edge takibi kaldırılır.
- Mevcut merkezi `E` rising-edge dispatch'i odaklanan aday türüne göre `fps_weapon_pickups_interact`, kapı veya sedye yoluna yönlendirir.
- Tek `E` basışı tam bir kez işlem yapar; basılı tutmak tekrar tetiklemez.
- Duraklatma, ölüm ve sedyede yatma sırasında pickup alınmaz.

### 6.3 Yerleşim

- Pickup'lar oyuncu spawn konumuna göre bakış yönünde ve `reach_distance` içinde yerleşir: `forward_offset` ayarı `reach_distance` değerinin altında zorunlu kılınır (yükleme doğrulaması).
- Yerleşim konumu duvar/mobilya çarpışmasına karşı `fps_hospital_motion` ile doğrulanır; çakışırsa yanal kaydırılır.
- Konumlar zemin yüksekliği `floor_y` ve `lateral_spacing` ile hizalanır; her pickup görüş konisine girer.
- Ayar kontrolü: `forward_offset < reach_distance` ve koni yarım açısı ile `lateral_spacing` bileşimi her pickup'ı koni içinde bırakmalıdır.

## 7. A04 Başlangıç loadout'u ve alım kuralları

### 7.1 Başlangıç durumu

- Başlangıçta açık: AK-47 ve bıçak. Kilitli: P90, Glock, shotgun.
- Kilitli silahların başlangıç cephanesi sıfır; yerdeki pickup'lar bu üç silahı temsil eder.
- Konfigürasyon: `[fps.loadout]` bölümü `initial_unlocked_weapons`, `initial_equipped_weapon` anahtarlarıyla; geçersiz silah türü yükleme hatasıdır.

### 7.2 Alım sonuçları

| Durum | Davranış | Tooltip anahtarı |
| :--- | :--- | :--- |
| Silah kilitli | Silahı açar, `ammo_amount` verir ve kuşanır; pickup tüketilir | `LOCALE_KEY_FPS_PICKUP_TAKE_WEAPON` |
| Silah açık, rezerv dolu değil | Rezerv cephaneyi kapasiteye kadar doldurur; pickup tüketilir | `LOCALE_KEY_FPS_PICKUP_TAKE_AMMO` |
| Silah açık, rezerv dolu | Pickup tüketilmez; yerde kalır; ekranda uyarı | `LOCALE_KEY_FPS_PICKUP_AMMO_FULL` |

- Kısmi doldurma: kapasiteyi aşan miktar pickup'ta kalır mı yoksa kaybolur mu kararı ayar anahtarı `partial_refill_consumes_pickup` ile verilir; varsayılan kalan miktar pickup'ta tutulur.
- `FpsWeaponPickupResult` durum kodu (`TAKEN_WEAPON`, `TAKEN_AMMO`, `REJECTED_FULL`, `NONE`) döner; `out_taken` bool'u kaldırılır.
- Silah kuşanma `fps_weapon_inventory` slot geçişi üzerinden yapılır; reload ve trick sırasında kuşanma, mevcut iptal kurallarıyla tutarlıdır.

### 7.3 Yerelleştirme

- `en-US.loc` ve `tr-TR.loc` içine üç anahtar eklenir: `SİLAHI AL`, `CEPHANE AL`, `CEPHANE DOLU` (Türkçe), `TAKE WEAPON`, `TAKE AMMO`, `AMMO FULL` (İngilizce).
- Yeni anahtarlar `LOCALE_KEY_*` sabitleri olarak tanımlanır; Türkçe büyük harf İ/Ş karakterleri font atlasında doğrulanır (`noto_sans_*.fnt` 114 kod noktası kapsamı).
- Tooltip biçimlendirmesi mevcut rebind-duyarlı `E` etiketi ve `FpsHudTexts` önbelleğini kullanır; önbellek eleman sayısı güncellenir.
- Pickup tooltip'i sonucu önizler: aynı aday için durum her karede değerlendirilir ve seçilen metin anahtarı snapshot'a yazılır.

## 8. A05 Silah çevirme timeline'ı

### 8.1 Beş aşamalı timeline

| Aşama | Süre oranı (başlangıç) | Silah | Kollar |
| :--- | :--- | :--- | :--- |
| 1 Bileği gevşetme | 0.12 | Grip pozunda | Küçük bilek gevşetme |
| 2 Bırak ve kaldır | 0.22 | Elden ayrılıp `lift_height` kadar yükselir | Bilek açılır, eller serbest |
| 3 Tek eksende dönüş | 0.36 | `spin_turns` tam tur, yalnız yerel Z ekseni | Sabit; küçük IK izleme |
| 4 Yakalama | 0.18 | Grip konumuna iner | Bileğe doğru kapanır |
| 5 Grip'e dönüş | 0.12 | Normal grip transformuna yumuşak oturur | Normal grip pozu |

- Oranlar toplamı bire eşit olmalıdır; yükleme bunu doğrular ve ayrık aşama sınırlarını `FpsTrickPhase` sabitlerine bağlar.
- Aşama içi ilerleme `smoothstep(t) = t×t×(3 − 2×t)` ile hızlanır ve yavaşlar; dönüş açısı aşama 3 boyunca monotondur.
- Dönüş yalnız bir eksende uygulanır; eşzamanlı X/Z Euler dönüşü kaldırılır. Dönüş quaternion ile birleştirilir ve gimbal/titreme oluşmaz.

### 8.2 Ayrık transformlar

- `fps_weapon_pose` silah transformu ile kol transformunu ayrı çıktılar olarak döner (`weapon_transform`, `arms_transform`).
- Trick, silah transformuna `spin_rotation` ve `lift_offset` uygular; kol transformuna yalnız küçük bilek/IK ofseti uygular.
- Hand IK (`two_bone_ik`) yakalama aşamasında hedefi silah grip soketine kilitler; hedef erişilemezse mevcut `reach_ratio` kuralı geçerlidir.
- Bitişte silah transformu normal grip transformuna bire bir eşit atanır (son karede `weapon_transform = grip_transform`); sapma sıfır olmalıdır.

### 8.3 Deterministik engelleme

- Trick süresince ateş, reload, silah değiştirme ve yeni trick başlatma reddedilir; reddedilen girdi kuyruğa alınmaz ve trick bitince tekrar oynatılmaz.
- Trick yalnız bıçak olmayan, reload yapmayan, ölü olmayan ve duraklatılmamış durumda başlar.
- Ölüm, duraklatma, restart ve sedye girişinde trick iptal edilir ve silah tam grip pozuna döner.
- İlerleme sabit adım (`fixed_delta`) üzerinden sürülür; render yalnız `alpha` interpolasyonu yapar.

### 8.4 Ayarlar

- `[fps.weapon_trick]` bölümü: `duration_seconds`, `relax_ratio`, `lift_ratio`, `spin_ratio`, `catch_ratio`, `settle_ratio`, `lift_height`, `spin_turns`, `wrist_amplitude_degrees`, `catch_time_ratio`.
- Yükleme doğrulaması: oranlar toplamı bir, `spin_turns` pozitif tam sayı veya yarım değer, `lift_height` sınırlı, süre pozitif.
- Eksik veya aralık dışı zorunlu ayar yükleme hatasıdır; sessiz varsayılan yoktur.
- `fps_viewmodel_anim.c` 300 satırı aşarsa timeline `fps_weapon_trick` (`.h/.c` + test) modülüne taşınır.

## 9. A06 Test planı ve kabul ölçütleri

| Kabul | Test | Beklenen sonuç |
| :--- | :--- | :--- |
| El bombası tek patlama | `test_fps_throwable_detonation` | Fitil sonunda tam bir olay; ikinci adımda olay yok |
| Flashbang tek patlama | Aynı süit | Tam bir olay; slot serbest, jenerasyon artar |
| Aynı konum | `test_fps_throwable_feedback` | Ses, VFX ve hasar/flash aynı `Vec3` konumunu kullanır |
| Bomba kaldırma sırası | OOM/kapasite vakası | Olay yazılamazsa slot aktif kalır; sızıntı sıfır |
| Flash azalması | `test_fps_flash_exposure` | Görüş hattı ve mesafe arttıkça şiddet monoton azalır |
| Flash menzili | `test_fps_throwables` | Patlama noktası etki yarıçapının yüzde 60'ı içinde |
| Canavar körlüğü | `test_fps_monster_blindness` | Kör canavar hedeflemez/saldırmaz; süre sonunda döner |
| Pickup tooltip | `test_fps_weapon_pickups` | Bakılan pickup için `SİLAHI AL` tooltip'i çıkar |
| Tek E ile kuşanma | `test_fps_game_items` | Tek rising-edge ile silah açılır ve kuşanılır |
| Dolu cephane | Aynı süit | Pickup tüketilmez; `CEPHANE DOLU` çıkar |
| Cephane alma | Aynı süit | Rezerv artar; pickup tüketilir |
| Merkezi dispatch | `test_fps_interaction_focus` | Kapı/pickup tek `E` yolundan; `interact_held` yok |
| Trick FPS eşitliği | `test_fps_weapon_trick` | 30/60/144 FPS sonunda aynı silah transformu |
| Grip sapması | Aynı süit | Bitişte konum ve rotasyon sapması tam sıfır |
| Trick engelleme | Aynı süit | Ateş/reload/geçiş/tekrar trick animasyon boyunca reddedilir |
| Kol sabitliği | Aynı süit | Kol rotasyonu 720° dönmez; yalnız sınırlı bilek açısı |
| Yerelleştirme | `test_fps_hud_texts` | Üç yeni anahtar en-US ve tr-TR'de dolu |
| Ayar doğrulama | Tuning süitleri | Eksik, aralık dışı, oran toplamı ≠ 1 yapılandırması reddedilir |

- Her yeni modülün OOM taraması `active_allocated_bytes == 0` kanıtlar.
- Debug, Release ve `ninja-asan-ubsan` tam CTest geçer; `verify_compliance.ps1` 0 ihlal bildirir.
- 8 soruluk öz denetim her yeni fonksiyon için kayda geçirilir.

## 10. A07 Paket ve teslimat

- `ninja -C build/ninja-release` sonrası standalone paket yeniden üretilir (`build/fps-playable/HospitalFPS.exe`).
- Paket içi GPU snapshot'ları 1280×720 tr-TR çözünürlükte alınır ve incelenir: flash beyazlaması, el bombası patlaması, pickup tooltip'i, trick ortası ve trick sonrası grip.
- Paketteki yeni ses/shader/manifest dosyalarının hash'leri dağıtım manifestine işlenir; `HospitalFPS.exe` SHA256 kaydedilir.
- Native `engine_app.exe` ile paket içi snapshot eşitliği yeniden doğrulanır.
- Kanıt: `docs/validation/fps_throwables_pickup_trick_validation.md` (yeni).

## 11. Riskler ve kararlar

| Risk | Önlem |
| :--- | :--- |
| Tür başına ayar eski cfg'leri bozar | Yükleme zorunlu anahtarlarla reddeder; cfg ve test fixture'ları aynı turda güncellenir |
| Olay kapasitesi taşması patlamayı yutar | Yazma başarısızsa slot aktif kalır; kapasite testi ve telemetri sayacı |
| Pickup'ın görüş konisi dışında kalması | Yerleşim doğrulaması ve bakış konisi testi |
| Trick bitişinde sub-piksel sapma | Son karede grip transformu doğrudan atanır; sapma sıfır testi |
| Dosya 300 satırı aşar | Önceden bölünmüş modüller (`fps_throwable_detonation`, `fps_weapon_trick`) |
| Kullanıcıya ait diff'ler karışır | Yalnız görev dosyaları sahnelenir; diğerleri commit dışı kalır |

Önerilen uygulama başlangıcı: A00 başarısız testleri, ardından A01 bomba geri bildirimi → A03/A04 pickup → A05 trick → A06/A07. Uygulama yeni bir apply talimatıyla başlar.
