# Sedye, Saklanma ve Enerji Uygulama Planı

## Durum ve kapsam

Durum: Oynanabilir çekirdek ile P2 bileşik sedye geometrisi ve süpürülmüş çarpışma uygulandı; devrilme, ses varlığı, replay ve editör kabul kapıları sürüyor.
Amaç: Sedyeyi hareketli barikat, yanıltıcı ses kaynağı, çarpma aracı, saklanma noktası ve enerji yenileme alanı yapmak.
Kapsam, bu beş mekaniği ve HUD üzerinde görünen tek bir enerji kaynağını birlikte içerir.

Bağlayıcı ayrıntılar:

- [Enerji, girdiler ve güncelleme sırası](08a_energy_and_action_contracts.md)
- [Sedye fiziği, saklanma, ses ve canavarlar](08b_gurney_physics_and_perception.md)
- [Kayıt, sunum, test ve teslim kapıları](08c_gurney_persistence_and_validation.md)

## Kodda doğrulanan başlangıç noktası

| Alan | Mevcut durum | Yapılması gereken |
| :--- | :--- | :--- |
| Sedye etkileşimi | `fps_gurney_interaction` yaklaşma, yatma, kalkma, doluluk ve iki çıkış soketini yönetiyor | Hareket, saklanma ve dinlenme durumlarını bu sözleşmeye bağlamak |
| Oyuncu | `FpsPlayer` içinde enerji yok; `fps_player_update_movement` doğrudan koşu hızını seçiyor | Enerjiden üretilen hareket izinleri ve hız katsayısını uygulamak |
| Genel karakter | `src/gameplay/character_controller` içinde temel stamina hesabı var; FPS yolu bunu çağırmıyor | Kaynak matematiğini ortaklaştırmak, FPS hareketini ikinci bir kontrolcüyle çalıştırmamak |
| Çarpışma | `fps_hospital_motion` hareketi yatay çözüyor; geniş faz Y sınırlarını sonsuza uzatıyor | Sedyenin alt boşluğunu gerçekten ayırt eden kapsül/OBB sorguları eklemek |
| Prop geometrisi | Sedye prop olarak çiziliyor; mevcut tek hacim alt boşluğu temsil etmiyor | Yatak, şasi ve ayaklar için birleşik çarpışma profili oluşturmak |
| Algı | Karanlıkta üç seri atış, ses belirsizliği ve son konumu araştırma var | Silah sesinden bağımsız sedye sesleri ve saklanma tanıklığı eklemek |
| Güncelleme | Genel etkileşim adımı canavar güncellemesinden sonra çalışıyor | Sedye girdisi, hareket, ses ve algının aynı sabit adımda tutarlı olmasını sağlamak |
| Kayıt | Sürüm 4 payload içinde bazı çalışma zamanı yapıları doğrudan bulunuyor | Eski düzeni dondurup yeni enerji/sedye verilerini sürümlü POD kayıtlarına geçirmek |
| Editör | Native runtime ve ayrıca C# FPS simülasyon dosyaları bulunuyor | Oyuncuya açık Play yolunu doğrulamak; özelliklerin otoritesini native runtime üzerinde tutmak |

## Oyuncunun kullanacağı kontroller

Tuşlar varsayılan öneridir; tamamı mevcut bağlama ayarlarından değiştirilebilir.

| Durum ve girdi | Sonuç |
| :--- | :--- |
| Uygun sedyeye bakıp E'ye kısa basmak | Sedyeye yaklaşmak ve üstüne yatmak |
| Ayakta sedyeye bakıp E'yi 0,25 saniye tutmak | Tutamağı kavramak |
| Tutarken W/S ve A/D | Sedyeyi itmek/çekmek ve kontrollü yönlendirmek |
| Tutarken Shift | Enerji harcayarak hızlı itmek; geri çekme için hızlı mod yok |
| Tutarken sol fare | Enerji yeterliyse sedyeyi ileri savurmak ve bırakmak |
| E'yi bırakmak | Tutamağı bırakmak; düşük hızda tekerlek freni devreye girer |
| Çömelmişken veya sürünürken E'ye kısa basmak | Boşluk uygunsa sedyenin altına saklanmak |
| Yatarken veya saklanırken E'ye basmak | Güvenli çıkış istemek |
| Yatarken Space | Mevcut kalkış davranışı; zıplama maliyeti uygulanmaz |

Uzun basışın sonunda yatma eylemi tetiklenmez. Kısa basış bırakma anında karara bağlanır.
Etkileşim hedefi, basış başındaki kimliğiyle kilitlenir; bakış değişince başka sedyeye komut aktarılmaz.

