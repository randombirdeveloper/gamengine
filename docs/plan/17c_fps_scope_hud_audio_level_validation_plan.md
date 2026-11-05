# 17c Scope HUD'u, Ses, Seviye ve Doğrulama Planı (K06–K09)

Ana belge: [17](17_fps_scope_sniper_plan.md). Başlangıç: `8843fb0`.

## 1. K06 Scope örtüsü, HUD, yerelleştirme ve yardım kartı

### 1.1 Örtü modeli

- `fps_scope_overlay.c/.h` saf HUD modelidir: girdi `(overlay bayrağı, blend, ekran genişliği/yüksekliği, sallanma ofseti)`, çıktı çizim dikdörtgenleri. Mercek karesi kenarı `min(genişlik, yükseklik) * lens_diameter_ratio` (varsayılan `0.92`), ekran ortasında; sallanma ofseti reticle'ı kaydırır (kamera sallanmasıyla aynı kaynaktan).
- Çıktı: reticle dokusu için 1 kare ve mercek dışını örten 4 siyah dikdörtgen (sol, sağ, üst, alt). 16:9, 21:9 ve 4:3'te mercek dışında boşluk veya taşma kalmaz; testle kanıtlanır.
- Doku: `fps_scope_reticle.tex` 1024×1024 RGBA; `scripts/cook_fps_scope_texture.py` standart kütüphane ile üretir (yumuşak kenarlı daire maskesi, ince artı, mil-dot işaretleri, aralık tahmin çizgileri). Dış kaynak yok, lisans sorunu yok; `fps_assets.manifest` `[asset.fps_scope_overlay]` kaydı ve aynı cook'un iki çalışması aynı SHA256 verir.
- Çizim: mevcut `fps_ui_renderer`/`ui_render_pass` dokulu dörtgen batch'i kullanır. K06 ilk iş olarak yazı tipi dışı dokunun batch'e girebildiğini test eder; giremiyorsa `ui_render_pass`'a `ui_image` komutu ekler (tek paket, tek test).
- Sıra: dünya → viewmodel → scope örtüsü → HUD kartları. Sağlık/mermi/uyarı kartları örtünün üzerindedir ve okunur kalır.
- Geçişler: örtü alfası `blend` 0.85–1.0 arasında smoothstep ile belirir; `blend >= viewmodel_hide_blend` (0.90) olunca viewmodel ve kollar gizlenir (fade ile). Overlay'siz silahlarda (AK47/P90/Glock) viewmodel görünür kalır, yalnız crosshair değişir.

### 1.2 Crosshair ve vuruş geri bildirimi

- Kalça crosshair'i `blend` ile söner: `ads_crosshair_alpha` silah başına (sniper `0.0`, AK47 `0.6`, P90 `0.6`, Glock `0.7`); `fps_recoil_crosshair_gap` nişanda sıfıra yumuşar.
- Vuruş işareti mevcut; kafa vuruşunda `fps_ui.cfg` yeni `headshot_color` ve işaret ölçeği `headshot_scale` ile vurgulanır ve `HEADSHOT` yazısı kısa süre görünür; öldürme işareti değişmez.
- Zoom etiketi: örtüde `ZOOM 4×` / `YAKINLAŞTIR 4×`, sağ altta nefes çubuğu (K07); sniper adı silah kartında.

### 1.3 Yerelleştirme ve tuş etiketleri

`fps_hud_texts_defs.h` anahtar dizisi ve `fps_hud_texts` önbelleği (bugün 25 değer) genişler; tüm anahtarlar `en-US.loc` ve `tr-TR.loc` içinde bulunur:

| Anahtar | en-US | tr-TR |
| :--- | :--- | :--- |
| `fps.ui.sniper` | `SNIPER RIFLE` | `KESKİN NİŞANCI TÜFEĞİ` |
| `fps.ui.scope_zoom` | `ZOOM {magnification}x` | `YAKINLAŞTIR {magnification}x` |
| `fps.ui.hold_breath` | `HOLD BREATH` | `NEFES TUT` |
| `fps.ui.headshot` | `HEADSHOT` | `KAFADAN VURUŞ` |
| `fps.ui.act_aim` | `AIM / SCOPE` | `NİŞAN AL / DÜRBÜN` |
| `fps.ui.act_zoom` | `CHANGE ZOOM` | `YAKINLIK DEĞİŞTİR` |
| `fps.ui.act_breath` | `HOLD BREATH (SCOPED)` | `NEFES TUT (DÜRBÜNDE)` |
| `pickup.sniper` | `TAKE SNIPER RIFLE` | `KESKİN NİŞANCI TÜFEĞİNİ AL` |

