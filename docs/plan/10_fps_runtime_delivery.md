# FPS Runtime Uygulama Kaydı

## Hedef ve kapsam

Tek oyunculu, yalnızca birinci şahıs kamera kullanan hastane korku FPS şablonu.
Hedef çözünürlük 1920x1080, hedef en az 60 FPS ve ölçülebilir kare süreleridir.
15–20 dakikalık görev akışı, animasyonlu karakterler ve kalıcı kontrol noktaları nihai kapsamın parçasıdır.
Bu belge tamamlanan altyapıyı ve henüz kabul edilmeyen işleri ayrı gösterir.
Çalışan bir geliştirme paketi, bütün nihai kapsamın tamamlandığı anlamına gelmez.

3 Kasım 2026 tarihli kullanıcı geri bildiriminin ayrıntılı uygulama planı [FPS çatışma, animasyon, etkileşim ve UI iyileştirmeleri](11_fps_feedback_interaction_polish.md) kapsamında [U00–U35 uygulama rehberi](12_fps_implementation_guide.md) bütünüyle tamamlanmış, test edilmiş ve paketlenmiştir.
Tüm iş paketleri U00'dan U35'e kadar doğrulanmış, 362 test suite ve 973 test vakası sıfır sızıntı ile geçmiş, bağımsız Windows x64 paketi (`build/fps-playable/HospitalFPS.exe`) üretilmiştir.

## Tamamlanan uygulamalar

### Yerel çalışma yolu

- `src/core/engine_app_scene.c`: FPS sahnesini tanır, oyun kayıt sistemini kurar ve FPS modülünü başlatır.
- `src/core/engine_app.c`: gerçek oyun güncellemesini, hata aktarımını, odak durumunu ve göreli fare yakalamayı yönetir.
- `src/core/engine_run_options.c`: kare/süre sınırını, çözünürlüğü, benchmark ve VFS telemetri seçeneklerini doğrular.
- `src/core/engine_bootstrap_mounts.c`: kaynak dizinlerini ve varlık manifestlerini bağlar; headless test yazılarını bellek katmanına ayırır.
- `data/configs/engine.cfg`: başlangıç sahnesi FPS şablonudur.
- Editör kurtarma sahnesi artık normal oyun başlangıcını sessizce geçersiz kılmaz.

### GPU çizimi ve sunum

- `src/renderer/backend_sdl_gpu/sdl_gpu_framebuffer.c`: platform sunucusundaki boş framebuffer yolunun yerine gerçek SDL_GPU sunumu sağlar.
- `src/game/fps_gpu_view.c`: dünya, ayrı derinlik tamponlu silah/kollar ve HUD geçişlerini yürütür.
- `src/game/fps_gpu_draw.c`: indeksli model çizimini, kamera matrislerini ve frustum elemesini yapar.
- `src/renderer/passes_3d/mesh_gpu.c`: sınırları ve indeksleri doğrulayarak GPU tamponlarını yükler.
- `src/renderer/passes_3d/mesh_pipeline.c`: VFS üzerinden shader yükler ve dünya/HUD pipeline'larını kurar.
- `src/renderer/rhi/rhi_uniforms.c`: uniform verisini komut listesine sahip olunan kopya olarak yazar.
- `data/shaders/fps_mesh.*.glsl`: gerçek üçgen geometrisini temel yüzey aydınlatmasıyla çizer.
- `data/shaders/fps_hud.*.glsl`: HUD dokusunu alfa ile birleştirir.
- `data/shaders/spirv`: derleyici bulunmayan kurulumlar için önceden derlenmiş shader dosyalarıdır.
- SDL'nin koordinat dönüşümüne eklenen fazladan Y çevirme kaldırılmıştır.
- `fps_gpu_frame.c`: pencereli çizim ve offscreen doğrulama için aynı geçiş kayıt işlevlerini kullanır.
- `rhi_readback.c`, `sdl_gpu_readback.c` ve `mock_rhi_texture_io.c`: kapasite/handle kontrolleri ve fence beklemesiyle doku verisini CPU'ya alır.
- `fps_gpu_snapshot.c` ve `debug/frame_snapshot.c`: gizli pencerede GPU görüntüsü üretip VFS üzerinden BMP kaydeder.
- `--snapshot @user://image.bmp --variant 1 --width 1280 --height 720` normal sahne döngüsünü açmadan görüntü alır.
- Snapshot modu ses çıkışını kapatır; benchmark penceresi kullanıcı girdisi odağını almaz.
- VSync seçimi gerçek swapchain sunum moduna iletilir.
- Bu yol henüz PBR, gölge haritası veya FXAA içermez.

