# FPS Plan–Uygulama Uyum Denetimi

Tarih: 4 Kasım 2026. İncelenen commit: `747e620e` (`747e620` kısa kimliği).
Kapsam: 11/12 serisi planlar, U00–U35 uygulama iddiaları, native kod, sahne, cook ve kabul kayıtları.
Yeni düzeltme sırası: [13 numaralı plan](../plan/13_fps_gap_closure_plan.md).
Bu denetim oyun kodunu düzeltmez; aşağıdaki sorunlar yeni planın açık işleridir.

## 1. Doğrulanmış başlangıç

- Çalışma ağacı başlangıçta temizdi; kullanıcı sahnesi değiştirilmedi.
- Compliance: sıfır ihlal. Debug Ninja derlemesi geçti.
- Tam Debug CTest: 362 suite, 973 vaka, 610726 assertion; sıfır başarısız vaka.
- Native GPU: `--snapshot @user://audit_20261104_variant6.bmp --variant 6 --width 1280 --height 720 --locale tr-TR`.
- Yeni görüntüde NPC üçgen; HUD panelleri/barları var, sağlık ve ammo metinleri yok.
- [Kayıpsız görüntü kanıtı](../screenshots/fps_plan_audit_2026-11-04.png) ve [hash/ölçüm kaydı](fps_plan_audit_2026-11-04.json).
- Release, sanitizer, editör, paket, 30 dakika stres ve gerçek ses dinlemesi bu denetimde yeniden çalıştırılmadı.

P0: görünür teslimi veya hasar/veri güvenliğini engeller. P1: istenen davranış eksik/yanlış bağlanmış.
P2: mimari ve tekrar üretilebilirlik borcu. Kaynak incelemesiyle bulunan risk, gözlenmiş çökme olarak sunulmaz.
Kabul kaydı eksikliği de tek başına ilgili özelliğin hiç çalışmadığı anlamına gelmez.

## 2. Bulgular

### F01 — P0: HUD metin çağrıları reddediliyor

`fps_ui_renderer.c:21` içindeki `add_text`, son parametreyi `create_text_direct`'e geçiriyor; çağrıların çoğu `NULL` veriyor.
`ui_widget_tree.c:107` bu çıktı parametresini zorunlu tutuyor; gölge çağrısı da `NULL` veriyor. Hatalar yutuluyor.
Bu, yeni GPU görüntüsündeki yazısız HUD ile örtüşüyor. U27–U30'un font/batch testleri runtime metin varlığını kanıtlamıyor.
Kaynak: [renderer](../../src/game/fps_ui_renderer.c), [widget sözleşmesi](../../src/ui/ui_widget_tree.c). Kapanış: R01/R13/R14.

### F02 — P0: Üretim skeletal varlıkları gerçek karakter/kol değil

`cook_fps_skeletal.py:77,117` kol ve zombie için üçer vertex'li örnek üçgenler üretiyor.
Diskteki `fps_arms.smesh` ve `fps_zombie.smesh` başlıkları da 3 vertex/3 index/1 submesh; GPU görüntüsünde üçgen görülüyor.
U15'in gerçek kaynak rig/cook ve U18'in model kabulü karşılanmıyor; format testi içerik kabulünün yerine geçmiş.
Kaynak: [cooker](../../scripts/cook_fps_skeletal.py), [sayısal kanıt](fps_plan_audit_2026-11-04.json). Kapanış: R05.

### F03 — P1: Animasyon örnekleyicisi native sunuma bağlı değil

`fps_gpu_view.c:45` iki palette'i identity ile kuruyor; game kaynaklarında bunları clip sampler ile yenileyen yol bulunamadı.
GPU çizimi bütün NPC'lerde aynı `zombie_palette`'i kullanıyor; snapshot NPC animasyon zamanı/state'i taşımıyor.
CPU animation modülleri mevcut, fakat U16/U17/U18'in bağımsız runtime klip oynatımı tamamlanmış değil.
Kaynak: [GPU view](../../src/game/fps_gpu_view.c), [draw](../../src/game/fps_gpu_draw.c), [snapshot](../../src/game/fps_render_snapshot.h). Kapanış: R06.

### F04 — P0: Bıçak iki hasar yoluna giriyor; ilk saçma farklı kuralla çözülüyor

`fps_shot_execute:163` melee windup başlatıyor, ardından aynı çağrıda ray hasarı hesaplamaya devam ediyor.
`fps_game.c:89` ayrıca aktif pencere temaslarını uyguluyor; aktif pencere öncesi hasar yolu açık, çift hasar riski var.
`fps_shot.c:219` çok saçmalı atışın ilk saçmasını spread ray'i yerine doğrudan kamera hedefinden üretiyor.
Kaynak: [shot](../../src/game/fps_shot.c), [melee bağlama](../../src/game/fps_game.c). Kapanış: R02.

