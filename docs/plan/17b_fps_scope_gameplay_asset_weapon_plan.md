# 17b Nişan Etkisi, Sniper Varlığı ve Silah Planı (K03–K05)

Ana belge: [17](17_fps_scope_sniper_plan.md). Başlangıç: `8843fb0`.

## 1. K03 Nişanın oynanışa etkisi

Tüm etkiler `FpsAimState.blend` ve silahın `scope` profilinden türetilir; silah başına özel `if` yoktur.

| Etki | Formül | Sniper (başlangıç) | AK47 / P90 / Glock |
| :--- | :--- | :--- | :--- |
| Saçılma | `spread * lerp(1, spread_scale, ease(blend))` | `spread_scale = 0.02` | `0.45 / 0.55 / 0.60` |
| Hareket saçılması | nişanda hareket halinde `+ move_spread_degrees * hız oranı` | `2.5°` | `0.4° / 0.3° / 0.2°` |
| Geri tepme | `kick * lerp(1, kick_scale, ease(blend))` (kamera ve viewmodel) | `0.85` | `0.75 / 0.80 / 0.85` |
| Yürüme hızı | `hız * lerp(1, move_scale, ease(blend))` | `0.40` | `0.65 / 0.70 / 0.75` |
| Bobbing | `bob_scale` | `0.05` | `0.15` |
| Koşu | nişan basılıyken yok sayılır | evet | evet |

- Mevcut `fps_recoil_compute_effective_spread` imzası `(state, profile, player)` olduğundan nişan çarpanı `FpsAimModifiers { float spread_scale; float kick_scale; float move_scale; }` yapısıyla dışarıdan verilir; `fps_recoil` nişan durumunu tanımaz (Dependency Inversion). Çarpan hesabı `fps_aim_modifiers.c/.h` içinde tek yerdedir.
- Duruş (`FPS_STANCE_*`) çarpanları ile nişan çarpanı çarpılır; çömelmiş/yatmış nişan ek isabet kazandırır; ikisinin birleşimi alt sınırı `min_spread_degrees` ile korunur (sıfır saçılma değil, sniper için `0.01°`).
- Dinamik crosshair boşluğu (`fps_recoil_crosshair_gap`) nişanda sıfıra yumuşar; kalça crosshair'i `blend` ile söner (K06).
- Tüm sabitler `fps_weapons.cfg` `[fps.<silah>.scope]` bölümünden gelir; eksik anahtar reddedilir, sessiz varsayılan yoktur (bugünkü şema politikası).
- Mevcut silah davranışı: bıçak ve pompalıda `scope.enabled = 0`; tüm çarpanlar `1.0` olduğu için hesap kimlik dönüşümüdür. Altın değer testi, kapsamsız silahların hasar/saçılma/geri tepme çıktılarının önceki sürümle bitsel aynı olduğunu kanıtlar.

### 1.1 Testler

- Her çarpan için `blend = 0, 0.5, 1` sayısal beklenen; hareket/çömelme/yatma birleşimleri; alt sınır korunur.
- Aynı atış sırası nişanlı ve nişansız çalıştırılır: nişanlı yayılma toplamı ortalamada daha küçüktür (tohumlu, deterministik).
- Koşu isteği nişanla birlikte: hız `FPS_SPEED_STAND * move_scale`, koşu hızı değil; nişan bırakılınca koşu hemen döner.
- 30/60/144 FPS: bir saniyelik nişan yürüyüşü aynı konumu ±1e-4 ile verir.

## 2. K04 Sniper varlık hattı (`Anti+Mat+Rifle.fbx` → `mesh3d`)

### 2.1 Kaynak

- Dosya: `C:\Users\Syrox\Desktop\Anti+Mat+Rifle.fbx`, 855388 bayt, `Kaydara FBX Binary`. Düğümler `rifle`, `magazine`, `scope`; geometriler `Mesh.001`–`Mesh.012` ve adsız ana `Mesh`; malzemeler `Rifle.001`, `scope.001`.
- Kaynak dosyaya yazılmaz; yalnız SHA256 ve boyut kaydedilir (mevcut `.blend` kaynaklarıyla aynı politika). Lisans bilinmiyor: `data/licenses/fps_sniper_source.json` "kullanıcı sağlamış, lisans doğrulanmadı" kaydı taşır; başka kaynaktan indirme yapılmaz.

