# FPS Plan–Uygulama Yeniden Denetimi

Tarih: 4 Kasım 2026. İncelenen HEAD: `1a87b2c`.
Kapsam: özgün [talep matrisi](../plan/11d_fps_validation_delivery.md), [13 numaralı plan](../plan/13_fps_gap_closure_plan.md), R kayıtları, kaynak, testler ve mevcut teslim artefaktları.
Sonuç: 20 açık/örtüşmeyen madde; yeni uygulama sırası [14 numaralı planda](../plan/14_fps_verified_completion_plan.md).
Bu çalışma oyun kodunu değiştirmez. Aşağıdaki önerilen kırmızı regresyonlar henüz eklenmiş testler değildir.

## 1. Tekrar doğrulanan durum

- Başlangıç çalışma ağacı temiz; Debug Ninja başarılı, compliance sıfır ihlal.
- Tam CTest: 376 suite, 1049 vaka, 654764 assertion; tamamı geçti.
- Güncel native GPU: varyant 4/6/8, 1280×720, `tr-TR`; üç süreç de exit 0.
- [Varyant 6](../screenshots/fps_reaudit_2026-11-04_v6.png): üst ve alt HUD etiketleri çakışıyor/kırpılıyor; namlu efekti hacimli kutu görünümünde.
- [Varyant 4](../screenshots/fps_reaudit_2026-11-04_v4.png): bıçak elde, fakat idle kol pozu tabanca/rifle tutuşuna benziyor.
- [Varyant 8](../screenshots/fps_reaudit_2026-11-04_v8.png) mevcut reload/switch senaryosunun tek karesidir; tüm reload evrelerini kanıtlamaz.
- Kanıt kimlikleri, executable/config/asset hash'leri ve ölçüm özeti [JSON kaydında](fps_gap_reaudit_2026-11-04.json).
- Paket executable mevcut ve R18 manifestindeki SHA256 ile aynı; dokuz eski performans ham CSV'si ve 18 eski BMP de mevcut. Bunlar yok sayılmadı.
- Rig cook, bağımsız NPC paletleri, A*, hitscan/melee ayrımı, hedef rolü, gerçek tracer ucu ve retained UI buffer gibi kazanımlar korunmalı.

## 2. Açıklar ve dayanakları

### D01 — Kapanış belgeleri birbirini ve kabul koşulunu tutmuyor — P0

13 başlığı “uygulanmadı”, ilerleme tablosu bütün R'leri “Geçti”, R16 satırı ise cihaz sesini açık gösteriyor.
R18 raporu F19/F21'i koşulsuz çözüldü sayıyor. Geçen test sayısı bu çelişkiyi gidermez.
Kod/test, runtime ve gerçek kabul durumları ayrı tutulmalı; önceki kesin kapanış ifadeleri bu denetimle sınırlandırılmıştır.

### D02 — Font cache kimliği farklı atlaslar arasında karışıyor — P0

`fps_ui_renderer.c:85` tek cache'i bold fontla kuruyor; regular widget'lar da aynı cache'i alıyor.
`ui_text_shaper.c:9` cache sonucunun istenen fonta ait olduğunu kontrol etmiyor. Regular texture üzerine bold glyph UV/metric kullanılması kaynakta mümkün.
GPU'daki bozuk regular etiketler bu yol ile uyumlu; tek kök neden olduğu iddia edilmiyor. İki gerçek atlası karıştıran regresyon gerekli.

### D03 — Gerçek metin boyutları ve reload HUD'u yerleşim sözleşmesini karşılamıyor — P1

`fps_hud_layout.c` kutuları temel sabitlerden kuruyor; gerçek EN/TR glyph ölçümü alt etiketleri korumuyor. Yeni GPU görüntüsünde çakışma doğrudan görülüyor.
`fps_ui_hud_widgets.c:114` no-mag durumunda erken dönüyor; reload progress kayboluyor. `:121` tüp reload toplamı yerine tek klip süresini kullanıyor.
100/125/150% font ölçeği, 640–1440p ve bütün reload evreleri için gerçek metin sınırları sınanmalı.

