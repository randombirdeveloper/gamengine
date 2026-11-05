# FPS Sağ Tık Scope ve Keskin Nişancı Tüfeği Ana Planı

Tarih: 5 Kasım 2026. Durum: plan hazır; kod değişikliği bu turda yapılmadı. Başlangıç: `8843fb0`.
Alt belgeler: [17a girdi/durum/kamera](17a_fps_scope_input_state_camera_plan.md), [17b etki/varlık/silah](17b_fps_scope_gameplay_asset_weapon_plan.md), [17c HUD/ses/seviye/doğrulama](17c_fps_scope_hud_audio_level_validation_plan.md).
Plan 16 ([16](16_fps_arsenal_world_expansion_plan.md)) ile birlikte çalışır; çakışma ve sıra kuralları §5'te.
Mevcut passing testler kapı dışına çıkarılmaz; davranışı değişen sözleşmelerde testler önce güncellenir.
Uygulama yalnızca yeni bir "uygula" talimatıyla başlar.

## 1. İstek ve kod eşlemesi

| Kod | İstek | Mevcut durum (doğrulandı) | Paket |
| :--- | :--- | :--- | :--- |
| C1 | Sağ tık ile scope açma | `input_binding_loader.c` `mouse:right` ayrıştırır (`PLATFORM_MOUSE_BUTTON_RIGHT = 3`); `input_bindings.cfg` ve `FpsInputAction` içinde nişan eylemi yok; sağ tık yalnız menüde değil hiçbir yerde kullanılmıyor | K01 |
| C2 | Bazı silahlara scope | Silah başına nişan/zoom verisi yok; `FpsWeaponProfile` yalnız hasar, zamanlama, geri tepme, saçılma, soket taşır | K02, K03 |
| C3 | Masaüstündeki keskin nişancı tüfeği | `Desktop\Anti+Mat+Rifle.fbx` (855388 bayt, binary FBX): düğümler `rifle`, `magazine`, `scope`; 13 geometri `Mesh.001`–`Mesh.012`; malzemeler `Rifle.001`, `scope.001`; oyunda yok | K04, K05 |
| C4 | Scope + silahı oyuna ekle | `FPS_WEAPON_COUNT = 5U` (AK47, P90, Glock, Knife, Shotgun); `FPS_WEAPON_COUNT` / `FPS_WEAPON_SHOTGUN` 46 dosyada (kaynak + test) geçiyor | K05, K08 |
| C5 | Kapsamlı plan | Bu belge ve üç alt belge | Hepsi |

## 2. Doğrulanan teknik zemin

- Kamera: `fps_renderer.cfg` `[fps.camera] fov_degrees = 65.0`; GPU yolu `fps_gpu_draw.c:88` `mat4_perspective_rh_zo(fov, aspect, ...)`, yazılım yolu `fps_view.c:171` `FPS_VIEW_FOV_DEFAULT_DEG`. İki yol da aynı etkin-FOV fonksiyonunu kullanmak zorundadır (DRY).
- Fare bakışı: `fps_input.c:187` `look_yaw_degrees = mouse_dx * mouse_sensitivity (0.18)`; zoomda duyarlılık ölçeklenmezse nişan kullanılamaz.
- Fare tekerleği: `InputDeviceState.mouse_wheel_y` mevcut; bağlama sistemi tekerleği eyleme çevirmez, zoom kademesi doğrudan cihaz durumundan okunur.
- Ateş: `FpsGameInput.fire` basılı tutmadır, tek istisna `fps_input.c:177` içinde `switch_slot == FPS_WEAPON_GLOCK` için sabit kodlanmış yükselen kenardır; yarı-otomatik davranış profilde değil girdi katmanında silah türü karşılaştırmasıdır. K05 bunu profil alanı `fire_mode` ile değiştirir.
- Tablo yerine `if` zincirleri: `fps_view_hud.c:8-11,117` silah adı ve şarjör kapasitesini silah türüne göre ayrı `if`/üçlü zincirle seçer; 6. silah eklenmeden önce profil tablosuna bağlanması gerekir (DRY, K05).
- Hasar: `fps_shot.c` canavar AABB'siyle kesişir; vuruş bölgesi (kafa/gövde) yoktur; `FPS_NOISE_GUNFIRE = 65.0f` tüm silahlar için tek sabittir.
- Silah modeli: `prepare_fps_weapons.py` + `fps_weapons_import.json` (Blender, OBJ) → `cook_fps_meshes.py` + `fps_static_cook.json` → `.mesh3d`; soketler `fps_weapon_sockets.json` ve `fps_weapons.cfg`; model `normalized model root` içinde, namlu `-Z`, uzunluk 1.0 normalize.
- Silah menzili `timing` dördüncü değeridir (AK47: 1000.0); hastane odaları 20 birim aralıklı sekiz odadır (`fps_level.cfg`); `x = 0` ekseninde `room0/1/4/7` ve `door0/4/...` hizalıdır, yani kapılar açıkken yaklaşık 48 birimlik tek hat potansiyeli vardır (K08 ölçer, varsayım değildir).
- Tek kamera noktası: `fps_gpu_camera_matrix_from_pose` (`fps_gpu_draw.c:80-91`) FOV'u `settings->fov_degrees` ile alır; HUD (`fps_gpu_frame.c:140-146`) ve dünya aynı `view_projection` üzerinden geçer. Viewmodel kamera yönelimiyle (`fps_gpu_draw.c:217`) kurulduğundan aynı projeksiyonla çizilir; zoomda silah da büyür. K00 bunu ölçer, K02 viewmodel için sabit-FOV ayrı projeksiyon ekler.

