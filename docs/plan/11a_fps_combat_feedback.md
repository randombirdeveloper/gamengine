# FPS Çatışma Geri Bildirimi Teknik Planı

Üst plan: [11_fps_feedback_interaction_polish.md](11_fps_feedback_interaction_polish.md).
Durum: tasarım; modül adları önerilen uygulama sınırlarıdır.

## 1. Tek bir atışın sözleşmesi

1. Action girdisi, silah durumu, ateş aralığı ve mühimmat kontrol edilir; reddedilen atış görsel olay üretmez.
2. Kabul edilen atış benzersiz `ShotId` alır; mühimmat yalnızca burada azalır.
3. Nişan yönü oyuncu bakışı, o atışın recoil açısı ve deterministik dağılımdan hesaplanır.
4. Kamera ray'i hedef noktayı seçer; namlu socket'inden bu noktaya ikinci sorgu yakın örtüyü denetler.
5. Namlu önünde duvar varsa en erken yüzeye vurulur; kamera köşeden bakıyor diye namlu duvar içinden ateş etmez.
6. Dünya ve NPC sorguları aynı mesafe birimiyle karşılaştırılır; en yakın geçerli temas kazanır.
7. Hasar, atış sesi, namlu efekti, tracer ve yüzey tepkisi aynı kayıt üzerinden üretilir.
8. Sonraki atış için recoil/spread birikimi güncellenir; birinci ve seri atış sırası testle sabitlenir.

`FpsShotResult`: shot kimliği, silah, kabul durumu, namlu konumu, birim yön, menzil, temas listesi ve gerçek hasar sonuçları.
`FpsSurfaceHit`: hedef handle'ı/nesli, mesafe, dünya konumu, normal, yerel temas, material kimliği ve yüzey kimliği.
`FpsDamageEvent`: kaynak/hedef, shot/pellet kimliği, önceki/sonraki can, uygulanan hasar, öldürme ve backstab bilgisi.
API girdileri POD paketlerdir; diziler kapasite ve çıkış sayısıyla taşınır; kısmi taşmada hasar ikinci kez uygulanmaz.

## 2. Ayrıntılı dünya sorgusu

- `ray3_intersect_aabb_contact` mevcut normal/aralık hesabı için yeniden kullanılır.
- `fps_hospital_raycast` yalnızca mesafe döndürmek yerine ayrıntılı sonuç üreten ortak sorguya adapte edilir.
- Oda katıları sabit yüzey kimliği ve malzeme ile üretilir; dizi sırası kalıcı yüzey kimliği sayılmaz.
- Hareketli kapı/buzdolabı için ray yerel uzaya dönüştürülür; broadphase AABB sonrasında OBB/mesh dar sorgusu yapılır.
- NPC hasar gövdesi çizim/collision profiliyle aynı ölçek ve tabana dayanır; crawler için ayakta insan boyu kullanılmaz.
- Görsel detay gerektiren statik prop'ta temas üçgeni/normali bulunur; geniş AABB üstünde havada iz bırakılmaz.
- Normal dönüşümü nonuniform ölçek için inverse-transpose kullanır; sıfır ölçek, NaN, sonsuz yön reddedilir.
- Aynı kapının iki oda tarafından üretilmesi tek nesne isabeti olarak ele alınır; eşit mesafede sabit kimlik sırası kullanılır.
- Mevcut duvar/kapı/mobilya hareket sorguları aynı geometri sağlayıcısını tüketir.

## 3. Mermi izi, oyuk görünümü ve yüzey tepkisi

İlk teslimde duvarın üstünde yalnızca düz siyah bir nokta yerine koyu iç çukur, kırık kenar, normal ve height detayı olan material decal kullanılır.
Beton/sıva için parçacık ve düzensiz kırık çeper; metal için ezik ve kısa kıvılcım; ahşap için lifli çentik tanımlanır.
Grazing açıda decal'in gerilmesi sınırlandırılır; doku varyasyonu shot seed'inden deterministik seçilir.

