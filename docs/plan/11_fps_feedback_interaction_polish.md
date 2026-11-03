# FPS Çatışma, Animasyon, Etkileşim ve Arayüz İyileştirme Planı

Tarih: 3 Kasım 2026. Durum: planlandı; uygulama ve özellik kabulü başlamadı.
Bu çalışma kullanıcının önce ayrıntılı plan talebidir; çalışma zamanı kodu bu adımda değişmez.
Önceki teslim kaydı: [10_fps_runtime_delivery.md](10_fps_runtime_delivery.md).
Adım adım dosya/işlem/test/commit sırası: [U00–U35 uygulama rehberi](12_fps_implementation_guide.md).

## 1. Beklenen oyun deneyimi

Oyuncu ateş ettiğinde namlu parlamasını, merminin izini, yüzeyde oluşan çukur görünümündeki isabeti ve isabet tepkisini görür; silah sesini duyar.
Her silahın geri tepmesi, dağılımı, toparlanması, tutuşu ve yeniden doldurma hareketi kendine özgüdür.
Hasar deneme hedefi ve oyuncuyu takip eden düzgün görünümlü NPC'ler bulunur; görünür hedeflerin canı okunur.
Bıçak doğal bir yakın dövüş tutuşuyla savrulur ve hasarı temas anında işler.
Kapı ve buzdolabı kapağı tutulup menteşeden açılır; sedyeye yatılıp güvenli biçimde kalkılır.
Yaklaşılan ve bakılan etkileşimli nesne için güncel tuş atamasını gösteren okunur bir ipucu çıkar.
Oyun HUD'ı, duraklatma ve sonuç ekranları yeni font, düzen, geçiş ve geri bildirimlerle yenilenir.

## 2. Depoda doğrulanan mevcut durum

| Alan | Kanıt | Sonuç |
| :--- | :--- | :--- |
| Ateş sesi | `fps_game_module_play_audio`, `audio_engine_play_2d`, `audio_mixer_play` | FPS çağrısı `out_voice = NULL` geçiriyor; mixer bunu reddediyor, sonuç göz ardı ediliyor. |
| Ses dosyaları | `data/assets/audio/*.wav` başlık/örnek incelemesi | 15 dosya mevcut, 44.100 Hz mono; silah dosyalarının örnekleri sıfır değil. Çıkış ayarı 48.000 Hz. |
| İsabet | `fps_combat.c`, `fps_combat.h` | Kamera ışını ve en yakın hedef var; temas normali, yüzey malzemesi ve kalıcı iz kaydı yok. |
| Saçma | `fps_weapon.c` | Pompalı hasarı tek hedefe `pellet_damage * pellet_count` olarak veriliyor; ayrı saçma ışınları yok. |
| Geri tepme | `fps_weapon.c`, `fps_gpu_draw.c` | Silah başına farklı artış var; tek `recoil_kick` ve ortak toparlanma görsel silah dönüşünü sürüyor. |
| Can barı | `fps_view_hud.c`, `fps_gpu_frame.c` | Yazılım yolu işlevi var; GPU HUD hazırlığında NPC can barı çağrısı yok. GPU hit marker girdisi de sürekli `false`. |
| NPC modeli | `fps_gpu_draw.c`, `fps_assets.manifest` | Üç düşman türü aynı zombie mesh'ini farklı ölçeklerle çiziyor; FPS shader'ı yalnızca konum/tint kullanıyor. |
| NPC kaynağı | `monster_zombie.obj` | Teslim mesh'i 470 vertex/417 yüz; ham koordinatlar dünya merkezinden uzakta. Yükleyicide normalizasyon var. |
| Kollar ve reload | `fps_gpu_draw.c`, silah import profilleri | Statik kavrama mesh'leri; reload sırasında ortak roll uygulanıyor. Ayrı hareket eden şarjör ve iskelet oynatıcısı bağlı değil. |
| Kapı | `fps_hospital.c`, `fps_hospital_geometry.c` | Açma işlemi boolean değiştiriyor; açık kapı katı listesinden çıkıyor. Menteşe/hareket/el teması yok. |
| Etkileşim | `fps_game_events.c` | E girdisi yalnızca yatay mesafeye göre en yakın kapıyı seçiyor; bakış ve görüş engeli sınaması yok. |
| Mobilya | `fps_hospital_import.json`, `fps_assets.manifest` | Sedye ve otomat aktarılıyor; buzdolabı ve bağımsız kapak tanımlanmamış. |
| UI | `fps_view_hud.c`, `fps_gpu_frame.c`, `fps_renderer.cfg` | Bitmap dungeon fontu CPU'da 540 referans yüksekliğinde çizilip GPU'ya taşınıyor; yerleşim sabit ofsetlere bağlı. |
| Animasyon altyapısı | `loader_animation_clip_defs.h` | Mevcut klip formatı atlas karelerine ait; skeletal klip olarak kullanılamaz. `src/animation` henüz yok. |

