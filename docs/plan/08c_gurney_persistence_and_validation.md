# Kayıt, Sunum, Test ve Teslim Kapıları

## Uygulama durumu

P2 bileşik sedye geometrisi tamamlandı. Yatak, şasi, dört teker ve saklanma boşluğu yerel AABB profilleri olarak üretiliyor; dünya dönüşümü `Vec3`, `Quat`, `Mat4` ve `AABB3` üzerinden hesaplanıyor. İtme, çekme ve savurma hareketleri süpürülmüş muhafazakâr ayak iziyle duvar, kapı ve prop yüzeylerine karşı çözülüyor; kendi yüzeyi hariç tutuluyor. Engelli dönüş atomik olarak geri alınıyor, oda geçişi prop oda kimliğini yeniliyor ve saklanma konumu bileşik alt hacimden türetiliyor. Geometri oranları `fps_interactions.cfg` içinden yüklenip aralık ve ilişkisel kurallarla doğrulanıyor.

## Ayar ve varlık dosyaları

Yeni `@config://fps_survival.cfg`, `fps.energy.*`, `fps.gurney.*`, `fps.gurney_hide.*` ve `fps.acoustic.*` alanlarını içerir.
`fps_survival_tuning_defs.h` anahtarları ve sınırları, loader modülü required alanları ve ilişkisel doğrulamaları tanımlar.
Mevcut `fps_interactions.cfg` yatma geçişleri için otorite kalır; aynı parametre iki dosyada tutulmaz.
Varsayılan denge sayıları planın 08a/08b eklerindedir; C kaynak içine fallback olarak gömülmez.

İlişkisel şema denetimleri:

- `0 <= exhausted_enter < exhausted_exit <= low_threshold <= maximum`.
- `0 < minimum_walk_multiplier <= 1` ve tüm drain/recovery değerleri sonlu/negatif olmayan değerlerdir.
- `0 < pull_speed <= push_speed <= fast_push_speed <= maximum_speed`.
- `0 < impact_minimum_speed <= shove_speed <= maximum_speed`.
- Fren yavaşlaması yuvarlanma direncinden büyük olmalıdır.
- Tutma süresi, reach, ses kadansı, temas debounce ve sleep eşikleri pozitif olmalıdır.
- Collider/trigger/socket sayıları derleme zamanı kapasitelerini aşamaz; yüklenen profil boş veya ters AABB içeremez.
- Yatak yüksekliği, alt açıklık ve gizlenme kapsülü geometrik olarak uyumlu olmalıdır.

Ses manifestine tekerlek döngüsü, fren/metal sürtünme, sert çarpma, yatak kumaşı ve yorgun nefes varlıkları eklenir.
Varlıklar VFS/manifest üzerinden yüklenir; kısmi yükleme hataları ters sırada kaynak bırakır.
Tekerlek sesi hıza bağlı gain/pitch alır; hareketsizken döngü kapanır ve ses örneği her tick yeniden başlatılmaz.
Ses kaynağı sedye gövdesine bağlanır; kaynak silindiğinde veya duraklatıldığında ses yaşam döngüsü kapatılır.
Ses şiddeti ve ekran efektleri erişilebilirlik seçeneklerine uyar; AI işitme yarıçapı ses cihazı gain'ine bağlanmaz.

## HUD, animasyon ve yerelleştirme

Enerji çubuğu sağlık/zırh grubunun altında ayrı bir satırdır; sağlık veya zırhın yerine geçmez.
`fps_hud_layout` yeni `energy_bar_rect` alanını responsive güvenli bölgeden hesaplar.
`fps_ui_energy`, anlık gerçek değeri ve durum etiketini snapshot üzerinden çizer.
Renkler normal/sınırlı/tükenmiş/dinleniyor durumlarını belirtir; renk tek geri bildirim değildir.
Kritik enerji göstergesi minimap ve düşman çubuklarından önce widget kapasitesini ayırır.
Termal dürbün HUD erken dönüşü de enerji durumunu göstermelidir; mevcut `build_optics` dönüş noktası güncellenir.
Software HUD yolu aynı enerji değerini kullanır.
Kaynak değerindeki düşüş anında görünür; yalnızca dolum animasyonu sunumda yumuşatılabilir.