- Temas normali üzerinden kararlı tangent/bitangent tabanı kurulur; normalle paralel yardımcı eksen kullanılmaz.
- Küçük doğrulanmış normal ofseti ve depth bias z-fighting'i önler.
- Yüzeyle hizalı quad/clip hacmi yalnızca alıcı yüzeye oturur; kenardan kapı boşluğuna taşan bölüm kırpılır.
- Dünya derinliği test edilir, decal depth yazmaz; arkadaki nesne üzerinde iz görünmez.
- Normal/height örneklemesiyle ışığa ve bakış açısına göre çukur okunur; kenar geometrisi yalnızca ilave kabartı sağlar.
- Bu yöntem görünür yüzeyi fiziksel olarak kesmez; gerçek topolojik oyuk istenirse alıcı mesh bölme/krater kapama ayrıca tasarlanmalıdır.
- Hareketli nesnede konum ve normal receiver-local saklanır; kapı açıldığında iz kapıyla birlikte döner.
- Silinen nesnenin nesil eşleşmesi kaybolursa decal emekliye ayrılır; yeni nesneye yanlış iz aktarılmaz.
- Opak olmayan/cam yüzey için ayrı malzeme politikası kullanılır; cam kırma bu isabet izi işinden ayrı tanımlanır.
- Aynı yüzeyde çok sık izler küme başına sınırlanır; en eski kozmetik iz deterministik geri dönüştürülür.
- Başlangıç önerisi: 512 aktif iz, 30 saniye görünürlük, son 2 saniyede fade; ölçümle config'den ayarlanır.

Önerilen modüller: `game/fps_impact_pool`, `renderer/passes_3d/decal_pass` ve gerekli küçük material/shader bağlama modülleri.
Kaynaklar: iz albedo/alpha, normal/height atlası, beton tozu ve metal kıvılcım sprite'ları; manifestte ayrı kimlikler.

### GPU geçiş sırası ve material bağımlılığı

1. Opak statik/skinned dünya: normal/UV/material içeren vertex layout, renk ve dünya derinliği yazımı.
2. Yüzey decal'i: dünya color/depth load, depth test açık, depth write kapalı; normal/height ile yüzey tepkisi.
3. Tracer/toz/kıvılcım: aynı dünya derinliği korunur; alpha öğeler uygun sırada, ışıklı tracer additive profille çizilir.
4. Viewmodel/kollar/eldeki şarjör: kamera ve silah FOV sözleşmesine göre kendi temiz derinliği, dünya rengi korunarak.
5. GPU glyph/UI: depth kapalı, anlaşılmış alpha politikasıyla son compositing.

Mevcut `fps_gpu_frame` her depth geçişini temizliyor; decal/efekt başlamadan dünya depth'i temizlenmeyecek şekilde load/store ayrılır.
Viewmodel için dünya depth'i artık gerekmiyorsa tampon yeniden kullanılabilir; ileride okuyan pass varsa ayrı depth kaynağı gerekir.
Renk uzayı ve alpha sözleşmesi texture import, shader ve blend state'te aynı olur; koyu kenar ve iki kez gamma uygulanması önlenir.
Shader kaynakları ve SPIR-V CMake/Ninja üzerinden birlikte üretilir; shader derleyicisi olmayan pakette eşleşen bytecode bulunur.

## 4. Merminin çıktığının görünmesi