- Tuş etiketi: `mouse:right` için `input_binding_prompt_defs.h` içinde etiket var mı K06 başında doğrulanır; yoksa `Right Mouse` / `Sağ Tık` anahtarı eklenir. Etiketler yeniden bağlamada güncellenir (mevcut `InputActionMap` yolu).
- Yardım kartı bugün 18 eylem; "SELECT WEAPON" satırı `[1-6]`; üç yeni satır eklenir (21; Plan 16 uygulanmışsa onun eklediklerle birlikte toplam hesaplanır). Düzen 720 genişlikte iki sütun, 640×360'ta taşma/örtüşme yok; mevcut metin taşma testi yeni satırlarla çalışır.
- `fps_hud_texts` önbellek testi: yeni anahtarlar locale değişiminde (F10) güncellenir; eksik anahtar yükleme hatasıdır, boş metin değil.

### 1.4 Testler

- Örtü geometrisi: 640×360, 1280×720, 1920×1080, 2560×1440, 3440×1440, 4:3 ve tek sayılı 641×361; mercek merkezli, siyah bantlar boşluksuz, taşma yok.
- Geçiş: `blend` 0.84 → örtü yok, 0.86 → kısmi, 1.0 → tam; viewmodel gizleme eşiği; geri dönüşte aynı eğri.
- Z-sırası: kart, örtü ve crosshair sırası (MockRHI komut sırası).
- Yerelleştirme: her yeni anahtar iki dilde; uzun Türkçe metin taşma testi; locale anında yeniden biçimleme.
- Yerel GPU snapshot: 4× ve 8× örtü, kafa vuruşu işareti, Türkçe, üç çözünürlük.

## 2. K07 Sallanma, nefes, gürültü, ses ve VFX

### 2.1 Sallanma ve nefes (`fps_scope_sway.c/.h`)

- Sallanma ofseti `(yaw, pitch)` derece: `genlik * (sin(a1 * t + p1), sin(a2 * t + p2))`; `t` sabit adım zamanı, `p1`/`p2` oturum tohumundan türetilir; `rand()` ve duvar saati yoktur, 30/60/144 FPS aynı yolu izler. Çıktı kamera yönelimine eklenir; bu yüzden mermi de sallanır (oynanış etkisi gerçek, yalnız görsel değil).
- Genlik: `base * stance_scale * move_scale * blend`; durarak/çömelerek/yatarak azalır (`1.0 / 0.5 / 0.2`), hareket halinde artar (`×3`). Başlangıç tabanı sniper `0.30°`, kapsamsız silahlarda `0.0` (davranış değişmez).
- Nefes tutma: `breath_seconds = 3.0` kapasite; tutulurken genlik `×0.1` ve tüketim; boşalınca `exhale_penalty_seconds = 1.2` boyunca `×1.6` genlik; yeniden tutma `min_resume = 0.35` dolulukta mümkün; bırakınca dolum `recover_scale = 1.5×` tüketim hızıyla. Yalnız `AIMED` + `breath_enabled` silahta çalışır (sniper).
- `fps_aim_rules` §3.3'teki `lshift` bağlamı: nişanda koşu yok, nefes var; nişan dışında nefes isteği yok sayılır.
- Nefes çubuğu K06 HUD modelinden beslenir; snapshot alanları `sway`, `breath_fraction`, `breath_state`.

### 2.2 Silah başına gürültü