TR/EN kataloglarına ortak anahtarlar eklenir:

- `fps.energy.label`, `fps.energy.low`, `fps.energy.exhausted`, `fps.energy.resting`.
- `fps.gurney.grab_hold`, `fps.gurney.lie_tap`, `fps.gurney.hide`, `fps.gurney.release`, `fps.gurney.shove`.
- `fps.gurney.blocked`, `fps.gurney.occupied`, `fps.gurney.exit_blocked`, `fps.gurney.energy_required`.

İpuçları fiziksel E/Shift/fare metnini sabitlemez; action map'ten güncel tuş gösterimini alır.
El tutamağa IK ile yaklaşır, tutarken silah iner, bırakınca mevcut silah durumuna güvenli döner.
Tekerlek dönmesi ve gövde eğimi gerçek poz/hızdan türetilir; görsel animasyon collider'ı bağımsız taşımamalıdır.
Nefes, hafif sway ve tutuş yükü enerjiye tepki verebilir; zorunlu ekran kararması veya mouse yavaşlaması eklenmez.
İki runtime snapshotı arasında yalnızca poz/Quat/görsel değerler interpolate edilir; enerji veya fizik ikinci kez simüle edilmez.

## Native runtime ve editör

P0'da `ViewportPlaySession`, Host ABI ve harici oyun başlatma yolları izlenir.
Editör Play'de native `FpsGame` enerji/sedye durumunun sahibi olmalıdır.
`FpsSimulationHandler` gibi C# fallback kodlarında ikinci bir enerji veya sedye fizik otoritesi kurulmaz.
Fallback hâlâ oyuncuya açık bir yolsa native runtime'a yönlendirilmesi veya aynı native durum snapshotını tüketmesi P7 teslim şartıdır.
Editör inspector'ına movable, mass/profile, brake, hide volume ve socket alanları sahne şema kurallarıyla eklenir.
Play sırasında sahne dosyası otomatik değiştirilmez; runtime pozu ile editör başlangıç pozu ayrılır.
Play/Stop sonrası editör nesneleri, sedye pozu ve occupant bayrakları başlangıca döner.

## Kayıt v5 ve eski kayıt uyumluluğu

Mevcut sürüm 4 payload, `FpsMonster` gibi raw çalışma zamanı alanları içerir; bunları büyütmek offsetleri değiştirebilir.
P0'da sürüm-4 düzeni ve gerçek bir örnek dosya uyumluluk fixture'ı olarak dondurulur.
Yeni AI awareness/enerji alanları raw `FpsMonster` veya eski payload içine eklenmez.
`fps_save_slots_defs.h` sürüm-4 okuyucu tipleri korunur; sürüm-5 ayrı açık alanlı disk POD kayıtları kullanır.
Yeni kayıtta pointer, allocator, engine handle adresi, geçici temas cache'i veya render state tutulmaz.

Sürüm 5'in ek kayıtları:

| Kayıt | Kalıcı alanlar |
| :--- | :--- |
| Enerji | current, recovery delay, exhausted latch |
| Sedye | persistent ID, position, quaternion, linear/angular velocity, brake, health, tipped durumu |
| Oyuncu etkileşimi | Free/Lying/Hidden modu ve hedef persistent ID |
| Algı | Son araştırma noktası, kalan bellek ve bilinen saklanma hedefi; disk tipiyle |
| Genel başlık | Şema, kayıt boyları/adetleri, scene kimliği ve bütünlük bilgisi |

