# 17a Girdi, Nişan Durumu ve Kamera Planı (K00–K02)

Ana belge: [17](17_fps_scope_sniper_plan.md). Başlangıç: `8843fb0`.

## 1. K00 Taban ve kırmızı testler

- Debug/Release CTest sayıları (384 suite, 1103 vaka, 663000 doğrulama), compliance çıktısı, `HospitalFPS.exe` SHA256 ve 1080p performans tabanı (`143.99` ort. FPS, p99 `7.67–7.90 ms`) kaydedilir.
- Tuş çakışma testi: `input_bindings.cfg` içinde `mouse:right`, `key:6`, `key:x` ve nefes için `key:lshift` kullanımı taranır. `lshift` zaten `fps_sprint`'e bağlıdır; çakışma bilinçlidir ve §3.3'teki bağlam kuralıyla çözülür. Test, aynı bağlamda iki eylemin aynı tuşu tüketmediğini kanıtlar.
- Kırmızı testler (bugün başarısız olmalı): sağ tık basışı hiçbir eylem üretmez; zoom yokken FOV `65` kalır; `FpsWeaponInventory.slots` uzunluğu 5'tir (6. slot reddedilir); `fps_recoil_compute_effective_spread` nişan çarpanını tanımaz; viewmodel `view_projection` ile çizildiği için FOV değişiminde ölçeği değişir (karakterizasyon testi, K02'de tersine çevrilir).
- Fare tekerleği: `InputDeviceState.mouse_wheel_y` kare sonunda sıfırlanıyor mu, birden çok kare tekrarlanıyor mu ölçülür (başsız sahte platform olayları); sonuç K01 tasarımını kilitler.
- Editör gömülü işlem: sağ tık olayının `engine_app.exe` penceresine ulaştığı doğrulanır.
- FBX envanteri (salt okunur): `scripts/inspect_fbx_inventory.py` (Blender ile) köşe/üçgen sayısı, düğüm hiyerarşisi, malzeme ve doku (gömülü mü harici mi), eksen/birim, animasyon ve iskelet varlığı raporlar; çıktı `docs/validation/fps_sniper_fbx_inventory.md`. K04 bu rapordan beslenir.
- Uzun hat ölçümü: başsız tarama `x = 0` ekseninde kapılar açıkken ve kapalıyken en uzun kesintisiz görüş mesafesini ve diğer en uzun beş hattı kaydeder (K08 girdisi).
- Hasar tabanı: zombi/sürünen/tank can değerleri ve AK47'nin her birini öldürme atışı sayısı tabloya yazılır; K05 sniper hasarını bundan türetir.

## 2. K01 Nişan eylemi ve `fps_aim` durumu

### 2.1 Girdi

- `FpsInputAction` listesine `FPS_INPUT_AIM`, `FPS_INPUT_ZOOM_CYCLE`, `FPS_INPUT_HOLD_BREATH` eklenir; `FPS_INPUT_SLOT6` `FPS_INPUT_SLOT5`'ten hemen sonra eklenir çünkü `fps_input.c:175` `FPS_INPUT_SLOT1 + index` aritmetiğiyle tarar (sona eklenirse 6. slot hiç taranmaz). `FPS_INPUT_ACTION_NAMES` aynı sırada genişler (`fps_slot6` slot5 sonrası; `fps_aim`, `fps_zoom_cycle`, `fps_hold_breath` sonda). Tablo uzunluğu `static_assert` ile `FPS_INPUT_ACTION_COUNT` ile eşitlenir (bugün elle senkron).
- `input_bindings.cfg`: `fps_aim = "mouse:right"`, `fps_slot6 = "key:6"`, `fps_zoom_cycle = "key:x"`, `fps_hold_breath = "key:lshift"`.
- `FpsGameInput` alanları: `bool aim_held`, `bool aim_pressed_edge`, `int32_t zoom_step` (tekerlek +1/-1, kare başına sınırlı), `bool zoom_cycle_edge`, `bool hold_breath`. Tekerlek `mouse_wheel_y` değerinin işareti ve eşiği cfg `wheel_deadzone` ile belirlenir; bir kare en çok bir kademe.
- Sağ tık yükselen kenarı `fps_input_read` içinde yakalanır ve kare bayrağı olarak taşınır; yalnız sabit adım tüketir (basış sabit adımlar arasında kaybolmaz, mevcut `interact` kenar mantığı yeniden kullanılır, DRY).
- Menü, duraklatma ve yardım ekranında sağ tık oyuna iletilmez; menüdeki `mouse_click` yalnız sol düğmeyle kalır.

### 2.2 Durum modülü

| Modül | Sorumluluk |
| :--- | :--- |
| `fps_aim_defs.h` | Durum, mod, kademe sınırı, cfg anahtarları, hata sabitleri |
| `fps_aim.c/.h` | `FpsAimState` ve sabit adım güncellemesi |
| `fps_aim_tuning.c/.h` | `fps_aim.cfg` ve silah kapsamı cfg'sini ayrıştırma/doğrulama |
| `fps_aim_rules.c/.h` | Nişanı engelleyen/kesen koşulların tek tablosu |