### 2.2 İçe aktarma

- `scripts/prepare_fps_weapons.py` 90 satırdır; yeni `loader` alanı (`blend` varsayılan, `fbx`) eklenir. FBX için Blender 5.2 başsız çalışır; içe aktarma girişi sürüme göre `bpy.ops.wm.fbx_import` ile `bpy.ops.import_scene.fbx` arasında denenir, ikisi de yoksa açık hata verir (sessiz düşüş yok).
- `fps_weapons_import.json`'a iki kayıt: `fps_sniper.obj` (gövde + dürbün + sürgü gibi sabit parçalar) ve `fps_sniper_mag.obj` (`parent_file: fps_sniper.obj`, yalnız `magazine` düğümü altındaki geometriler). Hangi `Mesh.00x` hangi düğüme ait olduğu K00 envanter raporundan okunur ve `objects` listesine yazılır; tahmin yoktur.
- Eksen: `basis` matrisi envanterdeki yukarı/ileri eksenden hesaplanır, hedef kural mevcut silahlarla aynıdır (namlu `-Z`, yukarı `+Y`). Birim ölçeği `normalize: true` ile model kök uzayına alınır (uzunluk 1.0), gerçek boyut `fps_renderer.cfg` `scale` ile verilir.
- Üçgen bütçesi: gövde ≤ 40000 üçgen, şarjör ≤ 4000 (viewmodel her karede çizilir); aşımda cook uyarı değil hata verir ve rapor `fps_static_cook_report.json`'a düşer.

### 2.3 Cook ve manifest

- `fps_static_cook.json` iki giriş alır: `fps_sniper.obj → fps_sniper.mesh3d`, `fps_sniper_mag.obj → fps_sniper_mag.mesh3d`; palet `Rifle.001` ve `scope.001` malzeme renklerinden (envanter raporu) türetilir; FBX gömülü doku taşıyorsa `fps_sniper_source.tex` olarak çıkarılır ve `textures` eşlemesi kullanılır.
- `fps_assets.manifest`: `[asset.fps_sniper]`, `[asset.fps_sniper_albedo]`, `[asset.fps_sniper_mag]` (tip `mesh_3d`/`texture`, `@assets://models/...`).
- Aynı cook iki kez çalıştırılınca çıktı SHA256 aynıdır (determinizm testi); `fps_weapons_provenance.json` kayıt eklenir.

### 2.4 Soketler

`scope` düğümünün sınır kutusundan otomatik türetilir (elle tahmin yok) ve `fps_weapon_sockets.json` + `fps_weapons.cfg` birlikte güncellenir:

| Soket | Türetme |
| :--- | :--- |
| `muzzle` | Namlu ekseninin en ön noktası |
| `grip` | Tabanca kabzası merkezi (envanter el ucu noktası) |
| `magwell` | Şarjör düğümünün gövdeyle birleştiği merkez |
| `sight_socket` (yeni, tüm silahlar) | Dürbün arka (göz) ucunun ekseni; AK47/P90/Glock için nişangâh/arpacık hattı |

- `scripts/test_fps_weapon_frames.py` genişler: sniper gövde ve şarjör kutuları ebeveyn çerçevesinde, `sight_socket` gövde kutusunun içinde ve namlu ekseniyle paralel (açı < 1°).
- Kol modeli: yeni kol meshi üretilmez; profil `arms_pose = "ak47"` ile mevcut çift el tüfek tutuşunu paylaşır. K05 sonu beş yerel 1280×720 yakalama (kalça, nişan, ateş, yeniden doldurma, sürgü) sol el/ön tutamak hizasını denetler; fark `0.05` birimi aşarsa `prepare_fps_arms.py` ile özel tutuş kararı K05 kapanışına eklenir.
- Yerel kontrol: `fps_weapon_frames` raporu `docs/validation/fps_sniper_asset_validation.md`.

### 2.5 Testler