### F05 — P0: İşlem atomikliği, çıktı buffer'ı ve tekrar uygulama korunumu eksik

`fps_shot.c:155` ammo/cooldown/recoil'i sonraki fallible sorgulardan önce değiştiriyor; doğrulama caller buffer pointer'larını sınamıyor.
`fps_shot_apply_to_game:251` aynı sonucu ikinci kez uygulamayı engellemiyor ve fallible olay yazımlarını `engine_result_ignore` ile geçiyor.
`test_shot_id_advances` yalnız ID artışını sınar; duplicate-result uygulamasını sınamaz. Fiilen çökme bu denetimde tetiklenmedi.
Kaynak: [shot](../../src/game/fps_shot.c), [test](../../tests/game/test_fps_shot.c). Kapanış: R02/R15.

### F06 — P1: Reload sayacı var, ayrılan şarjörün render/ses bağlantısı yok

`fps_gpu_draw_weapon:143` silahı bütün mesh olarak çiziyor; magwell/eldeki/yere düşen parça çizimi ve gövdeden gizleme yok.
`fps_weapon.c:163` stage sesini yerel değişkende bırakıyor; düşen şarjör `:171` oyuncu socket'i yerine dünya başlangıcına doğuyor.
Reload stage süreleri animation clip marker'ından bağımsız; U20'nin görünür parça ve tek saat sözleşmesi karşılanmıyor.
Kaynak: [weapon](../../src/game/fps_weapon.c), [reload](../../src/game/fps_reload_state.c), [draw](../../src/game/fps_gpu_draw.c). Kapanış: R07.

### F07 — P1: Kapı/el teması hesaplanıyor, rig'e uygulanmıyor

`fps_hand_interaction.c:62` IK sonucu üretiyor; renderer bu `ik_result`/hand state'i tüketmiyor.
`:130` kapıyı REACHING başlangıcında toggle ediyor; kanat hareketi GRASPING/MOVING_LEAF temas anını beklemiyor.
Kapı yönünü belirleyen bazı yollar scene yaw yerine door index varsayımı kullanıyor; döndürülmüş instance kabulü eksik.
Kaynak: [hand](../../src/game/fps_hand_interaction.c), [draw](../../src/game/fps_gpu_draw.c). Kapanış: R08/R09.

### F08 — P1: Sedye kamera ve silah indirme verisi çizime ulaşmıyor

`fps_render_snapshot.c:12` kamera quaternion'u ve gurney lower weight kopyalıyor.
GPU kamera yalnız `player.yaw/pitch` kullanıyor; silah pozu snapshot lower weight'i veya hand lower weight'i tüketmiyor.
Oyuncunun konumu/eye height değişiyor, fakat planlanan yatış geçişinin tamamı görünür değil.
Kaynak: [snapshot](../../src/game/fps_render_snapshot.c), [kamera](../../src/game/fps_gpu_draw.c), [pose](../../src/game/fps_weapon_pose.c). Kapanış: R10.

### F09 — P1: Editör JSON → native aktarımı aynı veri sözleşmesini korumuyor

`fps_scene_json.c:26` ikinci bir sayı okuyucu kullanıyor; üs biçimini işlemiyor, string escape/nested entity ayrımı sağlam değil.
Explicit bloklarda persistent ID, özel hinge/handle/leaf ve gurney socket alanlarının tamamı okunmuyor; default değerler devreye giriyor.
C# round-trip testi native import eşitliğinin yerine geçmiş. Kaynak: [native parser](../../src/game/fps_scene_json.c).
Kapanış: R08; mevcut genel JSON/reflection hattı kullanılacak, ikinci serializer büyütülmeyecek.

### F10 — P1: İstenen antrenman hedefi ve buzdolabı oynanan sahnede yok

`fps_training_target_init` için üretim game kaynaklarında çağrı bulunamadı; sahne binding apply training rolünü monster'a çevirmiyor.
`fps_shooter_polygon.scene` 29 entity içeriyor ve explicit interaction kaydı yok; default prop üretimi gurney/vending ile sınırlı.
Fridge asset ve target unit testi bulunması onları oynanabilir sahneye yerleştirmiyor.
Kaynak: [binding](../../src/game/fps_scene_bindings.c), [spawn](../../src/game/fps_game_lifecycle.c), [kanıt](fps_plan_audit_2026-11-04.json). Kapanış: R08.