## Tasarım kuralları

- Sedyeyi tutarken silah ateşi, ADS, doldurma, eşya fırlatma ve dürbün kullanımı engellenir.
- Üstünde yatmak enerji yeniler; can yenilemez ve oyuncuya dokunulmazlık vermez.
- Altında saklanmak görüşü azaltır; görülmüş bir oyuncunun izini sihirli biçimde silmez.
- Küçük canavarlar hızlı sedyeyle sendeletilir; ağır olanlar kısa süre yavaşlar.
- Güçlü canavarlar barikatı itebilir veya devirebilir; kapı sonsuza kadar kilitlenmez.
- Enerji biterken yürüyüş kademeli yavaşlar; oyuncu hiçbir zaman tamamen hareketsiz kalmaz.
- Duraklatma, odak kaybı ve menüler enerji veya fizik zamanını ilerletmez.
- Sedyeden çıkma ve tutamağı bırakma enerji gerektirmez.

## Aşamalar ve bağımlılıklar

| Aşama | İş | Bağımlılık | Çıkış ölçütü |
| :--- | :--- | :--- | :--- |
| P0 | Native Play yolu, sedye mesh ölçüleri, kayıt v4 örneği ve replay envanteri | Yok | Gerçek çalışma yolları ve uyumluluk örnekleri kaydedildi |
| P1 | Enerji kaynağı, ayarlar, girdi sınıflandırma ve eylem hakemliği | P0 | Koşma/zıplama maliyeti ve tükenme testleri geçiyor |
| P2 | Bileşik sedye geometrisi ve yükseklik duyarlı ortak sorgular | P0 | Sedye altı, yatak ve ayaklar ayrı çarpışıyor |
| P3 | Tutma, itme/çekme, savurma ve güvenli bırakma | P1, P2 | Duvar geçişi, oyuncuyu ezme ve hız patlaması yok |
| P4 | Dinamik barikat, kapı temasları ve canavar çarpma tepkileri | P3 | Geçiş, saldırı, itme ve devrilme senaryoları geçiyor |
| P5 | Çevresel sesler, yaklaşık araştırma ve saklanma tanıklığı | P2, P4 | Ses sedyeye yöneltiyor; oyuncuya otomatik takip yok |
| P6 | Altına saklanma, güvenli çıkış ve üstünde enerji yenileme | P1, P2, P5 | Görüş/ses/çıkış kuralları birlikte çalışıyor |
| P7 | HUD, animasyon, ses varlıkları, yerelleştirme ve editör bağlantıları | P3, P6 | Native Play ve paket aynı davranışı gösteriyor |
| P8 | Kayıt v5, v4 göçü, checkpoint ve deterministik replay | P1–P7 | Eski kayıtlar açılıyor; enerji ve sedye durumu geri geliyor |
| P9 | Tam test, GPU kanıtları, performans ve paketleme | P8 | Teslim kapılarının tamamı geçiyor |

## Uygulama sınırları

Üretim kodu `examples/fps/src/game/` içinde alanına göre ayrılır; ortak kaynak matematiği `src/gameplay/` altında bulunur.
Her yeni `.c` dosyasının aynı isimli `.h` dosyası ve aynalı test modülü olur.
240 satıra yaklaşan mevcut modüller büyütülmeden ayrılır; hiçbir dosya 300 satırı geçmez.
Yeni çalışma zamanı modülleri frame başına OS heap tahsisi yapmaz; kapasite başlangıçta doğrulanır.
Tüm sınırlar `Vec3`, `Quat`, `Mat4`, `AABB3`, `Ray3` ve engine RHI sözleşmelerini kullanır.
Değerler doğrulanmış VFS ayarlarından, sesler manifestten, kullanıcı metinleri TR/EN kataloglarından gelir.

## Tamamlanma tanımı

Beş sedye mekaniği, enerji çubuğu, tükenme yavaşlaması ve sedyede dolma aynı oynanış oturumunda çalışmalıdır.
Bir sedyeyi koridora savurup canavarı yanıltmak, başka bir sedyenin altına saklanmak ve güvenli olduğunda üstünde dinlenmek uçtan uca gösterilmelidir.
Kodda kalan eski hareket/algı yolu bu davranışları geçersiz kılamaz.
Kayıt, replay, yeniden başlatma, ölüm, menü ve editör Play/Stop geçişleri aynı doğrulamaya dahildir.
Başlangıç doğrulama tabanı 1.366 testtir; yeni test sayısı ancak çalıştırıldıktan sonra proje belleğine yazılır.