### GPU kaynak güvenliği

- Retirement kuyruğu, frame slotlarına ait fence'leri ikinci kez serbest bırakmaz.
- Slot fence'i bırakılmadan önce ilgili emekli kaynaklar kontrol edilir.
- Kapatma sırasında GPU beklenir, emekli kaynaklar boşaltılır ve frame slotları temizlenir.
- `sdl_gpu_upload_ops.c`: stale handle, taşma, doku sınırı ve pitch doğrulamasını ayrı tutar.
- Upload ring büyük yeniden boyutlandırmaları karşılar; geçici transfer tamponlarının hata yolları kapanır.
- Shader cache, kullanılan geçici bytecode işaretçisini saklamaz.

### Oyun davranışı

- `src/game/fps_combat.c`: kamera ışınıyla en yakın isabeti seçer ve duvar arkasına ateşi engeller.
- Backstab, oyuncunun hedefe göre konumuna ve hedefin yönüne bağlıdır.
- `src/game/fps_monster_world.c`: görüş hattını ve dünya çarpışmasını AI güncellemesine bağlar.
- `src/game/fps_hospital_geometry.c`: çizim, çarpışma ve ışın testleri için ortak oda katılarını üretir.
- Her oda bütün kapıları dikkate alır; yalnızca aynı indisli kapıyı inceleyen eski varsayım kaldırılmıştır.
- Sekiz tanımlı kapıya karşılık on iki eleman ayıran eski kapı sayısı düzeltilmiştir.
- `src/game/fps_level_settings.c`: oda merkezlerini, düşman sayılarını ve kapıları dış yapılandırmadan okur.
- Yapılandırma doğrulaması oda örtüşmesini, kopuk bağlantıları, hatalı kapı uçlarını ve dünya sınırı ihlallerini reddeder.
- `data/configs/fps_level.cfg`: sekiz odalı, gerçekten geçilebilir bir hastane bağlantı grafiği tanımlar.
- Dış odalar temizlenince son karantina kapısı açılır.
- Aynı silah yuvasını tekrar seçmek reload veya ateş bekleme süresini sıfırlamaz.
- Glock tıklama kenarıyla, otomatik silahlar basılı tutulan ateş girdisiyle çalışır.
- Duraklama ve sonuç ekranları oyun girdisini engeller; zaferden sonra yeniden başlatma mümkündür.
- Üçüncü şahıs geçişi FPS oyun yolundan kaldırılmıştır.
- `src/game/fps_game_interpolation.c`: sabit simülasyon adımları arasındaki oyuncu ve düşman konumlarını yalnızca çizim kopyasında yumuşatır.
- Yaw geçişi açı sarımını dikkate alır; çizim simülasyon durumunu değiştirmez.
- Kamera sallanması, geri tepme ve reload pozu simülasyon zamanı üzerinden türetilir; parametreleri dışarıdadır.

### Modeller ve aktarım