## 3. Kesin iş sırası ve bağımlılıklar

| Sıra | Paket | Kapatır | Ön koşul | Somut sonuç |
| :--- | :--- | :--- | :--- | :--- |
| 1 | K00 | Hepsi | Yok | Taban ölçüm, kırmızı testler, tuş çakışma raporu, FBX envanteri |
| 2 | K01 | C1 | K00 | `fps_aim` durumu, `fps_aim` eylemi (`mouse:right`), tutma/aç-kapa modu |
| 3 | K02 | C1, C2 | K01 | Etkin FOV, duyarlılık ölçeği, viewmodel nişan hizalaması (AK47/P90/Glock) |
| 4 | K03 | C2 | K02 | Nişanın saçılma, geri tepme, hız, iptal kuralları |
| 5 | K04 | C3 | K00 | FBX → OBJ → `mesh3d` hattı, lisans kaydı, soketler |
| 6 | K05 | C3, C4 | K03, K04 | 6. slot, sniper profili, yarı-otomatik/sürgü, kafa vuruşu |
| 7 | K06 | C1, C3 | K05 | Scope örtüsü HUD'u, yerelleştirme, yardım kartı |
| 8 | K07 | C3 | K05 | Nefes tutma, sallanma, silah başına gürültü, ses ve VFX |
| 9 | K08 | C4 | K05, K07 | Sniper pickup'ı, uzun hat, hedef alanı |
| 10 | K09 | Hepsi | K01–K08 | 30/60/144 FPS, Debug/Release/ASan, paket, GPU snapshot |

Bir paketin kodu bittiğinde test/kanıt eksikse paket kısmi sayılır; sonraki paket onu sessizce kapatamaz.
K02 sonunda AK47, P90 ve Glock için scope çalışır durumdadır; sniper K05'e kadar beklemez, kullanıcıya erken değer teslim edilir.

## 4. Genel mimari kararlar

- Tüm yeni sayılar `*_defs.h` ve harici cfg'den gelir (RULE-02); yeni cfg: `fps_aim.cfg` (nişan geçişi, kademeler, sallanma), silah başına `[fps.<silah>.scope]` bölümleri `fps_weapons.cfg` içinde.
- Tüm metinler `en-US.loc` ve `tr-TR.loc` içine girer: `SCOPE`, `HOLD BREATH`, `ZOOM`, `SNIPER RIFLE`, yardım kartı satırları, pickup tooltip'i.
- Yeni modüller `src/game/` altında, her biri `tests/game/test_<modül>.c` eşli; OOM taraması `TrackingAllocator active_allocated_bytes == 0` ispatlar; tüm dosyalar 300 satırın altındadır.
- Nişan durumu sabit adımda (60 Hz) ilerler, `FpsRenderSnapshot` POD alanları (`aim_blend`, `zoom_stage`, `sway`) ile taşınır ve render yolunda enterpolasyonla çizilir; böylece 144 Hz ekranda 60 Hz basamaklanması görünmez.
- SDL3 türleri `game` içine girmez; fare tekerleği ve düğme `InputManager` üzerinden okunur.
- Boyut-bağımsızlık: nişan optiği `Vec3`/`Quat`/`Mat4` tabanlı `ProjectionMode` çıktısı verir; 2D'ye özgü tür yoktur.
- Her silahın kapsamı veridir: `scope.enabled = 0` olan silah (bıçak, pompalı) nişan eylemini sessizce yok sayar, hata üretmez.