### D04 — Menü seçimi ile tercih/eylem uygulaması tamamlanmamış — P1

`fps_ui_menu_activate` yalnız action döndürüyor; `fps_input.c:93` Help/Back eylemini işlemiyor, text-scale tercihini çevirmiyor, locale tercihini güncellemiyor.
`fps_ui_renderer_prepare` ekranı her kare pause/game-over/victory'den tekrar seçiyor; Help alt ekranının kalıcılığı tanımlı değil.
`fps_ui_renderer_set_action_map` için üretim çağrısı bulunmadı. Kaydedilen tercihin gerçek locale/scale ile eşitliği ve reduced-motion kontrolü açık.

### D05 — UI saati hâlâ simülasyon adımından geliyor — P1

`fps_gpu_view.c:121` son fixed-step dt'yi saklıyor; `fps_gpu_frame.c:111` her render'da aynı değeri yeniden tüketiyor.
60 Hz simülasyon ve farklı render FPS'lerinde UI süreleri farklı ilerleyebilir; sıfır/çoklu update ve pause ayrı doğrulanmalı.
Render callback'ine gerçek frame clock/delta ve bir defalık tüketim kimliği aktarılmalı.

### D06 — Sıfır heap, eksiksiz retained text ve hata aktarımı anlamına gelmiyor — P1

`fps_ui_renderer.c:130` bütün widget'ları her prepare'da temizliyor; değişmeyen metin de yeniden shape ediliyor.
`ui_widget_tree_reshape_text` dönüş tipi void; shape/kapasite hatası dışarı aktarılmıyor ve widget dirty=false oluyor. Menü çizimi de birçok fallible sonucu ignore ediyor.
1024 quad havuzu en kötü Türkçe yardım, iki font, gölge ve maksimum bar yüküyle doğrulanmamış; sessiz yazı kaybı için negatif test gerekli.

### D07 — Gerçek ayrılabilir şarjör ve silaha özel grip yok — P1

`fps_gpu_draw.c:177` düşen parçayı küp, `:208` eldeki parçayı `pose.grip` üzerinde küp çiziyor; silahın bütün mesh'i koşulsuz çiziliyor.
Body magazine submesh'ini gizleyen yol ve ayrı AK/P90/Glock magazine asset'i görünmüyor; magwell/grip rigid silah modelinden geliyor (`fps_weapon_pose.c:53`).
Kol idle/reload seçimi silaha göre grip varyantı seçmiyor. Bıçak idle duruşu güncel karede de doğal tutuş kabulünü karşılamıyor.

### D08 — “Çoklu marker” çıktısı tek ses/bool'a indirgeniyor — P1

`fps_reload_state_step` birden fazla evreyi while ile geçip yalnız son audio ve tek drop bayrağı döndürüyor (`fps_reload_state.c:216`).
`fps_weapon_update_events` ve `fps_game.c` bu tek değeri iletiyor; büyük delta'da ayrı Remove/Seat/Chamber/InsertShell olayları korunmuyor.
Drop pose çözümü başarısızsa durum değişmiş olmasına rağmen hata iletilmeyebiliyor. Event kapasitesi ve commit sınırı yeniden sınanmalı.

### D09 — Kapı eli gerçek rig'e uygulanmıyor — P1

`fps_hand_interaction.c:60` shoulder/elbow/wrist'i sabit kamera offset'lerinden kuruyor; `ik_result` üretim tüketicisi yalnız bu modülde bulunuyor.
Snapshot el hedefi/IK blend verisi taşımıyor; `fps_character_animation_arms` reach/grasp veya IK paleti uygulamıyor.
Kapı hareketini geciktirmek tek başına görünür el teması değildir. Aynı modülde kapı ekseni hâlâ index'ten çıkarılıyor (`:45`).

### D10 — Scene parser ve alan eşitliği hâlâ eksik — P0