- `src/assets/mesh_obj_loader.c`: ön taramayla gerçek kapasiteyi ayırır; 4096 vertex/12288 indeks sınırında sessiz kesme yapmaz.
- Negatif OBJ indisleri, çokgen fan üçgenlemesi ve bilimsel gösterimli konumlar desteklenir.
- Taşan/geçersiz indisler, eksik konumlar ve sonlu olmayan değerler reddedilir.
- `src/assets/loader_mesh_3d.c`: hizalanmamış başlık, dosya boyutu, indeks ve submesh aralığı kontrolleri içerir.
- Normalizasyon sonrasında mesh ve submesh sınırları yeniden hesaplanır.
- `data/manifests/fps_assets.manifest`: GPU modellerinin mantıksal varlık kimliklerini ve VFS adreslerini içerir.
- `src/game/fps_gpu_mesh_assets.c`: manifest ve AssetRegistry tanıtıcıları üzerinden modelleri alır ve simetrik bırakır.
- Kollar ve hastane eşyaları ortak kamera/fiziksel ölçeklerini korur; bağımsız otomatik normalizasyondan geçirilmez.
- `scripts/prepare_fps_weapons.py` ve `fps_weapons_import.json`: AK-47, P90, Glock ve bıçağı bütün tanımlı bileşenleriyle tekrar çıkarır.
- Eski rig'lerde Blender 5.2 ile farklı sonuç görüldüğü için teslim edilen silah/kol geometrileri Blender 2.79 ile hazırlanmıştır.
- `scripts/prepare_fps_arms.py`: kaynak armature kontrol noktalarından kamera uzayında bir kavrama pozu üretir.
- `data/manifests/fps_arms_import.json`: kol pozu, koordinat tabanı ve ölçek profilidir.
- Beş silah için ayrı kavrama pozları kullanılır; bıçak pozunda destek kolu aşağı alınır.
- Namlu yönleri ve kamera ölçekleri gerçek GPU görüntüleri üzerinden düzeltilmiştir.
- `scripts/prepare_hospital_assets.py`: Blender 2.79 ile eski hastane kaynağından seçili mesh'leri güvenli olarak çıkarır.
- `data/manifests/fps_hospital_import.json`: sedye ve otomat nesnelerinin kimliklerini ve fiziksel ölçeklerini belirtir.
- Hastane kaynağı masaüstündeki dosya ve ZIP içinde aynı SHA-256 değerine sahiptir; özgün dosyalar değiştirilmemiştir.
- `src/game/fps_hospital_props.c`: mobilyaların dünya dönüşümünü ve çarpışma sınırlarını ortak hesaplar.
- Kaynak hash'leri, değişiklikler ve araç sürümleri provenance JSON dosyalarındadır.
- Kaynak lisans bildirimleri `data/licenses` altındadır; hastane arşivindeki fan-art/ticari kullanım sınırlaması korunur.
- Kollar şu anda silaha göre seçilen statik kavrama mesh'leridir; runtime skeletal skinning henüz uygulanmamıştır.

### Editör ve dağıtım

- `editor/Views/NativeFpsViewport.cs`: FPS Game sekmesinde aynı C17/GPU çalıştırıcısını ayrı süreç olarak barındırır.
- `ViewportPlaySession.cs`: oynatma için sahne kopyası alır; kaynak sahne yolunu ve dirty durumunu korur.
- `NativeRuntimePaths.cs`: motor kökünü ve güncel yerel çalıştırıcıyı bulur.
- `NativeViewportService.cs`: pencere bağlama ve boyutlandırma hatalarını kontrol eder.
- `BlenderImportService.cs`: ayrı glTF çıktısı, benzersiz çalışma dizini, otomatik betik kapatma, süre sınırı ve çıktı doğrulaması kullanır.
- Başarısız Blender işlemi eski bir glTF dosyasını başarılı aktarım gibi kabul etmez.
- `BuildService.cs`: Windows paketi için Release derlemesini kullanır ve gerçek VFS varlık ağacını kopyalar.
- Kullanıcı raporları ve editör kurtarma sahnesi pakete alınmaz; boş yazılabilir `data/user` dizini oluşturulur.
- `EditorPackagingTests.cs`: üretilen paketi kendi dizininden başlatıp shader/model bağımlılıklarını doğrular.

## Doğrulama ve performans yöntemi

- `ninja -C build/ninja-debug` ve tam CTest çalışması zorunludur.
- Yapısal denetim sıfır ihlal vermelidir.
- Yeni modüllerin eşleşen testleri sınır/hata durumlarını ve uygun yerlerde OOM geri alımını kapsar.
- OBJ testi 15000 indeksli bir modeli kesmeden yükler.
- Binary mesh testi hizalanmamış giriş, bozuk indis, NaN, submesh taşması ve OOM temizliğini kapsar.
- Kapı testleri açık/kapalı geçişi, mobilya testleri ortak çarpışma dönüşümünü doğrular.
- `ninja-asan-ubsan` bu Windows MinGW kurulumunda UBSan trap uygular; tam AddressSanitizer kanıtı olarak kullanılmaz.
- Editör kontrolleri: `--self-test`, `--self-test-native-fps`, `--self-test-blender`, `--self-test-package`.
- `scripts/measure_performance.ps1`: gerçek pencereli GPU çiziminde ham kare aralıklarını CSV olarak toplar.
- Ortalama, p50, p95, p99, en kötü kare ve 50 ms üzeri kare sayısı örneklerden hesaplanır.
- GPU timestamp, draw-call ve OS-heap ölçümü eklenmeden bunlar raporda `null` kalır.
- Ön ölçüm: 1080p, 10 saniye ısınma, üç ayrı 60 saniye; ortalama 139.48/140.62/141.47 FPS.
- Ön ölçüm p99: 13.85/12.99/11.83 ms; üçünde de 50 ms üzeri kare sıfırdır.
- Tam modeller ve mobilyalarla tekrar: 143.17/143.38/143.32 FPS; p99 8.27/7.84/7.98 ms; 50 ms üzeri kare sıfır.
- İkinci ölçüm kaydı: `docs/validation/fps_gpu_1080p_2026-11-03.json`; ölçüm sırasında çalışma ağacı değişiklikleri henüz commit edilmemiştir.
- Bu ölçüm başlangıç odasında dönüş senaryosudur; bütün bölümün performans kabulü değildir.
- `scripts/validate_fps_visuals.ps1`: beş silahı üç çözünürlükte gizli GPU yolunda üretir; BMP boyutunu, başlığını ve varyant ayrımını doğrular.
- 640x360, 1280x720 ve 1920x1080 için 15 GPU görüntüsü başarıyla oluşturulmuştur; bu test sanatsal doğruluğun tamamını otomatik kanıtlamaz.