NPC bozukluğunun kesin nedeni görüntü/rig karşılaştırmasıyla saptanacak; düşük poligon sayısı ve ham koordinatlar tek başına kesin neden sayılmaz.
Önceki 1080p performans raporu başlangıç odasındaki dönüş testidir; yeni efektlerin ve tam rotanın kabul kanıtı değildir.

## 3. Ayrıntılı teknik belgeler

1. [Çatışma, mermi efektleri, ses ve geri tepme](11a_fps_combat_feedback.md).
2. [Varlık aktarımı, animasyon, NPC, kapı, buzdolabı ve sedye](11b_fps_animation_interactions.md).
3. [Font, UI, erişilebilirlik ve ölçekleme](11c_fps_ui_typography.md).
4. [Testler, performans, paketleme ve kabul matrisi](11d_fps_validation_delivery.md).

## 4. Kapsam kararları ve varsayımlar

- “Sekme hassasiyeti” silah geri tepmesi ve atış dağılımı olarak ele alınır; açı, yatay sapma ve toparlanma ayrı ayarlanır.
- Ateşli silahların hasarı hitscan kalır; görünür tracer/sprite aynı isabet sonucunu sunar. Görsel iz ikinci kez hasar vermez.
- Yüzeydeki oyuk görünümü malzemeye bağlı normal/height tabanlı iz ve kırık kenar detaylarıyla sağlanır; ayrıntısı 11a'dadır.
- Gerçek duvar topolojisi kesimi ve duvar delerek hedef vurma farklı mekaniklerdir; bu teslimin varsayılan isabet davranışı mevcut örtü korumasını sürdürür.
- Hasar denemesi için sabit, sıfırlanabilir hedef; takip testi için normal saldırgan NPC kullanılır.
- Sedye etkileşimi yatma/bakma/kalkmadır; otomatik iyileşme veya checkpoint etkisi ayrıca tanımlanmadıkça eklenmez.
- UI kapsamı yerel FPS oyunu ve editörün aynı yerel Game görünümüdür; WPF editörünün bütün araç panelleri ayrı bir tasarım çalışmasıdır.
- Kaynakta olmayan el, bıçak, reload ve NPC klipleri hazırlanacak; statik mesh'in yerini değiştirmek tamamlanmış karakter animasyonu sayılmaz.

## 5. Ortak mimari ve veri akışı

```mermaid
flowchart TD
    A[Action girdisi ve doğrulanmış config] --> B[Sabit adım oyun simülasyonu]
    B --> C[Silah ve etkileşim durum makineleri]
    C --> D[Ortak 3B dünya sorgusu ve hasar]
    C --> E[Animasyon zaman çizelgesi olayları]
    D --> F[Sıralı oyun olayları]
    E --> F
    F --> G[Ses tüketicisi]
    F --> H[Görsel efekt havuzları]
    B --> I[Salt okunur interpolasyon sunumu]
    I --> J[Dünya ve viewmodel GPU geçişleri]
    H --> J
    I --> K[GPU UI ve hedef can barları]
```