### F11 — P1: NPC yolu planlanan oda graph/local grid değil

Engelde `fps_monster_navigation.c:106` yalnız seçilen kapı merkezi ve hedefi waypoint yapıyor.
Seçim gerçek oda bağlantı zincirini aramıyor; geçerli kapı bulunmazsa başlangıç indisi dönebiliyor. Lokal kaçınma bunu A* yapmıyor.
U18'in alternatif çok odalı rota ve mobilya çevresi kabulü yeni senaryo gerektiriyor.
Kaynak: [navigation](../../src/game/fps_monster_navigation.c). Kapanış: R06/R15.

### F12 — P1: Tracer ucu gerçek pellet sonucu değil; flash/ribbon yerine küpler

`fps_shot.c:260` SHOT.position'ı namlu + kamera yönü × tam menzil olarak veriyor; gerçek hit konumu impact event'te ayrı.
VFX tracer'ı SHOT event'inden doğuruyor; flash/tracer/particle çizimi beyaz küp mesh'ini kullanıyor, authored atlas yok.
Depth testi bağlı; buna rağmen planlanan gerçek bitiş, görünür namlu sprite'ı ve sabit upload batch'i tamamlanmış sayılmaz.
Kaynak: [shot](../../src/game/fps_shot.c), [effects](../../src/game/fps_muzzle_effects.c), [pass](../../src/renderer/passes_3d/tracer_pass.c). Kapanış: R11.

### F13 — P1: Decal normal/height destekli oyuk değil

`fps_gpu_frame.c:43` decal pass'ine beyaz küp texture/mesh'i veriyor; ortak mesh fragment shader yalnız albedo/tint okuyor.
`decal_pass` ince renkli kutular çiziyor. Normal/height atlası, receiver yüzüne tam footprint kırpma ve oyuk aydınlatması yok.
Merkez noktanın bounds içinde olması, iz kenarlarının kapı boşluğuna taşmasını önlemiyor.
Kaynak: [pass](../../src/renderer/passes_3d/decal_pass.c), [shader](../../data/shaders/fps_mesh.frag.glsl). Kapanış: R12.

### F14 — P1: Menü/input/prefs/i18n/tipografi birbirine bağlı değil

Menü navigation/activate/prefs API'lerinin game runtime çağrıları bulunamadı; HUD/menu metinleri `_defs.h` içinde İngilizce.
Renderer theme default kullanıyor; `fps_ui_theme_load` üretim yolundan çağrılmıyor. Locale değiştirmek bu metinleri çevirmiyor.
Layout rect testi, çizilen font boyutu/line height/text scale'in uygulandığını kanıtlamıyor.
Kaynak: [UI](../../src/game/fps_ui_renderer.c), [menu](../../src/game/fps_ui_menu_defs.h), [theme](../../src/game/fps_ui_theme.c). Kapanış: R13.

### F15 — P1: UI saati sıfır; HUD damage tüketicisi eksik

`fps_ui_renderer.c:231` feedback update'i her prepare'da `dt=0` ile çağırıyor; fade/timer ilerlemiyor.
`fps_gpu_frame.c:89` HUD modelini her kare sıfırdan oluşturuyor; dispatch HUD cursor'ını ilerletiyor ama damage'i modele beslemiyor.
State değişimi efektleri ile gerçek damage event marker'ları ayrılmalı; pause UI saati gameplay saatinden bağımsız olmalı.
Kaynak: [frame](../../src/game/fps_gpu_frame.c), [dispatch](../../src/game/fps_game_module.c). Kapanış: R03/R13.

### F16 — P1: Metin düzeltmesinden sonra sıcak döngü heap tahsisi açılacak

UI prepare ağacı her kare cleanup/init ediyor; widget layout `ui_text_shaper_shape` yolunu kullanıyor ve bu yol heap allocate ediyor.
Mevcut F01 metin yaratılmasını engellediğinden bu tahsis yolu kısmen maskeleniyor. Sıfır-leak testi sıfır-frame-allocation testi değil.
Caller-owned shaping API'si mevcut; runtime onu kullanmıyor. Kaynak: [tree](../../src/ui/ui_widget_tree.c), [shaper](../../src/ui/ui_text_shaper.c).
Kapanış: R14; F01 düzeltildikten sonra gerçek font/HUD ile sayaç ölçülecek.

### F17 — P1: Dış config yükleyicileri var ama bazıları bypass ediliyor

