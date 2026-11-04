# FPS İyileştirmeleri Sıralı Uygulama Rehberi

Tarih: 3 Kasım 2026. Bu belge ilk uygulama iş sırasıdır; güncel uygulama/kabul durumu değildir.
4 Kasım denetimi: [22 bulgu ve kanıt](../validation/fps_plan_audit_2026-11-04.md); düzeltme sırası [13 numaralı plan](13_fps_gap_closure_plan.md).
U00–U35 için geçmiş kod/test kayıtları vardır; denetimde açılan runtime ve kabul maddeleri kapanmadan nihai teslim kabul edilmez.
Kapsam ve teknik kararların kaynağı: [11 numaralı ana plan](11_fps_feedback_interaction_polish.md).
Bu rehber o planın nasıl kodlanacağını, hangi sırada bağlanacağını ve hangi kanıtla kabul edileceğini tanımlar.
İş paketleri U00–U35 sırasıyla uygulanacak; her paketin çıkış koşulu tamamlanmadan sonraki paket kapatılmayacak.

## 1. Rehberin kullanım şekli

1. Son kabul edilen U numarasını ve commit'i kontrol et; mevcut kullanıcı değişikliklerini `git status --short` ile kaydet.
2. İlgili paketin bağımlılıklarını ve 11a–11d'deki davranış sözleşmesini oku.
3. Paketin test senaryolarını oluştur; ardından veri tipleri, saf mantık ve runtime bağlamasını sırayla uygula.
4. Yalnız modül yazıp bırakma: config, VFS asset, locale, CMake ve test-suite kayıtlarını aynı pakette tamamla.
5. Odaklı testleri çalıştır; sonra ortak doğrulama protokolünü uygula.
6. Paketin gerçek oyun/görsel kabulü varsa kanıtını kaydet; derleme başarısı özellik kabulü yerine geçmez.
7. U numarası, uygulama commit'i, test komutları ve kanıt yollarıyla uygulama günlüğünü güncelle.
8. Yalnız görev dosyalarını stage et, atomik commit oluştur; sonraki U paketine geç.

Her paket aşağıdaki belgede bir geliştirme birimidir; gerekirse daha küçük, her biri çalışan commit'lere ayrılır.
Test geçmeden “tamamlandı” işareti koyma; placeholder/stub üzerinden sonraki pakete ilerleme.
Mevcut kullanıcıya ait `data/scenes/editor_autosave.scene` değişikliğini koru ve görev commit'lerine katma.

## 2. Kesin uygulama sırası

| Sıra | Paketler | Uygulama belgesi | Elde edilecek sonuç |
| :--- | :--- | :--- | :--- |
| 1 | U00–U07 | [Hazırlık, ses, config, input ve olay altyapısı](12a_fps_foundation_steps.md) | Tekrarlanabilir senaryo, duyulur ses, güvenli olay ve kaynak yaşam süresi. |
| 2 | U08–U14 | [İsabet, hasar, recoil ve efektler](12b_fps_combat_steps.md) | Test hedefi, can barı, farklı silah sekmesi, görünür mermi ve yüzey izleri. |
| 3 | U15–U20 | [Cook, iskelet, NPC, bıçak ve reload](12c_fps_animation_steps.md) | Doğru modeller, gerçek kol animasyonu ve görünür şarjör değişimi. |
| 4 | U21–U26 | [Sahne, tooltip, kapı, buzdolabı ve sedye](12d_fps_interaction_steps.md) | Aynı sahne verisinden çalışan, animasyon/çarpışma uyumlu etkileşimler. |
| 5 | U27–U31 | [Font ve UI uygulaması](12e_fps_ui_steps.md) | GPU font çizimi, ferah yerleşim, ekran/dil/DPI uyumu ve geri bildirim efektleri. |
| 6 | U32–U35 | [Kabul, performans ve paketleme](12f_fps_delivery_steps.md) | Kanıtlanmış tam rota, kaynak güvenliği, performans ve kendi başına çalışan paket. |

U00 eski P0'a; U01–U07 P1'e; U08–U11 P2'ye; U12–U14 P3'e karşılık gelir.
U15–U17 P4, U18–U20 P5, U21–U26 P6, U27–U31 P7 ve U32–U35 P8'i gerçekleştirir.
Önceki planın fazları tasarım başlığıdır; bundan sonra uygulama durumu U numarasıyla izlenir.

