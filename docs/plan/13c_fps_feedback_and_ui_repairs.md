# R11–R14: Gerçek Efektler ve Çalışan UI Sunumu

Üst plan: [13](13_fps_gap_closure_plan.md). Ön koşul: R10.
R01 ile yazı görünür hale gelir; bu belge özgün UI/efekt talebinin kalan davranışlarını kapatır.

## R11 — Gerçek hit ucunu kullanan flash sprite/tracer batch'i

**Bulgu:** F12/F22. **Dosyalar:** `fps_shot`, feedback payload, `fps_muzzle_effects`, `tracer_pass`, VFX shader/manifest/config.

1. Atış başına bir flash, pellet başına gerçek başlangıç/bitiş ve hit/miss bilgisi üret; SHOT.position'a tam menzil uydurma.
2. Başlangıç R05/R06 animated muzzle socket'inden gelsin; bitiş gerçek pellet hit'i veya gerçekten boşta kalan ray menzili olsun.
3. Flash atlasını VFS/AssetRegistry'den acquire et; kamera facing billboard'u namlu socket pose'una bağla.
4. Tracer'ı kamera facing ribbon/quad olarak üret; küp başına ayrı uniform/draw yerine scene-load'da ayrılmış instance/vertex batch kullan.
5. Alpha ve additive malzemeyi ayır; world depth load, depth test açık/write kapalı, viewmodel'den önce çizim sözleşmesini koru.
6. FOV/projection ve yakın duvarda namlu örtüsü için R03 capture al; flash silah ağzından kopmasın, tracer hit noktasını geçmesin.
7. Flash/tracer/particle ömrünü gerçek owner clock'unda ilerlet; duplicate ShotId/sequence ve restart'ta tekilleştir/temizle.
8. Kozmetik kapasite/overflow politikasını config ve telemetriye bağla; cosmetic drop ammo/hasar sonucunu değiştirmesin.
9. Pass girişleri generic POD olsun; renderer'ın `game/fps_*` tiplerine bağımlılığını kaldır.

**Test:** near-plane, occluded muzzle, shotgun farklı uçlar, hızlı seri, pool wrap, aynı render tekrarı, session reset, backend failure.
**Kapanış:** ilk tek Glock atışında görünür sprite/çıkış; duvar isabeti ve tracer ucu aynı noktada, batch bütçesi ölçülü.
**Commit:** `fix(renderer): batch muzzle sprites and hit-accurate tracer ribbons`.

## R12 — Material normal/height destekli yüzey oyukları

**Bulgu:** F13/F22. **Dosyalar:** `fps_impact_pool`, `decal_pass`, decal material/atlas/shader, receiver geometry adaptörü.

1. Beton/metal/ahşap için albedo-alpha ve normal-height içeriklerini üret; lisans/source/cook hash'lerini manifestte sakla.
2. Generic decal draw verisi local hit, tangent frame, material slot, receiver ID/generation/session ve fade taşısın.
3. Beyaz küp/ortak mesh shader yolunu gerçek decal shader/material binding'iyle değiştir.
4. Fragment aydınlatması receiver normaline tangent-space normal perturbation uygulasın; height/parallax ve kırık kenar koyuluğu yakın/eğik açıda okunabilsin.
5. Box/hinged receiver için local face polygon'una footprint kırp; mesh prop'ta gerçek üçgen/receiver geometry sınırını kullan.
6. Merkez bounds testini tam clipping sanma; kapı kenarı/boşluk/raf sınırında havada kalan dörtgen parçalarını ele.
7. Surface transform nonuniform scale içeriyorsa normal dönüşümünde doğru inverse-transpose yönünü kullan; local/world frame'i tutarlı sakla.
8. Receiver pose'u hareket ederken local iz takip etsin; session/generation/despawn değişiminde hemen temizlensin.
9. Bias/offset/lifetime/density/fade/material boyutlarını schema'dan al; sahne açıldıktan sonra heap/GPU create yapma.
10. Opaque world→decal→transparent VFX→viewmodel→UI sırasını komut capture'ında doğrula; world depth decal öncesi temizlenmesin.

**Test:** dik/eğik/yakın isabet, receiver kenarı, açık kapı, dönen fridge kapağı, nonuniform scale, maksimum iz, stale session.
**Kapanış:** native GPU'da çukur görünümü ve malzeme farkı okunur; collision/LOS aynı kalır, fiziksel duvar penetrasyonu eklenmez.
**Commit:** `fix(renderer): shade and clip material-aware recessed impact decals`.

## R13 — UI locale, menü eylemleri, tipografi ve bağımsız zaman

**Bulgu:** F14/F15. **Dosyalar:** `fps_ui_renderer/menu/feedback`, HUD model/layout, module application/input, locale/theme/preferences.