- `FPS_NOISE_GUNFIRE = 65.0f` tüm silahlar için tek sabittir; profil `noise_radius`'a bağlanır (mevcut beş silahta `65.0`, sniper `110.0`). Kullanım noktaları K07 başında taranır; bıçak (`FPS_NOISE_KNIFE = 2.0`) ayrı kalır. Altın testi: mevcut silahlar için canavar algı çıktısı değişmez.
- Sniper atışı canavarları geniş yarıçapta uyarır; K08 hedef alanıyla gürültü dengesi ölçülür (ateş edince yarı oda canavarı dönmemeli, `110` yarıçap oda genişliğine göre cfg'de ayarlanır).

### 2.3 Ses

- `scripts/cook_fps_sniper_audio.py` standart `wave` kütüphanesiyle deterministik sentezler: `sfx_sniper_shot.wav` (düşük gümbürtü + keskin çatlama + kuyruk), `sfx_sniper_bolt.wav`, `sfx_scope_in.wav`, `sfx_scope_out.wav`, `sfx_breath_in.wav`, `sfx_breath_out.wav`. Ortak sentez yardımcıları `cook_fps_explosion_audio.py` ile paylaşılır (`scripts/fps_audio_synth.py`, DRY). Sentez kalitesi "yer tutucu" olarak provenance'a yazılır; ileride gerçek kayıtla değiştirilebilir.
- `fps_audio.manifest` yeni klipler ve kazançlar; `FPS_AUDIO_EVENT_*` yeni değerler: `SNIPER_SHOT`, `BOLT`, `SCOPE_IN`, `SCOPE_OUT`, `BREATH_IN`, `BREATH_OUT`.
- Olay üretimi: `SCOPE_IN` yalnız `ENTERING` fazına geçişte bir kez, `SCOPE_OUT` çıkışta bir kez (blend titremesinde çift olay yok); `BREATH_*` durum geçişinde; `BOLT` sürgü fazında. Çalma mevcut `fps_audio_playback` ve olay akışı (`RingBuffer`) üzerindendir.

### 2.4 VFX

- Silah başına `fps_effects.cfg` parametreleri: `muzzle_flash_scale`, `tracer_scale`, `tracer_brightness`, `impact_scale`; sniper büyük namlu alevi, uzun parlak iz, büyük delik; diğer silahlar `1.0`.
- Mevcut `fps_muzzle_effects`, `tracer_pass` ve `fps_impact_pool` yolu kullanılır; yeni havuz yok, sabit kapasite korunur.

### 2.5 Testler

- Sallanma: tohumlu tekrar, 30/60/144 FPS eşitliği, genlik sınırları (duruş × hareket tablosu), kapsamsız silahta sıfır.
- Nefes durum makinesi: tüket, boşal, ceza, eşik, dolum; yalnız `AIMED`+sniper; kaçak tutma yok.
- Gürültü altın testi (beş silah); sniper yarıçap testi; ses olayı tek tetikleme; manifest yükleme, dönüştürme, OOM; VFX cfg doğrulama.

## 3. K08 Pickup, uzun hat ve hedef alanı

- Pickup tablosu: `fps_weapon_pickups.c:9` sabit `PICKUP_TYPES[FPS_WEAPON_PICKUP_CAPACITY] = {P90, GLOCK, SHOTGUN}` cfg tabanlı tabloya çevrilir (`fps_level.cfg` yeni pickup girdileri: tür, konum, yön); sniper girdisi eklenir. Plan 16 W02 henüz yoksa kapasite 3 → 4; W02 varsa onun havuzu kullanılır. Yerleşim doğrulaması: konum oda sınırı içinde ve `surface_blocks_point` temiz değilse yükleme reddedilir.
- Konum: sniper başlangıç odasında değil, `room1` içinde, `x = 0` ekseninin kuzey ucuna yakın (K00 ölçümüne göre) bir yerde bulunur; alınca kilidi açılır, 5 mermi + 20 yedek, kuşanılır; `TAKE SNIPER RIFLE` tooltip'i çıkar.
- Uzun hat: K00 `x = 0` hattının kapılar açıkken ölçülmüş en uzun kesintisiz mesafesi `L` kaydedildi. `L >= 40` ise hedefler bu hattı kullanır. `L < 40` ise ek galeri odası yapılmaz; ölçüm rapora yazılır, hedefler ölçülen en uzun hatta yerleştirilir ve karar kullanıcıya bırakılır (seviye geometrisi değişikliği Plan 16 W09 kapsamıdır).
- Hedef alanı: mevcut `fps_training_target` rolü ve `polygon_target` varlığı yeniden kullanılır; 25, 40 ve ölçülen azami mesafede üç hedef cfg'den yerleşir; hedef tablosu sağlık çubuğu ve vuruş işaretiyle çalışır (mevcut HUD).
- Canavar dengesi: sniper kullanılan hat üzerinde `fps_level.cfg` oda başına canavar sayısı değişmez (Plan 16 W06/W08 sahibi); K08 yalnız ölçüm raporuna "sniper ile yok edilen canavar sayısı / kullanılan mermi" ekler.

### 3.1 Testler

- Pickup: kilit açma, kuşanma, mermi (kapasite aşmaz), sırt çantası bonusu, ikinci alışta yalnız mermi, `E` basılı tutma tek işlem, 30/60/144 FPS.
- Cfg: sınır dışı, engelli konum, bilinmeyen tür, çift konum, kapasite aşımı `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED`; OOM.
- Başsız senaryo: sniper al → `6` → nişan → 40 birim hedefe atış → vuruş ve hasar; kapı kapalıyken vuruş yok; mermi yok iken boş-tık.
- Reddedilen durumlar: sedyede ve el etkileşiminde alma/nişan reddi (K01 kuralı).

## 4. K09 Doğrulama, performans ve teslim

### 4.1 Kapılar

| Kapı | Ölçüt |
| :--- | :--- |
| Compliance | `verify_compliance.ps1` 0 ihlal; her yeni dosya 300 satırın altında, yorum yok |
| Derleme | Debug + Release `ninja`, 0 uyarı |
| Testler | Debug, Release ve ASan/UBSan tam CTest geçer; her yeni modül 4 katmanlı testli, sızıntı 0 bayt |
| Performans | 1080p üç 60 saniyelik spawn-rotation koşusu: ort. FPS ≥ 140, p99 ≤ 8.5 ms; nişanlı 8× koşu aynı kapı; örtü maliyeti ≤ 0.3 ms |
| Determinizm | 30/60/144 FPS başsız senaryo özetleri aynı; sallanma ve nişan eğrisi aynı |
| Görsel | Yerel GPU snapshot: AK47/P90/Glock ADS, sniper kalça, 4×, 8×, TR/EN, 640×360/720p/1080p/21:9; görüntüler elle incelenir |
| Paket | `build/fps-playable/HospitalFPS.exe` yeniden üretilir; yeni varlıklar pakette; SHA256 belleğe yazılır; editör self-test 12/12, gömülü işlemde sağ tık çalışır |
| Bellek | Yeni dizi sabit kapasitelidir; kare içi heap sıfır (mevcut sayaç testi) |

### 4.2 Elle duman testi

Sağ tık basılı tut/bırak, tekerlek ile 4×/8×, `X` döngüsü, nişanda `Shift` ile nefes, `6` kilitliyken etkisiz, pickup alma, kafa vuruşu işareti, nişanda yeniden doldurma ve yeniden giriş, nişanda duraklatma/sedye/kapı etkileşimi, 144 Hz ekranda pürüzsüz zoom, Türkçe/İngilizce yardım kartı.

### 4.3 Kanıt ve teslim

- `docs/validation/fps_scope_sniper_validation.md` + eşli JSON: kaynak kimliği, dosya özetleri, süreler, ortam, her kapının sonucu.
- Her paket ayrı atomik Conventional Commit (`feat(fps): ...`, `test(fps): ...`); `PROJECT_MEMORY.md` her paketle güncellenir; kullanıcıya ait `data/scenes/editor_autosave.scene` ve doğrulama/sanitizer sondası farkları commit dışı kalır.
- Geri alma: her paket tek commit olduğundan bağımsız `git revert` edilebilir; K05 hariç hiçbir paket diğerlerinin veri şemasına bağımlı değildir, K05 geri alınırsa K06 sniper kısımları ve K08 pickup'ı da geri alınır.

### 4.4 Yeni modül özeti

| Modül | Paket |
| :--- | :--- |
| `fps_aim`, `fps_aim_tuning`, `fps_aim_rules` | K01 |
| `fps_aim_optics`, `fps_viewmodel_ads` | K02 |
| `fps_aim_modifiers` | K03 |
| `fps_hit_zone` | K05 |
| `fps_scope_overlay` | K06 |
| `fps_scope_sway` | K07 |
| `scripts/cook_fps_scope_texture.py`, `scripts/cook_fps_sniper_audio.py`, `scripts/fps_audio_synth.py` | K06, K07 |

Her satır `src/game/<modül>.c/.h`, `<modül>_defs.h` ve `tests/game/test_<modül>.c/.h` üçlüsüdür; `CMake` kaynak listeleri ve test toplayıcıları aynı pakette güncellenir.