- `FpsGame` hasar, mühimmat, AI ve etkileşim durumunun tek sahibidir; renderer bu durumu değiştirmez.
- `FpsGameModule` oyun oturumunu, kaynak yaşam süresini ve sunum tüketicilerini bağlar; yeni davranışlar bu dosyaya yığılmaz.
- Mevcut uzun `fps_game_update` imzası `FpsGameInput` POD paketiyle sadeleştirilir; yeni mekanikler gevşek parametre listesine eklenmez.
- Olay kaydı: oturum nesli, sabit adım, sıra, olay türü, kaynak/hedef handle'ı, silah ve gerekli 3B veri.
- Ses, VFX ve HUD ayrı tüketici konumları tutar; bir tüketicinin okuması diğerinin olaylarını silmez.
- Bir render karesinde birden çok simülasyon adımı varsa bütün olaylar işlenir; tekrar render aynı sesi/hasarı üretmez.
- Görsel havuzlar kopyalanan `previous_game/render_game` içine sahip olunan pointer olarak eklenmez; ayrı sunum bağlamında yaşar.
- Restart/scene unload oturum neslini artırır; eski hedef, şarjör ve yüzey handle'ları geçersizleşir.
- Kamera, yüzey normali, socket, ray ve nesne dönüşümleri `Vec3/Quat/Mat4/Ray3` üzerinden taşınır.
- SDL3 yalnızca backend'lerde kalır; GPU işleri RHI komutları, ses işleri AudioEngine arayüzü üzerinden yürür.

## 6. Uygulama sırası ve çıkış koşulları

| Aşama | İş ve bağımlılık | Çıkış koşulu |
| :--- | :--- | :--- |
| P0 | Mevcut sorunları yerel GPU'da kaydet; varlık/rig/font envanteri ve aynı makine baseline'ı çıkar. | Her şikâyet için tekrarlanabilir senaryo ve referans kayıt var. |
| P1 | Ses hatası, göz ardı edilen sonuçlar, oyun olayı sözleşmesi, config şemaları ve action girdisi. | Gerçek ateş sesi duyuluyor; MockAudio'da PCM ve tek olay doğrulanıyor. |
| P2 | Ortak ayrıntılı isabet, ayrı saçma ray'leri, hasar hedefi ve GPU can barı. | Duvar hedefi koruyor; tekli/saçmalı hasar sayısal olarak sınanabiliyor. |
| P3 | Doku/material yolu, yüzey izleri, namlu/tracer/spark ve silaha özgü recoil/spread. | Beş silahın beklenen atış geri bildirimi görünür; FPS'den bağımsız. |
| P4 | Cook formatı, socket'ler, iskelet oynatıcı ve GPU skinning; P0 varlık envanterine bağlı. | Bind pose, pivot ve klip olayları doğrulanmış; ortak dönüşüm zinciri çalışıyor. |
| P5 | NPC model/klip düzeltmeleri, bıçak tutuş/savurma ve silaha özgü reload. | El teması, ayrı şarjör ve hasar zamanlaması görüntüyle kabul ediliyor. |
| P6 | Ortak hedefleme/tooltip; menteşeli kapı ve el tutuşu, buzdolabı, sedye. | Etkileşimler animasyon ve çarpışmayla aynı zamanda çalışıyor; güvenli iptal/kalkış var. |
| P7 | Noto Sans font aktarımı, GPU HUD yerleşimi ve tüm oyun ekranlarının tasarımı. | EN/TR, küçük pencere ve DPI matrisinde taşma ve okunmaz yazı yok. |
| P8 | Tam rota/stres, bellek/sanitizer, görsel kayıt, editör/standalone/paket doğrulaması. | 11d'deki her kabul satırı kanıtla kapatılmış. |

Font atlası ve tasarım token'ları P0 sonrasında hazırlanabilir; son UI bağlama işi P2/P6 olay ve hedefleme sözleşmelerini kullanır.
İlk oynanabilir ara teslim P1–P3'tür; bütün talebin tamamlanması P8 kabulüne bağlıdır.
Süre tahmini P0 sonunda kaynak animasyonlarının durumu ve cook/skinning prototipinden sonra kalibre edilir.