## 3. Değiştirilmeyecek davranış kararları

- Hasar hitscan kalır; tracer hasarın görsel sunumudur. Pompalının saçmaları gerçek ayrı ray'lerdir.
- Sekme, recoil ve spread'dir; silah/material ricochet sistemi bu sıraya kendiliğinden eklenmez.
- Oyuk etkisi normal/height destekli isabet izidir; fiziksel duvar kesme ve mermi penetrasyonu ayrı iş tanımı gerektirir.
- Antrenman hedefi görev öldürme/oda temizliği/zafer hesabına girmez.
- Sedye yatma/bakma/kalkma etkileşimidir; dünya ilerler, otomatik iyileşme/ölümsüzlük eklenmez.
- Native FPS ve editörün native Game sekmesi aynı uygulamayı kullanır; C# tarafında ikinci bir FPS simülasyonu kurulmaz.
- GPU HUD yenilemesi FPS oyun ekranlarını kapsar; dungeon fontu ve WPF editör panelleri kendi alanlarında korunur.
- 11a–11d'deki sayısal öneriler dış config başlangıcıdır; doğrulanmış ölçüm sonucu değiştirilir.

## 4. Ortak modül üretme ve kayıt protokolü

Her yeni modül için şu sırayı uygula:

1. Domain ve bağımlılık yönünü seç; başlığa yalnız asgari kontratı ve forward declaration'ları koy.
2. `<modül>_defs.h` içinde sabit/anahtarları, gerekiyorsa `_types.h` içinde salt POD tipleri tanımla.
3. Aynı dizinde `<modül>.h/.c` oluştur; uygulamanın ilk include'u kendi header'ı olsun.
4. `tests/<domain>/test_<modül>.h/.c` ve test sabitlerini aynı işte ekle.
5. İşlev, sınır/geçersiz girdi, hata enjeksiyonu ve sıfır sızıntı katmanlarını kapsa.
6. Kaynak ve test dosyalarını owning CMake target'ına açıkça ekle; `file(GLOB)` kullanma.
7. `test_<modül>_register_suite` çağrısını doğru suite aggregator'ına bağla.
8. 240 satıra yaklaşan kod/registrasyon dosyasını sorumluluğuna göre böl; 300 satır sert sınırı aşma.

Yeni modül isimleri bu rehberde planlanan hedeflerdir; oluşturuluncaya kadar mevcut dosya/API gibi kullanılmaz.
İkinci kez gereken algoritmayı kopyalama; mevcut math, SlotMap, VFS, schema, shaper ve RHI yordamını genişlet.

| Yeni/değişen alan | Mevcut kayıt noktası | Büyüme çözümü |
| :--- | :--- | :--- |
| FPS modülleri | `cmake/engine_game_targets.cmake` | Yeni `engine_fps_*_sources.cmake` dosyaları; mevcut `engine_game` üzerine `target_sources`. |
| FPS testleri | `cmake/engine_test_game_targets.cmake`, `tests/test_suites_game.c` | Odaklı `test_suites_fps_*` `.h/.c` aggregator'ları. |
| Renderer/RHI | `cmake/engine_renderer_targets.cmake` | Pass gruplarına göre açık source dosyaları. |
| Assets/ECS/scene | `cmake/engine_world_targets.cmake` | Alanın owning target'ına kayıt; oyun bağımlılığı ekleme. |
| Input/audio/UI | `cmake/engine_targets.cmake`, `cmake/engine_gameplay_targets.cmake` | Gerçek owning target'ı koru, üçüncü parti tip sızdırma. |
| Yeni animation domain'i | Yeni `cmake/engine_animation_targets.cmake` | Math/assets/foundation bağımlılığı; renderer/game'e ters bağımlılık yok. |
| Shader'lar | `cmake/engine_fps_shaders.cmake` | GLSL ve paketlenen SPIR-V'nin aynı kaynaktan üretimi. |

## 5. State ve kaynak sahipliği