```
typedef struct FpsAimState {
    FpsAimPhase phase;
    float blend;
    float blend_previous;
    uint32_t zoom_stage;
    bool toggle_latched;
    uint32_t weapon_type_latched;
} FpsAimState;
```

- Fazlar: `IDLE`, `ENTERING`, `AIMED`, `EXITING`. `blend` 0..1, `smoothstep` ile `blend_seconds` (silah başına) sürede ilerler; geri dönüş girişle aynı süredir. `blend_previous` render enterpolasyonu içindir.
- Güncelleme saf fonksiyondur: `fps_aim_update(FpsAimState *, const FpsAimInput *, const FpsAimWeaponScope *, float dt)`; heap yok, global durum yok.
- Modlar: `HOLD` (basılı tut, bırakınca çık) ve `TOGGLE` (basış değiştirir). `TOGGLE` kilidi (`toggle_latched`) engel koşulunda temizlenir; kilidin takılı kalıp scope'u sonsuza açık bırakması testle engellenir.
- Zoom kademesi: `zoom_stage` silahın `zoom` listesinde dolaşır; tekerlek ±1 ile yukarı/aşağı (taşmada sabit kalır), `zoom_cycle` son kademeden ilke döner. Kademe değişimi `blend` değerini sıfırlamaz; yalnız etkin büyütmeyi `stage_blend_seconds` içinde yumuşatır.
- Silah değişiminde nişan zorla kesilir; kapsamsız silahta `aim_held` yok sayılır ve `ENTERING` hiç başlamaz.

### 2.3 Engel ve kesme kuralları (`fps_aim_rules`)

Tek tablo, her kural `(koşul, davranış)`; davranış `DENY_ENTER` veya `FORCE_EXIT`:

| Koşul | Davranış | Not |
| :--- | :--- | :--- |
| Ölü, duraklatılmış, oyun bitti | `FORCE_EXIT` | Mevcut `release` yoluyla aynı kare |
| Sedyede yatıyor / yükseliyor / alçalıyor | `DENY_ENTER`, `FORCE_EXIT` | `FpsGurneyPhase != STANDING` |
| El etkileşimi aktif (kapı/buzdolabı) | `DENY_ENTER`, `FORCE_EXIT` | `fps_hand_interaction` fazı `IDLE` değil |
| Silah hüneri (trick), bomba/flaş fırlatma | `FORCE_EXIT` | Eylem tamamlanana kadar `DENY_ENTER` |
| Yeniden doldurma | `FORCE_EXIT` (profil `exit_on_reload`) | Bitince basılıysa otomatik yeniden girilir |
| Silah değişimi/kuşanma animasyonu | `FORCE_EXIT` | `slot_switch` bitene dek `DENY_ENTER` |
| Koşu | Engel değil | Nişan koşuyu keser: nişan basılıyken koşu isteği yok sayılır (§3.3, K03); koşarken sağ tık hemen nişana geçer |
| Havada (zıplama) | Profil `allow_airborne`; sniper `0` | Diğer silahlar `1` |
| Bıçak vuruşu etkin | `FORCE_EXIT` | Bıçak zaten kapsamsız, savunma amaçlı |

Kurallar, mevcut `fps_combat`/`fps_game` durum alanlarından salt okunur `FpsAimContext` yapısıyla beslenir; `fps_aim_rules` oyun yapısını bilmez (Dependency Inversion).

### 2.4 Testler

- Basış/bırakış kenarı, 30/60/144 FPS: aynı basış dizisi aynı `blend` zaman eğrisini verir; tek karelik basış sabit adımlar arasında kaybolmaz.
- `HOLD` ve `TOGGLE`; her engel koşulu için ayrı vaka; `TOGGLE` kilidi engel sonrası temizlenir.
- Kapsamsız silahta eylem yok sayılır, hata dönmez; silah değişiminde `blend` sıfırlanır.
- Kademe: yukarı/aşağı sınır, döngü, kademe değişiminde `blend` korunur; tekerlek bir karede en çok bir kademe.
- Cfg: eksik/aralık dışı/NaN/çift anahtar reddedilir; OOM taraması; `fps_input` aksiyon tablosu uzunluk testi.

## 3. K02 Etkin FOV, duyarlılık ve viewmodel nişan hizalaması

### 3.1 Optik fonksiyonları (`fps_aim_optics.c/.h`, saf, heap yok)

| Fonksiyon | Tanım |
| :--- | :--- |
| `fps_aim_optics_magnification(state, scope)` | `lerp(1.0, zoom[stage], ease(blend))`; ease geçişi `blend` ile aynı eğri |
| `fps_aim_optics_effective_fov(base_fov, magnification)` | `2 * atan(tan(base/2) / magnification)`; açıyı bölmek değil, doğrusal görüntü büyütmesini korur |
| `fps_aim_optics_look_scale(magnification, scope_sensitivity)` | `scope_sensitivity / magnification`; 8× zoomda fare 8 kat daha az döner, imleç ekranda aynı kayma hissini verir |
| `fps_aim_optics_clamp(...)` | FOV'u `[min_fov, base_fov]` arasına sıkıştırır (`FPS_RENDER_MIN_FOV`/`MAX_FOV` mevcut) |

