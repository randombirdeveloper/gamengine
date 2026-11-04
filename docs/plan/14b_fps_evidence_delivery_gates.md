# FPS Kanıt, Ölçüm ve Teslim Kapıları

Üst plan: [14](14_fps_verified_completion_plan.md). İlgili işler: Q00, Q12–Q16.
Eski R15–R18 raporları tarihsel artefakttır; yeniden denetimdeki açık kabul maddelerini kendiliğinden kapatmaz.

## 1. Ortak kanıt şeması — Q00

Her test/kare/video/ses/CSV/paket kaydı şu verileri taşımalı:

- Full commit ve varsa dirty diff hash'i; untracked source/asset girdilerinin ayrıca hash'i.
- Executable, source/build flags, scene, config, asset/font/audio/clip/shader/provenance hash'leri.
- Çalıştırılan komut, preset/compiler, locale, resolution/DPI/text-scale, seed, tick/input rota kimliği.
- Gerçek başlangıç/bitiş UTC ve monoton süre; ölçüm süresi ile simülasyon süresi ayrı alanlar.
- Seçilen GPU/audio device ve driver; alınamayan bilgi açık `unavailable`, gerekli ama alınmayan kanıt kabulde `open`.
- Ham artefakt dosyası, SHA256, üretici tool/run ID ve ölçümden türeyen sonuç alanları.

Rapor üretici sabit coverage/heap/draw veya yalnız “PASS” yazarak kapanış veremez.
Şema doğrulayıcı eksik dosya/hash, yanlış build, yanlış süre, farklı seed ve desteklenmeyen kesin kapanışı reddetmeli.
Kanıtın güncelliği için `src/data` değişiklikleriyle hangi kabulün tekrar gerekeceği bir dependency map'te tutulmalı.

## 2. Gerçek girişlerden bütünleşme — Q12

Mevcut testler korunur; aşağıdaki katmanlar aynı girdiyi sırayla sınar:

1. Saf domain/marker/geometri kontratı ve negatif girdiler.
2. `FpsGame` state/ammo/health/score/generation invariants.
3. Module bootstrap + gerçek InputManager actions + scene load + feedback consumer'ları + snapshot.
4. Draw command/palette/texture binding ve native GPU/audio çalışma yolu.

16 senaryonun her birine gerçek talep, giriş katmanı, fault point ve gözlenen sonuç yazılır; test adından kapsam çıkarılmaz.
Pause/death/slot-switch/restart/focus-loss/unload ve çoklu marker/session replay matrisi bütün ilgili evrelerde çalışır.
Query/event kapasitesi/OOM/backend hatası öncesi-sonrası ammo/health/score/cursor/resource refcount eşitliği assert edilir.
Render-only seek/ek render frame'i gameplay olay sayısını değiştiremez; iki aynı actor/prop instance'ı bağımsızdır.

## 3. Sanitizer kapısı — Q12

- CMake'in gerçek `ENGINE_ENABLE_SANITIZERS` seçeneğini kullan; workflow'daki kullanılmayan ENGINE_ENABLE_ASAN/UBSAN ayrımını kaldır veya gerçekten tanımla.
- Linux compile ve link komutlarında `-fsanitize=address,undefined` bulunduğunu denetle; CMake cache'teki ON tek başına yeterli değil.
- Kontrollü negatif instrumentation probe'u ayrı test hedefinde beklenen sanitizer hatasıyla başarısız olmalı; normal testlere bilerek UB ekleme.
- Linux Clang ASan+UBSan tam test/OOM koşusunu CI run URL/ID, full commit, compiler sürümü ve ham log ile sakla.
- Windows MinGW UBSan trap sonucunu ayrı adla raporla; Windows trap başarısını ASan başarısı sayma.
- Son source/asset sürümündeki Debug/Release/sanitizer sonuçlarını aynı evidence manifestine bağla.

İlk kırmızı kapı: yanlış seçeneklerle configure edilen workflow “instrumented” durumunu alamaz.
Çıkış: probe enstrümantasyonu kanıtlar; gerçek suite sıfır sanitizer bulgusu ve sıfır allocator sızıntısı verir.

## 4. Semantik görsel, normal video ve cihaz sesi — Q13

11d'deki her talep için `request → scene/action/tick → test → ROI/reference → video/audio → build hash → status` satırı oluştur.
Genel parlak piksel sayısı/renk çeşitliliği yardımcı tanıdır; doğru label, insan silueti, parça kimliği veya el teması yerine geçmez.

| Alan | Zorunlu görüntü/ölçüm |
| :--- | :--- |
| Silah/NPC | Beş silah idle/fire/hit; NPC chase/attack/hit/death; model/bounds/bar/LOS |
| Reload | AK/P90/Glock eski parça/elde yeni parça/Seat/Chamber; SPAS her shell marker |
| Bıçak | Doğal idle grip, windup/active/recovery ve iptal; tek hasar |
| Door/fridge | Reach/grasp/half/full/release, temas hata ölçüsü, iç raf ve açılan kapağa isabet |
| Gurney | Entry/lowering/lying/look/rising, sonradan bloke iki exit |
| Efekt | Animated muzzle/flash alpha, gerçek hit ucu, yakın/eğik normal-height oyuk ve kenar kırpma |
| UI | EN/TR × 640×360/720p/1080p/1440p × 100/125/150%; gerçek glyph/ink bounds ve menü eylemi |