### Arayüz, dil ve doğma güvenliği

- `fps_hud_texts`: 25 kullanıcı metnini EN/TR kataloglarından alır; dil nesli değişmedikçe tekrar arama veya tahsis yapmaz.
- `dungeon_font_unicode`: Ç/Ğ/İ/ı/Ö/Ş/Ü glifleri, UTF-8 kod noktası genişliği ve taşmaya dayanıklı kırpma sağlar.
- `fps_game_events`: F10 ile oyun sırasında veya duraklatılmışken dil değiştirir; CLI `--locale` başlangıç dilini seçer.
- `fps_renderer.cfg` içindeki `fps.hud.reference_height`, GPU arayüzünün mantıksal çözünürlüğünü doğrulanmış şemayla belirler.
- 1920x1080 için HUD 960x540 çizilir; her kare temizlenen/aktarılan piksel verisi %75 azalır ve metin okunabilirliği artar.
- GPU snapshot tam çözünürlük için ayrı, çarpım taşması denetlenen tampon ayırır; küçük HUD tamponuna büyük görüntü yazmaz.
- Duruş metni aynı renkli gösterge alanından ayrılmıştır; görünürlüğü piksel tabanlı regresyonla doğrulanır.
- `fps_game_spawn_monsters`: toplam kapasiteyi önceden denetler, oda içine sığan ızgara kurar ve her doğma noktasına çarpışma düzeltmesi uygular.
- Hareket, bakış ve çarpışma girişlerinde NaN/sonsuz değerler reddedilir; hata çıktısı oyuncuyu sıfır koordinatına taşımaz.
- 310 test paketi, 777 vaka, 593377 doğrulama Debug/Release/UBSan altında geçmiştir.
- Son arayüz sürümünde 25 gizli GPU görüntüsü EN/TR, beş silah, üç standart çözünürlük ve 641x361 satır hizalamasını kapsar.
- Önceki rapor bu HUD değişikliğinden önce alınmıştır; son sürüm için aşağıda ayrı bir tekrar ölçümü kaydedilmiştir.
### Sürekli yatay hareket çarpışması

- `src/game/fps_hospital_motion.c`: paylaşılan duvar, kapı ve mobilya AABB sınırlarını karakter yarıçapıyla genişletir; hareket parçasındaki en erken teması bulur.
- `src/math/ray3.c`: kesişim aralığı ve yüzey normalini ortak 3B yordamda hesaplar; ışın sorgusu ve hareket çözücüsü bunu paylaşır. Bir milyon birimlik eski ışın kesme sınırı kaldırılmıştır.
- Temas normalindeki kalan hareket sıfırlanır; serbest eksen korunur ve köşeler sınırlı sayıda kayma adımıyla çözülür.
- Oyuncu ve düşman güncellemeleri önceki/hedef konumlarını aynı çözücüye geçirir; yalnızca son noktayı düzeltme yaklaşımının duvar atlama hatası giderilir.
- Sabit boyutlu yığın verisi kullanılır; kare başına heap tahsisi yapılmaz. Başlangıçta iç içe geçen nesneler mevcut ayırma kuralıyla düzeltilir.
- Yüksek hız, köşe, paralel kayma, ters yön, açık/kapalı kapı, mobilya, NaN ve hata çıktısının korunması test edilir.
- Çözücü mevcut yatay ve korumacı AABB ayak izini korur; tam 3B kapsül, basamak, eğim ve tavan desteği olarak sunulmaz.
### Son sürüm kabul kaydı

