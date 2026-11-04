# FPS Davranış Onarımlarının Teknik Sözleşmeleri

Üst plan: [14](14_fps_verified_completion_plan.md). Dayanak: [D01–D20](../validation/fps_gap_reaudit_2026-11-04.md).
Bu belge Q01–Q11'in uygulanacak sınırlarını tanımlar; modül isimleri mevcut dosyalara referanstır, yeni API isimleri kodlanıncaya kadar öneridir.

## 1. Font/cache ve görünür metin — Q01/Q10/Q11

- `ui_text_shaper` glyph sorgusu istenen font handle/generation ile cache kimliğini karşılaştırmalı; uyuşmuyorsa doğru cache seçilmeli veya doğru atlas üzerinden sorgulanmalı.
- `fps_ui_renderer` regular/bold cache'lerini ayrı sahiplenmeli; glyph metric, UV, texture ve shader binding aynı font nesline ait olmalı.
- `UiWidgetTree` shape/format/layout hatasını EngineResult ile üst katmana taşımalı; başarılı olmayan shape dirty durumunu temizlememeli.
- Kapasite preflight'ı bütün görünür metin ve gölgeleri kapsamalı. Hata anında önceki geçerli frame veya tanımlı localized durum korunmalı; sessiz eksik glyph kabul edilmez.
- Text-scale glyph ve line-height'a tam bir kez uygulanmalı; ölçüm ve çizim aynı font/scale/wrap sınırını kullanmalı.
- Geçerli UTF-8 üzerinde kesme/kısaltma yapılmalı; çok uzun Türkçe tooltip, üç haneli can ve maksimum score yerleşime sığmalı.
- Sadece panel rect çakışmazlığı yeterli değil: shaped ink/bounds, scissor, canvas kenarı ve hit-test rect'i aynı testte karşılaştırılmalı.
- No-mag ve reload state paralel gösterilebilir; no-mag erken dönüşü progress/status bilgisini silemez. Tube progress toplam shell sayısıyla monoton ilerlemeli.

Kırmızı örnekler: regular fonta bold cache; yanlış font generation; EN→TR pause değişimi; 150% yardım; pool'da tam kapasite ve kapasite+1.
Doğrulama: gerçek iki üretim atlasında cached/uncached vertex-UV eşitliği, GPU glyph ROI ve tam UI matrisinin incelenmiş kareleri.

## 2. UI giriş, tercih ve saat — Q02/Q10

- `fps_input` UI navigasyonunu configured action/device yolundan almalı; keyboard/mouse down-up/back olayları gameplay fire/interact'e sızmamalı.
- Activate sonucu yalnız action enum üretmekle bitmez: Help/Back ekranı, scale döngüsü, locale ve reduced-motion gerçek owner state'ini değiştirmeli.
- `fps_ui_renderer_prepare` mevcut UI alt ekranını korumalı; gameplay pause durumu yalnız üst ekran giriş/çıkışını tetiklemeli.
- Module action map renderer'a bağlanmalı; yardım gerçek binding label'ını, prefs ise gerçekten uygulanan locale/scale/motion değerini saklamalı.
- Prefs dosyasının yokluğu opsiyonel default'tur; yanlış version/type/UTF-8/OOM veya başarısız atomic save farklı typed sonuçtur.
- UI zamanı engine frame clock'undan `(frame_id, delta)` olarak taşınmalı; aynı frame tekrar record edilirse süre, ses veya marker iki kez ilerlememeli.
- Fixed-step simülasyon gameplay/effect otoritesidir; render interpolation olay üretmez. UI feedback kendi frame süresinde ve pause politikasında ilerler.

Kırmızı örnekler: 60 fixed tick ile 30/144/240 render; aynı frame iki prepare; iki frame arasında hiç fixed tick; pause Help→Back; locale değiştir/save/reload.
Doğrulama: module+InputManager testinde eylem sonucu sonraki snapshot/frame ve VFS preference dosyası birlikte sınanır.

## 3. Typed scene ve training — Q03/Q04

- `scene_json_loader`/reflection ve C# DTO alan isimleri tek versioned fixture kullanmalı; FPS'e ayrı JSON dilbilgisi eklenmemeli.
- Unsigned kimlikler float'a uğramamalı; negatif, fractional, overflow ve duplicate PersistentId typed hatayla reddedilmeli.
- Children world transform = parent world × local; traversal sırası veya metin içinde geçen Children kelimesi sonucu değiştirememeli.
- PersistentId, entity generation, enabled, room, role/profile/asset, socket, bounds, reach, full TRS ve özel hinge/gurney alanları digest'e katılmalı.
- Sıfır offset/yaw geçerli değerdir; alanın varlığı ayrıca bilinmeli. Explicit authored veri daha sonra default ile ezilmemeli.
- Training health/max-health/mesh/reset profili zorunlu veriden gelsin; disabled/despawned sahne aktörü monster listesine eklenmesin.
- Training actor da ortak generation/animation timing/spawn sözleşmesine uysun; capacity/init hatası sessiz atlama yerine açık hata olmalı.
- Reset target ID'sine bağlı olmalı; hasar/ölüm/reset mission kill/room clear/door/victory'yi değiştirmemeli. Önceki nesil marker/bar/replay kaydı temizlenmeli.

Kırmızı örnekler: 16777217 kimliği, UINT32_MAX, taşma, escaped string ve exponent, duplicate ID, rotated/scaled parent, iki aynı prop, disabled target, dolu actor listesi.
Doğrulama: C# serialize→native module load→runtime digest→editor native Game/standalone eşitliği; yalnız iki ayrı round-trip testi yeterli değildir.

## 4. Reload ledger, marker ve parça sahipliği — Q05