Reader yazılan sürüme göre decoder seçer; v4→v5 göçünde enerji tam, sedyeler sahne pozu/frenli ve occupancy boş başlar.
V4 meta, silahlar, canavarlar, kapılar, lambalar ve build wall alanları kayıpsız korunur.
Sürüm-5 restore önce geçici POD state'te doğrulanır; hata olursa canlı oyun yarım yüklenmiş halde bırakılmaz.
Sedye kimlikleri yeni sahne nesillerine yeniden bağlanır; eksik/değişmiş prop için kontrollü fallback uygulanır.
Geçerli ve boş Lying/Hidden socket restore edilebilir; değilse son güvenli poz veya sahne spawn'ı seçilir.
Grabbed/Entering/Exiting/Tipping gibi geçici durumlar güvenli kararlı duruma normalize edilir; giriş tuşu basılı restore edilmez.
Kayıttan fren açma, savurma maliyeti veya çarpma hasarı yeniden tetiklenmez.
SHA-256, atomik yazma ve `.bak` kurtarması iki sürüm için de korunur.
Checkpoint kaydı da enerji ve sedye durumlarını aynı DTO dönüştürücüsüyle taşır; ayrı bir kalıcı veri kopyası oluşturulmaz.
Kaydetme/yükleme dinlenme gecikmesini veya enerji maliyetini sıfırlayarak avantaj sağlamamalıdır.

## Replay ve deterministik davranış

Yeni semantic komutlar GrabStart, GrabRelease, Shove, HideEnter, HideExit, RestEnter ve RestExit olarak sürümlenir.
Ham mouse/key durumunun yanında uzun basış kararının hangi tickte üretildiği replay sözleşmesine eklenir.
Environment hash yeni tuning, sedye collider profili ve action binding sürümünü kapsar.
Temas sırası, kaynak seçimi ve AI belirsizlik örnekleri persistent ID/tick tabanlı deterministiktir.
Yeni semantic sürüm uyumsuz eski replay'i açık hata ile reddeder; eski komutları sessizce başka eylem gibi yorumlamaz.
Pause/resume, odak kaybı ve bir render frame içinde çok fixed tick testi aynı sonuç hash'ini üretmelidir.

## Test matrisi

Her yeni üretim modülüne aynı alan dizininde `.c/.h` test çifti ve suite kaydı eklenir.
Ortak sedye/enerji fixture'ları `examples/fps/tests/fixtures/` altında tutulur.
Saf modüllerde heap kullanılmadığı doğrudan allocation sayacıyla doğrulanır; allocating loader/asset yollarında tam OOM sweep yapılır.

| Alan | Zorunlu doğrulamalar |
| :--- | :--- |
| Enerji | Clamp, NaN/sonsuz/negatif girişler, eşikler, hysteresis, tam/sıfır enerji, aynı eylemi iki kez ücretlendirmeme |
| Hareket | Duvara koşarken doğru maliyet, 30/60/120 sunum FPS'de eşdeğer fixed sonuç, sıfır enerjide güvenli yürüyüş |
| Girdi | E kısa/uzun ayrımı, uzun basıştan sonra yatmama, stale hedef, focus loss ve rebind |
| Fizik | Dönen OBB, hızlı savurma, ince duvar, dar kapı, oyuncuyu sıkıştırmama, oda sınırı ve kapı kapanması |
| Alt boşluk | Ayaklara çarpma, yatak üstüne nüfuz etmeme, kapsülün bütün gövdesi için clearance |
| Barikat | Yol varken dolaşma, yokken temas saldırısı, ağır profilin itmesi/devirmesi ve nav bütçesi |
| Çarpma | Aynı hedefe tek savurma başına tek etki, target generation, ağır/küçük profil ayrımı, skorun tek yazılması |
| Ses | Duvar zayıflatması, uzaktaki düşmanın uyanmaması, tek güçlü çarpma, kaynak kaybı, kuyruk dolması |
| Karanlık | Tek merminin hâlâ uyandırmaması; sedye sesiyle yalnızca sedye konumuna araştırma |
| Saklanma | Girişi gören/görmeyen iki canavarın farklı davranması; yan LOS ve oyuncunun bulunduğu yere otomatik gitmeme |
| Çıkış | İki soket dolu, canavar yaklaşması, yatak devrilmesi, hasar, ölüm, stale nesil ve scene unload |
| Dinlenme | Yalnızca Lying bonusu, hasarla kesilme, pause'da dolmama, altına saklanırken bed bonusu almama |
| Kayıt | Gerçek v4 fixture, v5 roundtrip, bozuk hash, truncate/adet taşması, eksik prop, `.bak`, atomic failure rollback |
| Sunum | HUD kapasitesi, termal/normal/software görünüm, TR/EN, 720p/1080p/ultrawide, ses kaynaklarının kapanması |
| Editör | Native Play/Stop, sahne yeniden yükleme, ikinci enerji otoritesinin oluşmaması ve paket eşitliği |