| Veri/kaynak | Sahip ve ömür | Tüketim kuralı |
| :--- | :--- | :--- |
| Sağlık, ammo, recoil, AI, interaction | `FpsGame`, oturum/sabit adım | Tek otorite; renderer ve ses bu durumu yazmaz. |
| Doğrulanmış settings | Modül bootstrap, oturum | Yükleme tamamlanınca immutable; render değiştirilebilir config işaretçisi tutmaz. |
| Olay akışı ve tüketici cursor'ları | `FpsGameModule` alt bağlamı, oturum | Simülasyona çağrı süresince writer; Audio/VFX/HUD bağımsız okur. |
| Önceki/güncel çizim verisi | `FpsRenderSnapshot` POD | Sahip olunan pointer/havuz yok; sabit adımdan sonra kopyalanır. |
| Decal/tracer/düşen şarjör | Sunum bağlamındaki bounded pool | Olay kimliğiyle bir kez spawn; reset/unload nesliyle temizlenir. |
| Mesh/rig/clip/font/texture | AssetRegistry handle'ları | Oturum boyunca acquire; tüketici durduktan sonra release. |
| Voice | Audio playback bağlamı | Tek seferlikler biter; loop/iptal edilebilir sesler handle ile durdurulur. |
| GPU buffer/texture/pipeline | İlgili render pass | Resize/unload fence güvenli retirement; sıcak döngüde create yok. |

Kurulum sırası: settings → asset registry/acquire → gameplay/world → olay/presentation → GPU/audio bağlama → ilk snapshot.
Kapatma sırası: input/üretimi durdur → voice'ları durdur → pass/pool'ları boşalt → GPU retirement → asset release → settings/world/event destroy.
Ara aşama başarısızsa yalnız edinilen kaynakları ters sırada geri al; out-pointer'ları null/invalid duruma getir.

## 6. Her paket sonunda çalıştırılacak doğrulama

Komutları ayrı çalıştır; her exit code'u denetle. Biri başarısızsa sıradaki kapıya geçme.

```powershell
powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1
ninja -C build/ninja-debug
ctest --test-dir build/ninja-debug --output-on-failure
git diff --check
```

Yeni target/source kaydı configure gerektiriyorsa önce `cmake --preset ninja-debug` çalıştır.
Odaklı suite filtresini test runner'ın gerçek suite adına göre seç; tam CTest'in yerini tutmaz.
Her kod paketi sekiz soruluk öz denetimi ve bellek/overflow/UAF incelemesini de tamamlar.
Gerçek GPU/işitsel kapılar headless birim testlerinden ayrı tutulur; testlerde duvar saati beklemesi kullanılmaz.
Shader/asset/schema değişikliği ilgili başarısız yükleme ve paket bağımlılığı testini de tetikler.

## 7. Uygulama kaydı ve durma kuralları

İlk uygulama adımında `docs/validation/fps_polish_progress.md` oluştur; tablo başlığı `U, durum, uygulama commit'i, test, kanıt, açık sorun` olsun.
Günlük 240 satıra yaklaşınca oturum/özellik gruplarına böl; index bağlantılarını koru.
Commit'i oluştururken günlükte adım kimliği bulunur; commit hash'i sonraki kayıt güncellemesinde veya manifest üretiminde eklenebilir.
Uygulama kanıtı yokken bu rehberin checkbox'larını geçmiş zamanla doldurma.

- Kırmızı test: ilgili U paketinde kal, nedenini düzelt ve değişiklikten etkilenen kontrolleri tekrar çalıştır.
- Eksik asset/klip: ilgili üretim işini tamamla; statik pozu klip kabulü olarak işaretleme.
- Sıcak döngü tahsisi/taşma: ilgili sahne kapasitesini ve yaşam süresini düzelt; doğrulama kapısını gevşetme.
- Kritik olay kaybı: commit/kabulü durdur; sahne başlatma doğrulaması veya açık typed error ile düzelt.
- İptal/restart hatası: yalnız normal akışı geçerli sayma; hata yaşam döngüsü testini pakete ekle.
- Kullanıcı dosyası değişikliği: kullanıcıya ait diff'i restore/stage etme; yalnız görev dosyalarının commit edildiğini doğrula.

Bu rehberin ilk oluşturulduğu turn'ün teslimi belgelerdi; sonraki uygulama kayıtları ayrı progress dosyasındadır.
Güncel eksik/örtüşmeyen davranışların uygulamasında 13 serisindeki R00–R18 kapıları kullanılır.