- Her silaha namlu socket'i atanır; tracer el/kamera merkezinden başlamaz.
- Namlu parlaması birkaç atlas karesi oynatan billboard/çapraz quad'dır; silah başına boyut, süre, renk ve roll profili vardır.
- Tracer dünya uzayında başlangıç–isabet arasındaki kısa ömürlü ribbon/billboard segmentidir; isabetin arkasına uzamaz.
- Hız, parlak çekirdek, alpha kuyruğu ve segment uzunluğu config'den gelir; kısa menzilde görünürlük ayrıca ayarlanır.
- Tek Glock atışında da çıkış algılanır; tracer sıklığı kullanıcı isteğini görünmez bırakacak kadar seyreltilmez.
- Pompalıda görsel yoğunluk sınırlanır; ayrı saçma hasarı daha az sayıda temsilî tracer ile gösterilebilir.
- Bıçak tracer veya namlu parlaması üretmez; savurma ve yüzey teması geri bildirimi kullanır.
- Dünya efektleri dünya derinliğini kullanır; namlu parlamasının viewmodel'e yakın kısmı ayrı viewmodel derinliğiyle uyumlanır.
- Kamera–silah FOV farkı varsa iki projeksiyon arasında socket ekran konumu eşleştirilir; tracer ekranda namludan kopmaz.
- Duman/kıvılcım/tracer sabit kapasiteli havuzlardan gelir; bir efekt için bir heap tahsisi veya pipeline oluşturulmaz.
- Başlangıç kapasitesi önerisi: 128 tracer, 256 kısa ömürlü parçacık; taşmada düşük öncelikli kozmetik olay düşer ve sayılır.

## 5. Ses çıkışının onarılması

Kesin hata: `fps_game_module_play_audio` null voice çıkışı geçiriyor; `audio_mixer_play` null çıkışı reddediyor.
İlk düzeltme geçerli yerel `Handle` alıp sonucu denetlemektir; mixer sözleşmesini sessizce gevşetmek gerekmez.
Bir sesi sonradan durdurmak gerekiyorsa handle oturum sahibinde saklanır; tek seferlik sesler doğal tamamlanınca voice havuzundan çıkar.

1. Fire → oyun olayı → WAV acquire → voice oluşturma → mixer PCM → backend kuyruğu zincirine hata ve sayaç gözlemi ekle.
2. Eksik/bozuk zorunlu silah sesi yüklemesini typed error ile bildir; yüklenemediği halde başarılı başlatma sayma.
3. Mevcut 44.100 Hz mono klipleri seçili 48.000 Hz mixer zaman tabanına sahne yüklenirken dönüştür ve cache'le.
4. Mixer mevcut haliyle mono örnek okuyup stereo çıkış üretiyor; stereo kaynak desteği gerekirse kanal/frame sözleşmesini açıkça genişlet.
5. Süre, perde ve örnek sayısı testinde 44.100→48.000 dönüşümünü doğrula; yalnızca dosya başlığını değiştirme.
6. Oyuncunun kendi silahı 2B/merkezli yakın ses; NPC, kapı, kapak ve yüzey isabeti 3B emitter olur.
7. Listener pose her sabit adımda güncellenir; dünya sesleri mesafe düşümü ve sınırlı occlusion sorgusuyla sürülür.
8. AK/P90/Glock/pompalı için farklı ateş; dry-fire, şarjör çıkarma/takma, mekanizma, bıçak ve kapı sesleri ayrı olaylardır.
9. Ambiyans ve hızlı ateşte voice önceliği uygulanır; düşük öncelikli ortam sesi yeni silah sesini engellemez.
10. Pause, odak kaybı, restart ve unload politikaları açık olur; reload sesi iptalden sonra devam etmez.
11. Kapanışta klip belleği bırakılmadan onu kullanan voice'lar durdurulur; ambience handle'ı tek başına yeterli değildir.
12. MockAudio'da sıfırdan farklı PCM, gerçek aygıtta duyulur ses ve paket içindeki aynı davranış ayrı ayrı doğrulanır.

## 6. Silahların farklı sekmesi ve dağılımı

`FpsWeaponProfile`: hasar, kapasite, RPM/aralık, reload türü, pitch/yaw kick, recoil sınırı, toparlanma, spread tabanı/artışı/sınırı ve stance çarpanları.
Mevcut silahlar arasında fark oluşturan sabitler dış `fps_weapons.cfg` profillerine taşınır; hasar dengesi başlangıçta korunur.
Kamera recoil'i, viewmodel hareketi ve gerçek atış ray'i aynı durumdan türetilir; yalnızca mesh'i sallamak yeterli sayılmaz.
Recoil için zamana bağlı sönümlü yay veya analitik üstel toparlanma; spread için sınırlı birikim ve ayrı toparlanma kullanılır.
PRNG atış/silah/saçma kimliğinden deterministik beslenir; görsel efekt rastgeleliği hasar seed'ini tüketmez.