- `fps_reload_timeline` clip marker'ı için tek metadata otoritesi kalmalı; legacy `reload_seconds` kaldırılmalı veya açık schema migration ile anlamlandırılmalı.
- Tactical/empty AK/P90/Glock için asset/grip/parça hareketi ayrılmalı; SPAS her InsertShell'de yalnız bir fişek almalı.
- Reload event kaydı session, slot/generation, reload instance, marker index/id ve crossing tick taşımalı; büyük dt çıktısı sıralı bounded liste olmalı.
- Kapasite/pose/query preflight başarısızken ammo, magazine visibility, cursor ve kritik feedback commit edilmemeli. Cosmetic pool FIFO politikası gameplay hatasına dönüşmemeli.
- Remove'da attached magazine gizlenir; el parçası ve düşen parça tek kimlikle el değiştirir; Insert/Seat tamamlanana kadar fire/no-mag politikası tutarlı kalır.
- Parça pose'u gerçek wrist/magwell socket'inden gelir. Bırakma hızı son iki fixed pose farkı ve tanımlı eject katkısından hesaplanır; world downward sabiti tek hız kaynağı değildir.
- `FpsGpuView` presentation pool'unu sahiplenir; gameplay snapshot fizik havuzu taşımaz. Restart/unload/session reset bütün parçaları temizler.
- Magazine hareketi swept segment/shape ile hastane duvarı/masa/zemin sorgusunu kullanır; yalnız aşağı ray ve global floor fallback'i tam geometri çarpışması sayılmaz.
- Ammo/reserve korunumu, sıfır reserve, absent-mag resume, duplicate marker, pool full ve her evrede pause/death/switch/restart ayrı test edilir.

Doğrulama: gerçek body/magazine submesh/asset kayıtları; mag-out/old-hand/drop/new-hand/insert/seat/chamber kareleri; normal runtime video ve stage ses kaydı.

## 5. Kaynak rig, bıçak ve el teması — Q06

- `fps_character_animation_arms` silahın idle ve action grip'ini seçmeli; bıçak yalnız swing klibinde doğru tutuşa geçmemeli.
- Skeleton socket/bone eşlemesi source profile/provenance'tan gelir; kritik zincir bulunamazsa init typed hata verir.
- Fixed state yalnız hedef/marker/blend niyetini üretir; pose örneklenir, bind/animated zincir çıkarılır, IK çözülür, local rotasyonlara blend edilir ve palette yeniden değerlendirilir.
- Wrist world pose ve handle world pose aynı parent/leaf dönüşümünü kullanmalı; hata toleransı config'te tanımlanmalı ve ölçülmeli.
- Door/fridge index'inden eksen çıkarımı kaldırılmalı. Kanat ve görünür kol/handle mesh'i collision/query ile aynı pose'u tüketmeli.
- Action arbiter aynı eli knife/reload/reach/gurney için tek sahipte tutmalı; receiver nesli, mesafe, LOS, pause/death/focus-loss ve unload iptali eski hedefe uygulama bırakmamalı.
- Melee hasarı existing active sweep'ten gelir; renderer/IK hasarı ikinci kez üretmez.

Doğrulama: wrist-handle hatası ve kemik paleti ilişkisi actual draw entry'de; iki taraftan dönen kapı/fridge yaklaşımı; knife idle ve bütün swing fazları native videoda.

## 6. Kamera ve sedye — Q07

- Kamera pose'u player yaw/pitch'ten renderer içinde ikinci kez kurulmaz; tek orientation world, HUD, focus, aim ray ve viewmodel tarafından tüketilir.
- Authoring entry, lying X/Y/Z ve iki exit socket'i full parent TRS ile uygulanır; nearest exit entry offset'in yerine geçmez.
- Approach/lowering/lying/rising pose'ları aynı player collider/eye/model ölçeğine bağlıdır; yatış bakışı authored pitch/orientation ile tanımlanır.
- Stand isteği ve RISING tamamlanması sweep/overlap/LOS ile yeniden doğrulanır; araya giren NPC/kanat kalkışı güvenle iptal ettirir.
- Her iki exit kapalıysa yatık kalınır, localized unavailable gösterilir; teleport, heal veya invulnerability eklenmez.

Doğrulama: parent roll/pitch/yaw ve nonuniform scale; sıfır yaw/offset; X/Z kaydırılmış lying socket; RISING ortasında dolan exit; reticle/focus ray/world projection eşitliği.

## 7. VFX, decal ve runtime ayarları — Q08/Q09

- Flash gerçek quad UV/alpha, tracer gerçek ribbon instance/vertex verisi kullanır; küp mesh veya eleman başına draw “batch” sayılmaz.
- Q06 animated muzzle, hitscan hit/miss ucu ve feedback sequence aynı atış kimliğine bağlıdır; shotgun bir flash ve pellet başına farklı ray/tracer üretir.
- Dedicated decal shader albedo-alpha ile normal/height'i örneklemeli; tangent frame ve inverse-transpose normal dönüşümü birlikte doğrulanmalı.
- Receiver face/polygon/triangle footprint'i clip edilerek boşluk/kenar taşması önlenir; moving leaf local izlerini aynı nesil boyunca taşır.
- Opaque world→decal→transparent VFX→viewmodel→UI depth/alpha sözleşmesi komut capture ve gerçek GPU'da sınanır.
- Bias, lifetime, fade, density, material boyutu ve pool/collision ayarları required schema'dan gelir; sıcak döngüde heap/GPU create yoktur.

Doğrulama: normal/height kapalı/açık kontrollü karşılaştırma; yakın/eğik üç malzeme; kapı kenarı/boşluk ve fridge rafı; occluded muzzle; pool wrap ve session reset.