- `.mesh3d` yükleyici testi: sınır kutusu, indeks sınırı, malzeme sayısı, NaN yok; manifest çözümü (`AssetRegistry`); eksik varlıkta `ENGINE_RESULT_ERR_NOT_FOUND`.
- Lisans kaydı yoksa `validate_fps_completion_evidence` benzeri varlık/kayıt testi başarısız olur (kayıtsız model eklenemez).
- MockRHI yükleme + OOM taraması; paketleme dosyası listesi yeni modelleri içerir.

## 3. K05 Sniper silahı

### 3.1 Dokunulan yer envanteri

`FPS_WEAPON_COUNT = 5` bugün 46 dosyada. Önce tüm tabloları tek `static_assert(sizeof(table)/sizeof(table[0]) == FPS_WEAPON_COUNT)` kapısına bağlayan kırmızı test yazılır; sonra eklenir. Dokunulan kaynaklar: `fps_defs.h`, `fps_weapon.c/.h`, `fps_weapon_settings.c`, `fps_weapon_pickups.c`, `fps_reload_state.c`, `fps_input.c`, `fps_recoil.c`, `fps_shot.c`, `fps_gpu_draw.c`, `fps_gpu_draw_items.c`, `fps_gpu_frame.c`, `fps_weapon_pose.c`, `fps_render_settings.c`, `fps_viewmodel_anim.c`, `fps_magazine_props.c`, `fps_character_animation.c`, `fps_feedback_events.c`, `fps_scenario.c`, `fps_interaction_state.c`, `fps_ui_feedback.c`, `fps_ui_hud_widgets.c`, `fps_view_hud.c`, `fps_game.c`, `fps_game_lifecycle.c`, `fps_render_snapshot.c`. Dosyalardan biri 300 satıra yaklaşırsa davranış ayrı modüle çıkarılır (örn. `fps_weapon.c` bugün 221 satır).

### 3.2 Tür ve profil