| Silah | Hedeflenen geri tepme hissi | Dağılım ve özel durum |
| :--- | :--- | :--- |
| AK-47 | Belirgin dikey tırmanış, orta yatay oynama, orta toparlanma | Uzun seride büyüyen koni; çömelirken daha kontrollü. |
| P90 | Atış başına düşük kick, hızlı seri nedeniyle birikim | AK'den farklı yatay desen ve üst sınır; hareketle dağılım artışı. |
| Glock | Her tıklamada kısa ve net darbe, hızlı dönüş | Tıklama kenarı; ateş aralığından hızlı girdiler ek mermi oluşturmaz. |
| Pompalı | Büyük tek darbe, daha uzun toparlanma | Her saçma ayrı ray; koni dağılımı ve pellet başına hasar. |
| Bıçak | Ateşli silah recoil'i yok | Savurma yayı, temas penceresi ve yakın menzil. |

Pompalı aynı hedefe isabet eden saçmaların toplam gerçek hasarını uygular; uzaktaki hedef tüm saçmalar vurmuş gibi hasar almaz.
Maksimum hasar/saçma sayısı taşma güvenliğiyle kontrol edilir; öldürme ve skor tek hedef ölümü için bir kez verilir.
Silah değişiminde her silahın recoil geçmişi politikası belirlenir; slot değiştirmek ateş cooldown'unu atlatamaz.

## 7. Hasar test NPC'si ve can barı bağlantısı

- Başlangıçta erişilebilir güvenli test alanına sabit hedef yerleştirilir; hareketli takip NPC'si ayrı test rolüdür.
- Sabit hedef hasar alır, canı sıfırlanabilir, tanımlı gecikmeyle tekrar doğar; bölüm temizliği/zafer sayacına girmez.
- Aynı `FpsDamageEvent` hedefin gerçek canını, kısa hasar sayısını, hit marker'ı ve tepki animasyonunu besler.
- Öneri `FpsTargetRole`: görev düşmanı, antrenman hedefi; rol davranışı tür/mesh kimliğinden ayrıdır.
- HUD can barı tüm görünür aktif düşmanlara bağlanır; yerleşim ve örtüşme kuralları 11c'dedir.
- Normal oyun ekranında geliştirici sayaçları gizlidir; antrenman alanında hasar/mesafe okumaları yerelleştirilmiş sunulur.

## 8. Modül ve config taslağı

| Önerilen birim | Sorumluluk |
| :--- | :--- |
| `game/fps_weapon_settings`, `game/fps_recoil` | Doğrulanmış profiller, recoil/spread hesapları. |
| `game/fps_shot`, `game/fps_surface_query` | Ateş kabulü, en yakın temas ve saçma sonucu. |
| `game/fps_feedback_events` | Sıralı olay kayıtları, çoklu tüketici ve oturum nesli. |
| `game/fps_impact_pool`, `game/fps_muzzle_effects` | Kozmetik iz ve kısa ömürlü efekt durumu. |
| `game/fps_audio_playback`, `audio/audio_clip_convert` | Kaynak/voice yaşam süresi, format dönüşümü. |
| `game/fps_training_target` | Hasar hedefi, reset ve görev sayacından ayrılma. |
| `renderer/passes_3d/decal_pass`, `tracer_pass` | RHI üzerinde batch çizimi. |

`fps_weapons.cfg`: silah kuralları; `fps_effects.cfg`: kapasiteler, süreler ve yüzey tepkileri.
`audio.cfg`: mixer/device; ses olay profili/manifest: clip kimliği, gain, bus, öncelik ve spatial bilgisi.
Eksik alan, geçersiz kapasite, negatif süre ve sonlu olmayan değerler başlatmada reddedilir.
Her modülün `.h/.c`, gerekirse `_defs.h` ve aynı adlı test çifti eklenir; nihai ayrım 240 satır sınırına göre yapılır.