Snapshot mute kalır. Normal native runtime'da knife/reload/door/fridge/gurney kısa videoları ve beş silah/ambience/stage sesleri kaydedilir.
Video frame numarası, gameplay tick ve temas/Seat anı manifestte eşlenir; GIF replay normal runtime video diye etiketlenmez.
Gerçek cihaz WAV/loopback kaydı mixer/source WAV hash ve output rate ile bağlanır; dinleme kabulü ve PCM enerji testi ayrı sütundur.
Cihaz kaydı alınamıyorsa ses kabulü açık kalır; onaylanmış kayıt dosyası olmadan R16/Q13 kapanmaz.

## 5. Gerçek rota/stres runner ve ölçülebilir sayaçlar — Q14

- Core CLI route seçimini gerçekten parse/validate edip module action runner'a iletmeli; var olmayan CLI seçeneği plan komutu olarak yazılmamalı.
- Rota verisi scene/seed/waypoint/action/feature checkpoint içermeli; üç rota aynı sağa bakış döngüsü olamaz.
- `full_level`: bölüm yol noktaları, görev odaları ve gerekli kapı geçişleri gerçekten tamamlanır.
- `heavy_combat`: izinli yoğun NPC, seri atış, ayrı pellet, tracer/decal/pool yoğunluğu ve ölümler gerçekten üretilir.
- `full_interactions`: birden çok door, fridge ve gurney tam geçişleri ile blocked/cancel durumları gerçekten kullanılır.
- Feature coverage simülasyon geçişlerinden sayılır; action istendi diye “tamamlandı” sayılmaz. Beklenen checkpoint eksikse koşu başarısızdır.
- Frame CSV'ye interval/work yanında sim/animation/VFX/UI/submit, gerçek draw/upload, allocator/pool/voice/asset/GPU retirement sayaçları eklenir.
- Sayaçlar gerçek owner'lardan okunur; heap=0 ve drawCalls=48 gibi sabitler kaldırılır. GPU timestamp yoksa yalnız GPU alanı unavailable olabilir.
- Native GPU/audio aktif 30 dakika stres çalışır; her dakika monoton duvar süresi, completed tick, allocations/live bytes ve kaynak watermark'ı kaydedilir.
- 108000 simülasyon tick'i tek başına 30 dakika gerçek çalışma sayılmaz; hızlandırılmış deterministik test ayrı raporlanır.

Çıkış: source/build kimliği ve ham CSV ile tekrar üretilebilen koşu; kritik drop/ammo çoğalması/double-score sıfır, kaynaklar bounded.

## 6. Dokuz performans koşusu — Q15

Her rota için Release, aynı cihaz/driver/1920×1080/kalite ve VSync ayarında 10 saniye warmup + 60 saniye ölçüm ×3 yapılır.
Ham CSV ve feature coverage aynı run ID'ye aittir; gerçek ölçülen süre 60 saniyeden kısa ise rapor başarısızdır.
Ortalama FPS, p50/p95/p99/worst, >16.67 ms ve >50 ms kare sayıları CSV'den hesaplanır; bunların hepsi elle doldurulamaz.
Kapı: ortalama ≥60 FPS, p99 ≤16.67 ms, >50 ms kare=0; scene load sonrası update/render heap=0 gerçek allocator sayacıyla doğrulanır.
VSync tavanı ve present maliyeti açık yazılır; gerekirse VSync kapalı tanı koşusu eklenir. CPU/present süresi GPU süresi diye adlandırılmaz.
Başarısız koşuda pahalı pass/query düzeltilir ve ilgili davranış testi tekrar çalışır; efektleri gizlemek kabul edilmez.

## 7. Bağımlılık paketi ve native Game eşitliği — Q16

- BuildService start scene→settings→manifest→mesh/texture/rig/clip/font/audio/shader/license transitif kapanışını çıkarmalı.
- Paket manifesti her runtime dosyasının asset ID/relative URI/SHA256/size bilgisini taşımalı; eksik veya yanlış shader/material binding paketi başarısız yapmalı.
- Runtime yalnız cooked veriye ihtiyaç duymalı; source Blender, repo yolu, test fixture, autosave veya önceki user cache bağımlılığı kalmamalı.
- Temiz dizinde farklı working directory ile, repo VFS kökü erişilemezken, Q14 rotaları ve gerekli video/ses denetimi çalıştırılmalı.
- Editörün gerçek executable'ında dört self-test ham log ve hash ile kaydedilmeli; PASS özet alanı tek başına yetmez.
- Editor native Game ve standalone aynı scene/settings/seed/input ile tick başına ammo/health/score/interaction/marker/event digest üretmeli ve eşit olmalı.
- Package executable hash'i, test edilen son source commit ve bütün Q13–Q15 artefaktları aynı final manifestte kapanmalı.

Çıkış: bütün D/Q/R/U satırları kanıtla kapanır. Cihaz sesi veya sanitizer gibi tek bir zorunlu kapı bile açıksa koşulsuz tam teslim ifadesi kullanılmaz.