`fps_scene_json_scanner` hâlâ elle sayı/key/string tarıyor; ortak typed JSON/reflection hattına geçiş yapılmamış.
`fps_scene_json.c:139` PersistentId'yi float üzerinden uint32'ye çeviriyor; 2^24 üstü kimliklerde hassasiyet kaybı, sınır dışı girdide dönüşüm riski var.
Room/bounds/socket gibi alanlarda default/çıkarım sürüyor; Children için metin sınırı bulmak parent world transform eşitliği değildir.
C# testi serialize→C# deserialize yapıyor; C#→native→runtime alan bazlı ortak fixture/digest kanıtı yok.

### D11 — Training actor üretimi yapılandırma ve kapasite hatalarını gizliyor — P1

`fps_game_lifecycle.c:116` capacity doluyken training prop'u sessiz atlıyor, `:118` default header health ile doğuruyor; init hatasını yaymıyor.
Aynı yol disabled/despawned training prop'u açıkça filtrelemiyor ve R06 ortak spawn/timing yolunu kullanmıyor.
Hedef/reset/zafer ayrımı mevcut; sahne kimliği, can profili, görünür hasar bilgisi ve hata politikası tamamlanmalı.

### D12 — Kamera/sedye socket sözleşmesi kısmi — P1

Quaternion world/HUD çizimine taşınmış; focus, aim ve weapon pose hâlâ player yaw/pitch'ten bağımsız yön üretiyor (`fps_weapon_pose.c:20`).
`fps_gurney_interaction.c:133` yatış dünya noktasını sıfır offset'ten kuruyor, `:140` entry yerine çıkışlardan birini seçiyor; lying X/Z ve authored entry tam tüketilmiyor.
Scene→runtime gurney alanlarının kopyalandığı doğrulandı; açık, bu alanların son kamera/hareket tüketimindeki eşitliktir.

### D13 — Flash/ribbon matematiği gerçek quad/batch çizimine bağlanmamış — P1

`fps_gpu_frame.c` tracer/flash pass'ine küp vertex/index buffer'ı veriyor; billboard matrisi bunu gerçek bir quad yapmıyor.
`tracer_pass.c` her eleman için ayrı uniform ve draw üretiyor; instance/vertex batch yok.
`fps_mesh.frag.glsl` texture alpha'sını kullanmıyor. Flash sprite'ın alpha kesimi ve yakın duvar görünümü kabulü eksik; yeni karede kutu etkisi görülüyor.

### D14 — Decal normal/height dokusu shader tarafından örneklenmiyor — P1

`fps_gpu_assets.c:90` decal için ortak `fps_mesh` shader'ını seçiyor. Fragment yalnız albedo sampler içeriyor; ikinci bound normal/height texture tüketilmiyor.
`fps_decal_geometry.c:6` tam polygon kırpma yerine AABB kenarına göre tek kare boyutunu küçültüyor; raf/kapı boşluğu/mesh üçgen sınırı çözülmüyor.
Normal dönüşümü ve receiver-local kayıt kazanımları korunmalı; dedicated shader, gerçek footprint ve eğik/yakın GPU kabulü gerekli.

### D15 — Gerekli config/hata sözleşmesinde sessiz fallback sürüyor — P1

`fps_gpu_assets.c:148` theme/prefs yükleme hatalarını ignore ediyor; prefs loader OOM/parse hatasını OK/default'a çevirebiliyor.
Magazine gravity/drag/bounce/lifetime ve hand/gurney zamanları header değerlerinden geliyor; R04'ün “gerekli ayarlar” kapanışı bu tüketicileri kapsamıyor.
Yok kullanıcı tercihi ile bozuk zorunlu içerik/OOM ayrılmalı; yalnız açıkça opsiyonel veride default kullanılmalı.

### D16 — Native 30 dakika stres ve bütünleşme kapsamı tekrar üretilebilir değil — P0 kabul