## 5. Plan 16 ile birleşim kuralları

| Konu | Plan 16 | Bu plan | Kural |
| :--- | :--- | :--- | :--- |
| Tuşlar | `T` silah fırlat, `V` taş fırlat, `R` çakışması | `mouse:right`, `key:6`, `key:lshift` (nefes), `key:x` (zoom döngüsü) | K00 `input_bindings.cfg` çakışma testi; çakışan en son eklenen taşınır |
| Pickup havuzu | W02: 3 → 32, takas/bırakma | K08 sniper pickup'ı | W02 yoksa K08 kapasiteyi 3 → 4 yapar; W02 sonra 32'ye çıkarır, K08 testi korunur |
| Silah fırlatma | W03: silah fırlatılabilir | Sniper fırlatılabilir silahtır | W03 bırakma yolu 6 silah için çalışır; test matrisi 6×6'ya genişler |
| Yardım kartı | 18 → 22 eylem | +3 eylem (nişan, zoom döngüsü, nefes) | Son sayı uygulama sırasında hesaplanır; iki sütun düzeni 720 genişlikte okunur kalır |
| NPC / zorluk | W06, W08 | Sniper hasarı can değerlerine göre ayarlanır | K05 hasar tablosu `fps_npc_kinds.cfg` gelirse oradan türetilir |
| Dalga/hedef | W08, W09 | K08 hedef alanı | Hedef alanı W09 ikinci kanadı ile çakışmaz; `x = 0` ekseni korunur |

## 6. Riskler ve açık kararlar

| Risk | Etki | Önlem |
| :--- | :--- | :--- |
| FBX lisansı/kaynağı bilinmiyor | Dağıtım hakkı | `data/licenses/` kaydı "kullanıcı sağlamış, lisans doğrulanmadı"; paket notunda belirtilir; başka kaynak indirilmez |
| FBX içe aktarma Blender 5.2 API'sine bağlı (FBX içe aktarıcı sürümler arası değişti) | K04 gecikmesi | K04 hem eski hem yeni içe aktarma girişini dener; ikisi de olmazsa Blender 2.79 yolu (mevcut legacy araç) kullanılır |
| 46 dosyada `FPS_WEAPON_COUNT` bağımlılığı | Dizi taşması, eksik slot | K05 önce kırmızı testler yazar; her tablo `FPS_WEAPON_COUNT` ile boyutlanır, `static_assert` ile tablo uzunluğu denetlenir |
| Zoomda viewmodel büyür veya titrer | Görsel bozulma | Viewmodel ayrı sabit-FOV projeksiyonla çizilir; K02 doğrular |
| Hastane odaları kısa | Sniper değeri düşük | K08 `x = 0` hattı ve yeni uzun hat ölçülür; hedefler orada yerleştirilir |
| Bir atışla öldüren silah dengeyi bozar | Oynanış | Az mermi (5), yavaş ateş, yüksek gürültü, nefes sınırı; K05 başsız senaryoyla ölçer |
| Sağ tık bazı ortamlarda bağlam menüsü açar (editör gömülü işlem) | Girdi kaybı | Editör host'u sağ tıkı oyuna iletir; K01 gömülü işlem testi ekler |
| Sallanma ve zoom determinizmi | Replay uyuşmazlığı | Sallanma sabit adım ve tohumlu fazdan üretilir; 30/60/144 FPS aynı sonuç testi |

Karar gereken noktalar (varsayılanlar plana işlendi, onayda değiştirilir):

1. Scope verilen silahlar: sniper (örtülü, 4× ve 8× iki kademe), AK-47 (1.35× nişangâh), P90 (1.6× kırmızı nokta), Glock (1.2× nişangâh); pompalı ve bıçak kapsamsızdır.
2. Nişan modu varsayılanı "basılı tut"; `fps_aim.cfg` `mode = toggle` ile aç-kapa olur.
3. Sniper ilk yükte kilitlidir; seviyede bir pickup olarak bulunur, `6` ile seçilir.
4. Sniper "anti-materyel" ağır tüfektir: 5 mermi, yarı-otomatik, `1.35 s` ateş aralığı, tek atışta zombi, tankta iki atış.
5. Duvar delme (penetrasyon) bu planın kapsamı dışındadır; ayrı bir paket gerektirir.