- `fps_gpu_camera_matrix_from_pose` imzasına `float effective_fov_degrees` eklenmez; ayrı yapı `FpsCameraOptics { float fov_degrees; float aspect; }` taşır (parametre şişmesini önler, Interface Segregation). Yazılım yolu `fps_view.c:171` aynı fonksiyondan beslenir; sabit `FPS_VIEW_FOV_DEFAULT_DEG` yalnız taban değer olarak kalır.
- Fare ve klavye bakışı (`fps_input.c:187–189`) `look_scale` ile çarpılır; ölçek `FpsGameInput`'a önceden uygulanmış değer olarak yazılır, oyun tarafı ölçekten habersizdir.
- `near_plane` zoomda değişmez; derinlik hassasiyeti `far_plane = 250` için yeterlidir, 8× zoomda z-çarpışma testi eklenir.
- Snapshot: `FpsRenderSnapshot.aim_blend`, `zoom_stage`, `magnification`; `fps_game_interpolation` `blend_previous → blend` lerp'ini kullanır. Oturum yeniden başlarken (`session_generation`) enterpolasyon yapılmaz (mevcut koruma).

### 3.2 Viewmodel hizalaması

- Her silah profiline yeni `sight_socket` (Vec3, normalize model uzayı): namluya paralel görüş hattının kameraya oturacağı nokta. `fps_weapon_sockets.json` ve `fps_weapons.cfg` birlikte güncellenir.
- Nişan poz çözümü `fps_viewmodel_ads.c/.h`: `ads_offset = -(R * (sight_socket - grip_socket) * scale) + (0, 0, eye_relief)`; `eye_relief` silah başına cfg. Böylece görüş hattı ekran ortasına kendiliğinden oturur, silah başına elle ofset ayarı gerekmez (DRY).
- `fps_weapon_pose_resolve` çıktısı `lerp(hip_pose, ads_pose, ease(blend))` ile karışır; kol IK çapası aynı karışımı kullanır (`fps_weapon_pose` bugün kol ve silahı aynı grip çapasından türetiyor).
- Viewmodel ayrı sabit-FOV projeksiyonla çizilir (`FpsCameraOptics.viewmodel_fov_degrees`, cfg `fps.viewmodel.fov_degrees`, varsayılan tabanla aynı 65); dünya zoom yaparken silah boyutu değişmez ve K00 karakterizasyon testi tersine çevrilir.
- Nişanda sallanma/yürüme bobbing çarpanı `scope.bob_scale` (varsayılan `0.15`) ile azalır; geri tepme camera-kick ve viewmodel kickback nişanda `scope.kick_scale` ile ölçeklenir.
- Çapraz hizalama: nişan sırasında namlu ucu (`muzzle`) nişangâhla aynı düzlemde olduğu için kurşun izi kameradan çıkıp muzzle'dan gider; mevcut `fps_shot` zaten muzzle-aware olduğundan davranış değişmez, K02 testi nişanda tracer'ın imleç hattına yakınsadığını doğrular.
- Nişan, viewmodel için yalnız AK47, P90, Glock'ta ilk kez etkinleşir; scope örtüsü gerektiren sniper K06'da `overlay` bayrağıyla ek davranış kazanır.

### 3.3 Koşu/nefes tuş bağlamı

`lshift` hem `fps_sprint` hem `fps_hold_breath` olduğundan: nişan `AIMED` (`blend >= aimed_threshold`) iken `fps_sprint` yok sayılır ve `fps_hold_breath` etkindir; nişan yokken tam tersi. Karar `fps_aim_rules` içinde tek yerde verilir; `fps_game_update` iki yolu ayrı ayrı bilmez.

### 3.4 Testler

- `effective_fov`: büyütme 1.0 → 65°, 2.0 → `2*atan(tan(32.5°)/2)`, tablo tabanlı sayısal beklenen; büyütme ≤ 0, NaN, sonsuz reddedilir.
- `look_scale`: 4× ve 8× için sayısal; duyarlılık çarpanı uç değerleri.
- Viewmodel: zoom 8× iken silahın ekran sınır kutusu değişmez (GPU snapshot testi, MockRHI); `ads_offset` sonrası `sight_socket` kamera eksenine 1e-4 içinde yakınsar.
- Enterpolasyon: 60 Hz sabit adım, 144 Hz çizim; `blend` monoton, atlama yok; yeniden başlatmada geçiş yok.
- Yazılım (`fps_view`) ve GPU yolu aynı FOV'u üretir (iki yolun sayısal eşitliği).
- Yerel GPU snapshot: AK47, P90, Glock; kalçadan ve nişanda 1280×720 yakalamalar incelenir.