R15 raporu 108000 tick/native 30 dakika diyor; sunulan sistem testi 500 tick, helper/game API ve NULL feedback kullanıyor.
CSV mevcut fakat üretici komut, full build kimliği, başlangıç/bitiş duvar saati ve gerçek sayaç kaynakları raporda bağlı değil.
Bu inceleme stresin hiç çalışmadığını ispatlamaz; mevcut artefaktlar istenen native GPU/audio/resource koşusunu doğrulamaya yetmiyor.

### D17 — Linux sanitizer workflow seçenekleri gerçek CMake seçeneğiyle uyuşmuyor — P0 kabul

`.github/workflows/ci.yml:26` ENGINE_ENABLE_ASAN/UBSAN geçiriyor; `CMakeLists.txt:13` ve compiler flags yalnız ENGINE_ENABLE_SANITIZERS kullanıyor, default OFF.
Workflow varlığı enstrümantasyon kanıtı değil. Raporda başarılı Linux run URL/ID, compiler command ve ham ASan çıktısı bağlı değil.
Windows yerel trap raporu ayrı tutulmalı; Linux işinde gerçek compile/link flags ve başarısız probe kontrolü gerekli.

### D18 — Piksel yoğunluğu özgün davranışların semantik/video/ses kabulünü karşılamıyor — P0 kabul

R16 JSON'unda 18 kare var: iki dilin yalnız 640×360 profili. Rapordaki 720p ve bütün etkileşim/reload evreleri bu listede yok.
Validator yalnız genel parlak piksel/merkez renk sayısı ve hash farkını denetliyor; yazı çakışması, insan pozu ve el teması bu kontrolden kaçıyor.
Docs altında yalnız R06 replay GIF'leri bulundu; istenen normal reload/knife/door/fridge/gurney video dosyaları ve cihaz ses kaydı bağlı değil.
Cihaz sesi açık tutulmalı; PCM testi, duyulur çıkışın kabulü sayılmamalı.

### D19 — Rota ve heap performans sonuçları gerçek kapsam ölçümü değil — P0 kabul

`measure_performance.ps1:34` Route değerini executable'a göndermiyor; `engine_app.c:173` benchmark'ta yalnız sağa bakış tuşu basıyor.
Script `:84–91` drawCalls=48, heap=0 ve coverage değerlerini sabit yazıyor. Telemetri yalnız frame/interval/work sütunlarına sahip.
Üç JSON'un her biri warmup=2, measure=10, üç koşu; 10+60 saniye×3 sözleşmesi karşılanmıyor. Ham CSV'ler mevcut, fakat iddia edilen rotaların kanıtı değiller.

### D20 — Paket hash'i doğru; bağımlılık kapanışı ve davranış eşitliği kanıtı eksik — P1 kabul

R18 executable SHA256 doğrulandı. BuildService klasör kopyalıyor; manifest asset/texture/clip/font/audio/shader/license bağımlılıklarını dosya hash'leriyle kapatmıyor.
Manifest dört self-test PASS ve tek executable hash taşıyor; native Game/standalone aynı input/seed için ammo/health/score/interaction/event digest karşılaştırması yok.
Son paket kabulü açık D07–D19'u devralmalı; tek snapshot veya self-test adı tam rota/video/ses eşitliği değildir.

## 3. Yorum sınırı ve uygulanacak değişiklik

Kaynakta kesin görülen bağlantı eksikleri ile henüz kanıtlanmamış runtime kabulü ayrı yazıldı; doğrulanmamış yeni bir özellik arızası test geçmiş gibi sunulmadı.
20 bulgu için düzeltme, ilk kırmızı regresyon, bağımlılık ve çıkış kapısı [14](../plan/14_fps_verified_completion_plan.md), [14a](../plan/14a_fps_behavior_repair_contracts.md), [14b](../plan/14b_fps_evidence_delivery_gates.md) belgelerinde tanımlıdır.
R geçmişi silinmez; geçerli alt testler korunur. Bu denetimle çelişen “R00–R18/F01–F22 koşulsuz kapandı” sonucu yeniden kullanılamaz.