- `514c585` sürümü, 1080p, 10 saniye ısınma ve üç ayrı 60 saniye: ortalama 143,15/143,52/143,47 FPS; p99 8,27/7,83/8,06 ms.
- En kötü kare 25,59 ms; 50 ms üzeri kare sayısı sıfırdır. Her karenin 16,67 ms altında kaldığı veya tüm bölümün doğrulandığı iddia edilmez.
- Ham sonuç: `docs/validation/fps_gpu_1080p_514c585_2026-11-03.json`; ölçüm sırasında yalnızca kullanıcıya ait kurtarma sahnesi çalışma ağacında değişikti.
- Final Release görüntü matrisi: Türkçe 15, İngilizce 10; tüm silahlar, 641x361 dahil. Paket ve editörün 12 self-test paketi ile yerel FPS yaşam döngüsü geçmiştir.

## Nihai kapsam için kalan teknik işler

1. `src/assets` altında offline cook formatı: UV, normal, tangent, material bölümleri, rig ve klip verisini sınırları doğrulanmış dosyalara aktar.
2. Masaüstündeki bütün silah/karakter kaynakları için eksik doku ve animasyon envanterini tamamla; kaynakta bulunmayan klipleri varmış gibi işaretleme.
3. `src/animation` ve GPU mesh pipeline'ında skinning, klip geçişi ve animasyon olaylarını bağla; her silahın ayrı tutuş/reload/ateş animasyonunu doğrula.
4. `mesh_pipeline` ve shader'larda material dokuları, PBR, gamma dönüşümü, gölgeler, el feneri ve aliasing çözümünü uygula.
5. Oda geometrisini sahne entity'leriyle bağla; editörde taşınan FPS nesneleri yerel çalışma sonucunu da değiştirmeli.
6. Tamamlanan sürekli yatay çarpışmayı 3B swept capsule ve adım/yamaç/tavan kurallarıyla genişlet; dikey hareket ve kapsül temas testlerini ekle.
7. AI için kapı ve mobilyaları dikkate alan yol bulma, spawn noktalarının birbirinden uzaklık denetimi, hedef kaybı ve saldırı durum geçişleri ekle.
8. 15–20 dakikalık görev sırasını, ipuçlarını, etkileşimleri, kazanma/yenilgi koşullarını ve geri dönüş yollarını bölüm verisinde tanımla.
9. Kalıcı checkpoint ve ayarları sürümlü VFS dosyalarıyla uygula; bozuk kayıt ve eski bölüm sürümünde güvenli geri dönüşü test et.
10. Tamamlanan EN/TR HUD ve Türkçe glif altyapısını yeni görev/etkileşim metinlerine uygula; bütün ekran durumlarının taşma kontrollerini genişlet.
11. Sesleri 3B kaynaklara, mesafe düşümüne ve duvar arkasında zayıflamaya bağla; reload/fire seslerini animasyon olaylarıyla eşleştir.
12. Kare başına heap tahsisini ve GPU sürelerini gerçekten ölç; zaman bütçelerini otomatik kabul kapısına bağla.
13. Tamamlanan GPU readback/offscreen yoluna referans görüntü karşılaştırmaları ve otomatik geometri/örtüşme kontrolleri ekle.
14. Tüm silahlar, dar pencere, DPI, minimize/restore, odak kaybı, uzun ateş/reload, bölüm bitirme ve uzun süre çalışma matrisini tamamla.
15. Bölüm rotası, çatışma, bütün düşmanlar ve düşük/orta/yüksek donanım için tekrarlanabilir performans kayıtları al.

## Çalıştırma

- Geliştirme: `build/ninja-debug/engine_app.exe`.
- Optimize sürüm: `build/ninja-release/engine_app.exe`.
- Doğrulanan Windows paketi: `build/fps-playable/HospitalFPS.exe`.
- Kontroller: WASD, fare, sol tık, R, 1–5, E, C, Z, Shift, Space, Escape ve F10 (EN/TR).
- Yeni başlatma: duraklama, yenilgi veya zafer durumunda R.