### Kritik riskler ve azaltma yolu

- Kaynak animasyonları yetersizse P4/P5 uzar; P0 klip envanteri ve kısa tutuş/reload prototipi süre tahmininden önce tamamlanır.
- NPC bozukluğunu yalnız ölçek ayarıyla örtmek kalıcı çözüm değildir; kaynak–cook–GPU üçlü karşılaştırmasıyla neden izole edilir.
- Olay kuyruklarının büyümesi hasar/ses kaybettirebilir; kritik oyun olayları ve düşürülebilir kozmetik veriler ayrı bütçelenir.
- Saydam efektlerin overdraw maliyeti artabilir; batch, ekran alanı sınırı, uzaklık culling ve ölçülmüş kalite profilleri kullanılır.
- Dönen kapı collider'ı geçidi haksız kapatabilir; AABB broadphase ve gerçek kanat narrowphase'i birlikte sınanır.
- GPU font geçişi bazı menüleri eski yolda bırakabilir; P7 bütün ekran/dil matrisini tek teslim kapısı yapar.
- Düşen şarjör ve uzun sesler kaynakların ömrünü aşabilir; unload önce tüketicileri durdurur, sonra asset handle'larını bırakır.

## 7. Dosya ve sorumluluk sınırları

- `src/game`: FPS kuralları, silah/etkileşim/NPC sunum adaptörleri; önerilen küçük modüller ayrıntı belgelerinde listelenmiştir.
- `src/animation`, `src/assets`: genel iskelet/klip verisi ve doğrulanmış cook yükleme; eski sprite animasyon formatı korunur.
- `src/renderer/passes_3d`, `src/ui`: tekrar kullanılabilir skinned mesh, decal, efekt ve font/UI geçişleri.
- `src/input`, `src/audio`, `src/physics`: binding etiketi, ses dönüşümü/oynatımı ve ortak kinematik sorgular.
- `data/configs`: silah, efekt, etkileşim, UI ve kapasite ayarları; her alanın birimi/aralığı şemada tanımlanır.
- `data/manifests`, `data/locales`, `data/licenses`: mantıksal asset kimlikleri, EN/TR metinleri, kaynak/lisans kayıtları.
- `scripts`: tekrarlanabilir cook ve doğrulama; kaynak Blender dosyaları korunur.
- `tests`: her yeni `.c` için aynı domain/basename ile `.h/.c` test çifti ve bütünleşme senaryoları.
- `cmake`: domain, shader ve test dosyalarının açık kayıtları; her dosya 300 satırın altında tutulur.

## 8. Her aşamanın mühendislik kapısı

1. En fazla 240 satırı hedefleyen odaklı modüller; 300 satır sert sınır, sıfır kod yorumu ve sıfır sihirli literal.
2. Sayılar/config anahtarları uygun `_defs.h`/şema başlıklarında; oynanış değerleri doğrulanmış dış config'de.
3. Dosyalar VFS, varlıklar AssetRegistry, insan metinleri i18n üzerinden; EN/TR aynı anda güncellenir.
4. Allocator enjeksiyonu, kalıcı sınırlı havuzlar, FrameArena; sıcak döngüde OS heap tahsisi yok.
5. Handle nesil doğrulaması, çarpım/toplam taşması kontrolleri, ters sıralı kaynak geri alımı.
6. İşlev/sınır/hata enjeksiyonu/sıfır sızıntı testleri; ilgili gerçek GPU ve gerçek ses kabulü.
7. Compliance, Ninja ve CTest; proje belleği güncellemesi ve yalnızca bu işe ait dosyalarla atomik commit.

## 9. Bu plan adımının teslimi

Bu belge ve dört ayrıntı belgesi yeni işlerin kaydıdır; geçmiş tamamlanan işler yeniden tamamlanmış sayılmaz.
`10_fps_runtime_delivery.md` bu plana bağlanır; `PROJECT_MEMORY.md` planın durumunu kaydeder.
Kullanıcıya ait mevcut `data/scenes/editor_autosave.scene` değişikliği korunur ve plan commit'ine alınmaz.