GPU view `fps_muzzle_effects_init(..., NULL)` ve `fps_impact_pool_init(..., NULL)` kullanıyor; theme de default'a dönüyor.
Effect/decal/theme load fonksiyonlarının varlığı config değişikliğinin oyuna yansıdığını göstermiyor; anim/reload/IK tunable'ları header'da.
Schema dışı/sessiz fallback, U03 ve RULE-02 ile çelişiyor. Kaynak: [view](../../src/game/fps_gpu_view.c), [theme](../../src/game/fps_ui_theme.c).
Kapanış: R04 ve her özelliğin kendi paketi.

### F18 — P1: Senaryo capture gerçek presentation tüketimini atlıyor

`fps_scenario.c:58` tüm tüketicileri digest için boşaltıyor; snapshot kaydı yalnız dönen oyun snapshot'ını çiziyor.
VFX/HUD presentation'a aynı olayların işlendiği ortak dispatch çağrısı yok. Variant 1–5 yalnız slot değiştiriyor.
U33 belgesindeki variant 1/2/3 isimleri de gerçek AK/P90/Glock slot sırasıyla uyuşmuyor.
Kaynak: [scenario](../../src/game/fps_scenario.c), [capture](../../src/game/fps_gpu_snapshot.c). Kapanış: R03/R16.

### F19 — P1: Görsel/işitsel kabul kapsamı fazla geniş yazılmış

`validate_fps_visuals.ps1` BMP başlığı/boyutu/hash ayrımını sınar; semantik piksel farkı, animasyon videosu veya cihaz sesi üretmez.
`fps_acceptance_evidence.md` bunu talep matrisine kabul diye bağlıyor; işitsel bölüm mock test özelliklerini listeliyor.
Bu kayıtlarda U33 için gereken video/gerçek ses dosyası bağlantıları bulunamadı; yeni kayıtlar olmadan işitsel kabul doğrulanamaz.
Kaynak: [kabul kaydı](fps_acceptance_evidence.md), [script](../../scripts/validate_fps_visuals.ps1). Kapanış: R00/R16.

### F20 — P1: U34 raporu tam rota ve süre koşulunu karşılamıyor

Rapor `scenario=spawn_rotation`, 2 saniye warmup ve 6 saniye ölçüm ×3 içeriyor; GPU/draw/heap sayaçları `null`.
Plan 10 saniye warmup + 60 saniye ×3 ve normal/yoğun çatışma/etkileşim rotaları istiyor.
143,99 FPS sonucu bu dar koşul için geçerli; tam rota veya sıfır heap kabulü değildir.
Kaynak: [ham rapor](fps_polish_u34_perf.json), [ölçüm script'i](../../scripts/measure_performance.ps1). Kapanış: R17.

### F21 — P1: Stres/sanitizer ve paket kabulünün kanıt zinciri eksik

30 dakika stres/pool watermark/heap/GPU retirement kaydı ve bu build'e bağlı Linux ASan başarı çıktısı kabul belgelerinde bulunamadı.
CI tanımı mevcut; workflow dosyası tek başına başarılı koşu kanıtı değildir. Paket testi variant 5 BMP varlığı/boyutuna bakıyor.
BuildService bütün data ağacını kopyalıyor; planlanan bağımlılık manifesti ve paket üzerinde tam oynanış rotası doğrulaması yok.
Kaynak: [paket testi](../../editor/Tests/EditorPackagingTests.cs), [BuildService](../../editor/Services/BuildService.cs). Kapanış: R15/R18.

### F22 — P2: Sunum sahipliği ve domain sınırları yeniden karışmış

Düşen şarjör pool'u FpsWeaponInventory içinde gameplay'e ve snapshot kopyalarına girmiş; normalde presentation sahibi olmalı.
Genel `renderer/passes_3d/decal_pass` ve `tracer_pass` game türlerini/header'larını include ediyor; bağımlılık yönü ters.
Compliance sonucu bu semantik/mimari çelişkileri yakalamıyor. Kaynak: [weapon](../../src/game/fps_weapon.h), [decal pass](../../src/renderer/passes_3d/decal_pass.c).
Kapanış: R04/R07/R11/R12/R14.

## 3. Kabul kararının sınırı

Altyapının bütünü iptal edilmiyor: RHI pass sırası, olay stream'i, hitscan, font ve matematik API'leri yeniden kullanılabilir.
Ancak “U00–U35 tam teslim” kaydı bu bulgular kapanana kadar nihai kabul olarak kullanılmamalı.
Özellikle U11/U13–U20/U21–U31/U32–U35 için ilgili bulgu kapıları yeniden açılır; geçmiş test sonuçları korunur.
Yeni plandaki R paketleri uygulanıp davranış/üretim içerik/gerçek kanıt ayrı ayrı geçtiğinde kabul tekrar verilir.