## Uçtan uca kabul senaryoları

1. Koşarak enerjiyi tüket; hızın eşik boyunca yumuşak azaldığını ve serbest yürüyüşün sürdüğünü doğrula.
2. Sedyeyi kapıya çek; küçük düşman geciksin, ağır düşman temasla engeli aşabilsin.
3. Sedyeyi koridora savur; çarpma sesi karanlıktaki düşmanı son ses noktasına yöneltsin, oyuncu başka yöne kaçabilsin.
4. Aynı düşmanı tek savurmayla uzun süre temas ettir; tek hasar/stagger dışında tekrar etki oluşmasın.
5. Bir düşman girişini görürken diğeri görmeden sedye altına gir; yalnızca tanık olan saklanma yerini bilsin.
6. Üstte dinlenip enerji doldur; yaklaşan düşman saldırabilsin, hasar bonusu kessin ve güvenli çıkış çalışsın.
7. Hareketli ve devrilmiş sedyelerle kaydet/yükle; eski sürüm-4 slotu da aç ve çevre geometrisini karşılaştır.
8. Aynı komut dizisini replay et; enerji, temaslar, ses hedefleri ve canavar durumları aynı ticklerde eşleşsin.

## Performans ve teslim

Aktif sedye sayısı sahne prop kapasitesiyle sınırlıdır; park edilmiş gövdeler sleep durumundadır.
Fizik alt adımları, temas kayıtları, ses olayları ve navigation sorguları doğrulanmış bütçelere sahiptir.
Kararlı döngüde sıfır heap tahsisi ve sıfır kaynak sızıntısı zorunludur.
Sabit donanımda önce/sonra `full_interactions` ve `heavy_combat` rotaları karşılaştırılır; p95 CPU frame süresi için başlangıç hedefi en çok yüzde 5 ek yüktür.
Ölçüm hedefi aşılırsa culling/sleep/olay birleştirme düzeltilir; test veya çarpışma doğruluğu gevşetilmez.
GPU kanıtları yeni snapshot varyantlarıyla tutma, düşük enerji, dinlenme, saklanma ve devrilmeyi kapsar.
Mevcut 26–28 duvar varyantları korunur; yeni varyantlar çakışmayan isimli sabitlerle eklenir.

Son kapılar: compliance auditor, `ninja -C build/ninja-debug`, tam CTest, sanitizer preset ve ilgili editör self-testleri.
MinGW sanitizer presetinin UBSan trap kapsamı raporda açıkça belirtilir; gerçek ASan çalıştırılmadan ASan sonucu iddia edilmez.
En az 3.600 fixed tick etkileşim/kovalama soak testi, kayıt döngüsü ve standalone açılış kontrolü tamamlanır.
Paketleme mevcut staging yoluyla doğrulanır; kullanıcının `data/user` kayıtları dağıtım yenilemesinde korunur.
Yeni modüller açık CMake listelerine ve test aggregatorlarına eklenir; proje belleği gerçek sonuçlarla güncellenir.
Tüm kapılar geçtikten sonra atomik Conventional Commit oluşturulur; her P aşaması ayrı doğrulanabilir teslimdir.