1. Native HUD'un bütün sağlık/ammo/stance/noise/reload/menu/help/sonuç etiketlerini EN/TR locale ID'sine geçir.
2. Weapon özel isimlerini data/profile'dan çöz; kontrol yardımında sabit `E/R/LMB` yerine gerçek action binding label'ı kullan.
3. UI theme'i R04 bootstrap'tan enjekte et; font size/line height/text scale token'ını yalnız rect'e değil glyph quad ölçüsüne uygula.
4. Ammo mag/reserve kolonlarını ayrı hizala; reload progress bütün reload boyunca monoton olsun, stage değişiminde her seferinde sıfırlanmasın.
5. Health/armor/noise/kill/score ve training damage/reset bilgilerini gerçek presenter modelinden çiz; kullanılmayan alanı sahte sayıyla doldurma.
6. Menü up/down/confirm/back ve mouse move/down/up'ı configured action/device yoluna bağla; paused durumda uygulama UI update'i çalışsın.
7. Menü eylemlerini gerçek resume/restart/locale/text-scale/reduced-motion durumuna uygula; input gameplay'e sızmasın.
8. Preferences'i validated versioned config ile yükle, başarılı değişiklikte VFS'ye atomic save et; bilinmeyen sürüm/hata görünür tanı üretsin.
9. UI için engine'den enjekte edilen frame delta/clock kullan; fixed-step sayısına, FPS'e veya `dt=0` render callback'ine bağlama.
10. HUD feedback state'ini kareler arasında koru; DAMAGE consumer gerçek marker/damage number/trailing-health değişimini yalnız bir kez uygulasın.
11. Tooltip alpha, hit/kill marker, hasar vignette ve slot fade hesaplarını çizime bağla; getter/test varlığını görsel uygulama kabul etme.
12. Locale/binding/font generation değişiminde layout/text invalidation yap; paused F10 sonrası ekranın tamamı ve yardım tablosu yenilensin.
13. 640×360/720p/1080p/1440p, EN/TR, 100/125/150% ve mouse koordinat DPI dönüşümüyle font/menü sınırlarını doğrula.

**Test:** module+InputManager üzerinden gerçek menü seçimi; prefs round-trip; aynı süreyi farklı render FPS'te ilerletme; pause/locale/rebind.
**Kapanış:** yazılar okunur ölçüde; panel/etiket çakışmıyor; menü tıklaması sonuç doğuruyor; düşük motion ayarı geçişleri değiştiriyor.
**Commit:** `fix(ui): connect localized menus typography and frame-clock feedback`.

## R14 — UI sıcak döngüsünde sıfır heap ve kontrollü kaynak ömrü

**Bulgu:** F16/F22. **Dosyalar:** `fps_ui_renderer`, `ui_widget_tree`, `ui_text_shaper`, `ui_font_cache`, UI render pass/staging.

1. R01/R13 sonrası gerçek font/metin içeren sahnede update/render allocator çağrılarını sayaçla ölç; yazısız baseline'ı esas alma.
2. Her prepare'da tree cleanup/init ve text free/allocate döngüsünü kaldır; retained widget/shape kapasitesini scene load'da ayır.
3. Metin değişince caller-owned `ui_text_shaper_shape_into_buffer` kullan; kapasite sınırını glyph/locale en kötü durumundan doğrula.
4. Locale/formatter scratch alanını frame arena veya owner buffer ile sınırla; görünür UTF-8 metni ortadan byte keserek kısaltma.
5. Font cache'i gerçek shaping yoluna bağla; kullanılmayan cache bağlamını var diye performans kabulüne yazma.
6. Dirty nedeni değişmedikçe sayısal HUD/menu/help metnini yeniden shape etme; sayı kolonları için gerekli bounded buffer'ı koru.
7. UI quad/command/staging buffer'larını önceden ayır; texture sırasını koruyarak bitişik uyumlu batch'leri birleştir.
8. In-flight GPU buffer retirement/fence düzenini doğrula; resize ve font değişimi eski kaynağı erken serbest bırakmasın.
9. Normal prepare sırasında enjekte edilen allocator yasağıyla testi çalıştır; kapasite aşımı typed hata/ölçülen fallback olsun.

**Test:** binlerce canlı HUD karesi; locale ve text-scale swap; maksimum bar/tooltip/metin; resize; restart; init OOM; sıfır leaked byte/blok.
**Kapanış:** scene load sonrasında steady-state update/render OS heap allocate/free sayısı sıfır; shader/GPU staging dahil ölçüm saklı.
**Commit:** `perf(ui): retain HUD layouts and shape into bounded buffers`.