- `FPS_WEAPON_SNIPER ((uint32_t)5U)`, `FPS_WEAPON_COUNT ((uint32_t)6U)`; model yolları manifest üzerinden çözülür, `fps_weapon_defs.h` içine sabit OS yolu eklenmez.
- `FpsWeaponProfile`'a yeni alanlar: `fire_mode` (`AUTO`, `SEMI`), `headshot_scale`, `noise_radius`, `sight_socket`, `arms_pose`, `FpsWeaponScope scope`. Mevcut beş profil bu alanları açıkça cfg'de taşır (`fire_mode`: Glock `SEMI`, diğerleri `AUTO`; `headshot_scale = 1.0`; `noise_radius = 65.0`); şema sürümü artar, eksik alan reddedilir.
- Sniper başlangıç profili (K00 can tablosuyla K05'te kalibre edilir):

| Alan | Değer |
| :--- | :--- |
| `stats` | hasar `220`, arkadan `220`, şarjör `5`, yedek `20` |
| `timing` | ateş aralığı `1.35`, yeniden doldurma `2.9`, saçma `1`, menzil `2000` |
| `recoil` | `(4.5, 0.6, 3.0, 14.0)` |
| `spread` | `(4.5, 1.5, 6.0, 1.5)` kalça; nişan çarpanı K03 |
| `scope` | `enabled=1`, `overlay=1`, kademeler `(4.0, 8.0)`, `blend_seconds=0.22`, `exit_on_reload=1`, `allow_airborne=0` |
| `headshot_scale` / `noise_radius` | `2.0` / `110.0` |

### 3.3 Ateş modu ve sürgü

- `fps_input.c:177` içindeki `switch_slot == FPS_WEAPON_GLOCK` karşılaştırması kalkar; girdi hem `fire_held` hem `fire_pressed` taşır, `FpsWeaponInventory` profil `fire_mode`'una göre seçer (Glock davranışı birebir korunur, regresyon testi).
- `SEMI`: basılı tutma tek atış üretir; bırakmadan ikinci atış yoktur; `fire_released` bayrağı silah envanterinde tutulur.
- Sürgü animasyonu: `fps_viewmodel_anim` yeni `BOLT` fazı ateş aralığının `bolt_start_fraction`–`bolt_end_fraction` dilimini kullanır (silah arkaya, kol hareketi, ses olayı); animasyon ateş aralığını uzatmaz, yalnız görsel ve sestir. Sürgü sırasında nişan açık kalır; kamera kick `kick_scale` ile ölçeklenir.
- Boş şarjörde ateş boş-tık sesi ve otomatik yeniden doldurma önerisi (mevcut mantık) korunur.

### 3.4 Vuruş bölgesi ve hasar

- `fps_hit_zone.c/.h`: `fps_hit_zone_classify(bounds, point, head_fraction)` → `HEAD`/`BODY`; kafa bölgesi canavar AABB'sinin üst `head_zone_fraction` dilimidir (cfg, tür başına; sürünende ön kesit). AABB kaba olduğundan kafa vuruşu cömerttir; bu bilinçli ve belgelidir, çok parçalı çarpışma kapsam dışıdır.
- `fps_shot.c` pelet hasarı `damage * (is_head ? profile.headshot_scale : 1.0)`; diğer silahlarda `1.0` olduğu için mevcut çıktı değişmez. `FpsPelletHit.is_headshot` ve `FpsFeedbackEvent` bayrağı HUD vurgusuna (K06) taşınır.
- Hasar tek `fps_damage_event` girişinden geçer (Plan 16 W03 ile ortak, DRY); henüz yoksa mevcut `fps_shot_apply_to_game` yolu kullanılır ve W03 ona bağlanır.

### 3.5 Şarjör, mermi ve slot

- Yeniden doldurma mevcut `FpsReloadTimeline magazine_reload` düzenini kullanır (şarjör çıkar, düşer, yenisi girer); düşen şarjör `fps_magazine_props` ile `fps_sniper_mag` meshini kullanır. Sürenin ölçeği `reload_seconds`'tur; yeni zaman çizelgesi yazılmaz (DRY).
- `fps_weapon_switch_slot` ve `fps_view_hud.c` içindeki `if` zincirleri (silah adı, şarjör kapasitesi) profil tablosundan okunur: ad için `LOCALE_KEY`, kapasite için `profile.magazine_capacity`.
- Slot 6 başlangıçta kilitlidir (`is_unlocked = false`); kilitliyken `6` basışı hiçbir şey yapmaz ve tooltip/ses üretmez; açılışı K08 pickup'ı yapar.
- Mermi: yedek `20`; sırt çantası bonusu (`FPS_BACKPACK_AMMO_BONUS`) sniper için `scope`/profil `backpack_ammo_scale` ile ayarlanır (büyük sayı verilmez).
- `FpsWeaponInventory` anlık görüntüyle kopyalandığından (`FpsRenderSnapshot.weapons`) `sizeof(FpsWeaponInventory)` önce/sonra ölçülür; büyüme %10'u aşarsa `settings` kopyası ayrı sabit referansa taşınır.

### 3.6 Testler

- Tablo tamlığı: her silah için profil, viewmodel profili, ses olayı, HUD adı, yeniden doldurma türü, kol tutuşu, soket, tohumlanmış saçılma var; tablo uzunluğu kapısı.
- Altın regresyon: mevcut beş silahın hasar, aralık, geri tepme, saçılma, yeniden doldurma süresi, `fire` davranışı önceki sürümle aynı; Glock `SEMI` aynı.
- Sniper: `SEMI` tek atış; bırak-bas ikinci atış; aralık dolmadan atış yok; boş şarjör; yeniden doldurma ve şarjör düşmesi; mermi korunumu; kilitli slot; 6×6 silah değiştirme matrisi (36 geçiş).
- Kafa vuruşu: bölge sınırları, tür başına oranlar, `headshot_scale = 1.0` silahlar değişmez; tek atışta zombi ölür, tank iki atışta (K00 tablosuyla).
- Başsız senaryo `fps_scenario_sniper.cfg`: uzak hedef, kapı, nişan + atış + sürgü + yeniden doldurma; çıktı özeti 30/60/144 FPS aynıdır.
- OOM taraması; `FpsRenderSnapshot` izolasyonu; ASan/UBSan.
