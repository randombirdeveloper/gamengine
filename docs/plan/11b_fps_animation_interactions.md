# FPS Model, Animasyon, NPC ve Etkileşim Teknik Planı

Üst plan: [11_fps_feedback_interaction_polish.md](11_fps_feedback_interaction_polish.md).
Durum: tasarım; kaynak varlık incelemesi uygulamanın P0 kapısıdır.

## 1. Varlık ve koordinat sözleşmesi

- Silah, kollar, NPC, kapı, buzdolabı gövde/kapak ve sedye için kaynak, hash, lisans, mesh, rig ve klip envanteri çıkarılır.
- Mevcut `prepare_fps_weapons.py`, `prepare_fps_arms.py`, `prepare_hospital_assets.py` tekrar kullanılabilir cook adımlarına ayrılır.
- Blender 2.79 ile doğru çıkan eski rig'ler aynı sürümle değerlendirilir; yeni sürüme geçiş karşılaştırmalı bind-pose kanıtı ister.
- Original dosyalar korunur; bake/cook çıktısı kaynak hash'i, araç sürümü ve profil hash'iyle tekrar üretilebilir olur.
- Ortak birim metre, Y yukarı ve motorun kamera yönü profilde belirtilir; dönüşüm tam bir kez uygulanır.
- Silah gövdesi, şarjör, kollar ve socket'ler bağımsız normalize edilmez; ortak root uzayı ve fiziksel oran korunur.
- `muzzle`, `grip_primary`, `grip_support`, `magwell`, `magazine_grip`, `door_handle`, `gurney_lying`, `gurney_exit` socket'leri tanımlanır.
- Mesh bounds dönüşümden sonra yenilenir; rig bind pose, socket ve collision aynı koordinat profilini kullanır.
- Kaynakta UV/normal/material/rig yoksa eksik kalem kayda alınır ve hazırlanır; varmış gibi kabul edilmez.

## 2. Asgari genel iskelet animasyonu altyapısı

Mevcut `loader_animation_clip` atlas-kare animasyonudur; yeni iskelet yükleyici bunun dosya biçimini bozmaz.
Yeni cook verisi vertex konum/normal/UV, joint indisleri/ağırlıkları, submesh/material, skeleton, inverse-bind ve klip kayıtları taşır.
Sabit boyutlu, sürümlü, endian tanımlı kayıtlar kullanılır; C struct padding'i doğrudan dosya sözleşmesi olmaz.

1. Skeleton parent indisleri, döngüsüz hiyerarşi, joint sayısı, inverse-bind matrisleri ve mesh aralıkları doğrulanır.
2. Vertex başına en fazla dört etki cook edilir; sıfır/NaN ağırlık ve geçersiz joint reddedilir, ağırlık toplamı normalize edilir.
3. Kliplerde zamanlar artan sıradadır; süre, track sayısı, transform sonluluğu ve olay sırası sınanır.
4. Local pose örneklemesinde konum/ölçek lerp, quaternion shortest-path slerp kullanılır.
5. Global bone matrisi hiyerarşiden, skin matrisi global pose × inverse-bind'den hesaplanır.
6. Klip geçişleri kısa blend ile yapılır; el pozları/IK sonuçları son pose'a uygulanır.
7. Animasyon saatini sabit adım sürer; render interpolasyonu hasar veya ammo olayı tetiklemez.
8. Marker için önceki/zaman aralığı geçişi kullanılır; büyük delta birden çok marker atlasa bile her biri bir kez işlenir.
9. Klip döngüsü, yeniden başlatma ve reverse/seek politikaları açıktır; preview seek oyun hasarı üretmez.
10. Bone palette GPU'ya mevcut RHI buffer/uniform arayüzüyle yüklenir; limitler config ve backend kapasitesiyle doğrulanır.
11. Eksik bir RHI bağlama yeteneği gerekirse SDL_GPU ve MockRHI aynı sözleşmeyle genişletilir.
12. NPC collider'ı root hareketini yönetir; render klibi root motion ile oyuncu/NPC'yi ikinci kez taşımaz.

Önerilen modüller: `assets/loader_skeleton`, `loader_skeletal_clip`, `animation/skeleton_pose`, `clip_sampler`, `clip_events`, `animation_player`, `two_bone_ik`.
GPU tarafı: `renderer/passes_3d/skinned_mesh_pass`; FPS adaptörü: `game/fps_viewmodel_animation`.
Yeni skeletal vertex layout'u mevcut statik/sprite layout'larına eklenir; temel RHI arayüzü boyut bağımsız kalır.
İskelet/klip formatlarının boyut çarpımları, section offset/toplamları ve bozuk byte akışı test edilir.

## 3. Bozuk görünen takip NPC'lerinin düzeltilmesi

- Kaynak mesh, mevcut 470 vertex/417 yüz çıktısı ve oyun görüntüsü yan yana karşılaştırılır.
- Eksik mesh parçası, aşırı decimation, yanlış modifier evaluation, winding, normal, pivot, nonuniform ölçek ve bind pose ayrı sınanır.
- Salt tint shader'ı yerine UV/normal/albedo materyali bağlanır; gerekli malzeme alt kümeleri ayrı çizilir.
- Zombie/crawler/tank aynı modelin ölçek varyantı olarak kalacaksa siluet ve poz bilerek hazırlanır; crawler yalnızca küçültülmüş ayakta model olmaz.
- Ayaklar zemin üzerinde, baş ve gövde doğru yönde olur; model yüksekliği hasar gövdesi ve can barı ankrajıyla tutarlıdır.
- Idle, walk/chase, attack, hit reaction ve death klipleri bağlanır; kaynakta bulunmayanları üretme işi açık teslim kalemidir.
- Hareket hızı klip hızına uyarlanır; yerde kayma ve omuz/kol kopmaları görsel kabulde denetlenir.
- NPC saldırı hasarı klibin temas marker'ına bağlanır; cooldown ve menzil temasta yeniden denetlenir.
- Death tek kez gerçekleşir; collider/AI/target seçimi politikası tutarlı kapanır, skor ikinci kez artmaz.
- Ayrıntılı yüzey hasarı için zorunlu olmayan ragdoll ve tam PBR/gölge yenilemesi bu düzeltmenin bağımlılığı yapılmaz.

Takip durumları: `Idle/Patrol → Alert → Chase → Attack`; görüş kaybında son bilinen konuma gitme ve sonra arama.
Görüş ve hareket ortak dünya/kapı çarpışmalarını kullanır; duvar arkasından saldırı yapılamaz.
Mevcut doğrudan hedefe yürümeye oda bağlantı grafiği ve yerel obstacle-aware yol eklenir; C# editör pathfinding kodu native runtime kabulü sayılmaz.
Kapı açısı değişince geçit açıklığı yeniden hesaplanır; mobilya etrafında takılma ve NPC'lerin tek noktada yığılması sınanır.
AI kapıyı sihirli biçimde açmaz; kapalı geçidi bloklu kabul eder, açık alternatif rota varsa kullanır.
Önerilen küçük birimler: `game/fps_monster_visuals`, `fps_monster_navigation`, `fps_monster_animation`.

## 4. Bıçağın tutuşu ve savurma animasyonu

- Sağ el avuç/bıçak sapı hizası düzeltilir; sol el silah destek tutuşundan çıkıp doğal savunma pozuna geçer.
- Bilek, parmak ve bıçak ortak grip socket'ini izler; el–sap boşluğu ve avuç içinden geçen kabza kabul edilmez.
- Durumlar: `Equip → Idle → Windup → Active → Recovery → Idle`; ayrı backstab klibi gerekirse profile bağlanır.
- Klip el, ön kol, bilek ve bıçağı birlikte hareket ettirir; bütün statik silah grubunun yalnızca roll edilmesi yeterli değildir.
- Hasar `Active` penceresinde bıçağın önceki/yeni uç/kök konumları arasında swept sorguyla hesaplanır.
- Yakın temas hacmi ve engel ray'i birlikte çalışır; ince hedef kaçırma ve duvar içinden yakın dövüş önlenir.
- Aynı salınımda aynı hedefe bir kez hasar uygulanır; hedef hit set'i saldırı kimliğine aittir ve kapasitesi sınırlıdır.
- Backstab oyuncu–hedef yön/konum ilişkisinden gelir; animasyon pozu tek başına backstab oluşturmaz.
- Swing sesi hareket başında, temas sesi/kan veya yüzey kıvılcımı gerçek temas marker/sorgusunda çıkar.
- Equip bıçak darbesi sayılmaz; mevcut slot seçimindeki slash sesi equip olayından ayrılır.
- Pause, ölüm ve silah değişimi saldırı penceresini kapatır; iptal edilmiş salınım sonradan hasar üretmez.

## 5. Eski şarjörün çıktığı görünür reload

Durum sırası: `Ready → Lower → Release → Remove → Insert → Seat → Chamber/Finish → Ready`.
Her silah klibi kendi marker zamanlarını taşır; görsel süre ve mühimmat süresi iki bağımsız sayaç olmaz.

| Silah | Hazırlanacak hareket |
| :--- | :--- |
| AK-47 | El şarjörü kavrar, kancalı bağlantıdan ayırır, aşağı çıkarır; yeni şarjör uygun açıyla takılıp oturtulur. |
| P90 | Üstteki yatay şarjör yukarı ayrılır; yeni şarjör üst yatağa oturur. |
| Glock | Kabza içindeki şarjör aşağı çıkar; sol el yenisini yerleştirir; boş reload'da sürgü hareketi gösterilir. |
| SPAS-12 | Tüp besleme doğrulanırsa fişekler tek tek yerleştirilir; kaynakta olmayan kutu şarjör eklenmez. |

- Kaynak mesh'te şarjör/sürgü parçaları adlarıyla ayrılır; parça kimliği üçgen indis aralığına kör tahminle bağlanmaz.
- Şarjör `Remove` marker'ında silah socket'inden el socket'ine geçer; gövde içinde ikinci bir kopya kalmaz.
- Bırakıldığında son dünya pose/hızı devralınır; kısa ömürlü ayrı prop havuzunda düşer ve zeminle sınırlı çarpışır.
- Yeni şarjör elde görünür, takıldıktan sonra magwell socket'ine bağlanır; el geri çekilir.
- Kısmi reload ile boş reload farklı chamber gereksinimini kullanır; süreler ve sesler buna göre seçilir.
- Çıkarılmış şarjördeki kalan mühimmat envanter politikasına göre bir kez rezerve döner; kozmetik düşen prop tekrar toplanabilir mermi sayılmaz.
- Yeni mühimmat `Seat` marker'ında atomik rezerve→şarjör transferiyle işlenir; `Ready` öncesi ateş engellenir.
- Reload iptali çıkarma öncesi mühimmatı korur; çıkarma sonrası silah `MagazineAbsent` durumunu korur ve görünmez şarjörle ateş etmez.
- Slot değişimiyle kaldığı fiziksel durum saklanır veya kontrollü iptal klibi tamamlanır; ammo çoğaltma ve bedava reload oluşmaz.
- Tüp şarjörlü pompalıda her `InsertShell` bir fişeği bir kez aktarır; kesilirse yerleşmiş fişekler korunur.
- Eski şarjörün çıkarılması, yenisinin takılması ve mekanizma sesleri aynı marker'lardan üretilir.

Önerilen birimler: `game/fps_reload_state`, `fps_magazine_props`; animasyon verisi genel klip sistemindedir.

## 6. Ortak etkileşim hedeflemesi ve tooltip

`FpsInteractable`: generation handle, tür, transform, bounds, erişim mesafesi, action kimliği, durum ve socket kimlikleri.
`FpsInteractionFocus`: seçilen handle, hedef noktası, kullanılabilirlik, yerelleştirme anahtarı ve güncel binding etiketi.

1. Kamera ray'i adayları bulur; bakış konisi ve oyuncudan erişim mesafesi uygulanır.
2. İlk engel kapatıyorsa aday seçilmez; yalnızca yatay mesafeye göre arkadaki kapı açılmaz.
3. Eşit yakınlıkta sabit kimlik, küçük odak hysteresis'i ve kaybolma gecikmesi tooltip titremesini engeller.
4. Tek odak ve tek action seçilir; yan yana kapı/buzdolabı/sedye aynı basışla birlikte çalışmaz.
5. Tooltip ve action aynı focus kaydını kullanır; buton basışında mesafe, LOS, durum ve handle tekrar doğrulanır.
6. Tuş adı `InputActionMap`/binding'den gelir; metne sabit E gömülmez, tuş değişince ipucu da değişir.
7. Kapı için “Aç/Kapat/Kilitli”, buzdolabı için “Kapağı aç/kapat”, sedye için “Uzan/Kalk” EN/TR kataloglarından gelir.
8. Interact girdisi tüketilir; pause/death veya eldeki etkileşim sırasında ikinci işlem kuyruğu oluşturmaz.

## 7. Kapının tutulup açılması

- Kapı kanadı ayrı entity/nesne olarak sürekli çizilir; `is_open` sebebiyle katı listesinden kaybolmaz.
- Profil: hinge local pose, kanat boyutu, handle socket, kapalı/açık açı, süre, dönüş yönü ve kilit durumu.
- Dönüşüm: parent × hinge × rotation(angle) × inverse(hinge) × leaf local; menteşe kapı merkezine konmaz.
- Durumlar: `Closed/Locked → Reaching → Grasping → Opening → Releasing → Open`; kapamada ters akış.
- Silah aşağı alınır, el kolu hedefler, iki kemik IK ile handle'a oturur; kol/kapı ortak zaman çizelgesinde hareket eder.
- Kapı açılma yönü erişilen tarafa ve profil sınırlarına göre seçilir; el bileği ters dönmez.
- Görsel, raycast, oyuncu/NPC çarpışması aynı sabit adım açısını kullanır; geçilebilirlik boolean başında açılmaz.
- AABB broadphase sonrasında kanadın gerçek OBB'si sınanır; dönen kanadın büyük AABB'si bütün koridoru haksız yere kapatmaz.
- Kapanışta swept kanat hacmi oyuncu/NPC ile çakışırsa durur veya geri açılır; bedenleri duvar içine itmez.
- Büyük açısal adım config'deki alt adımlara bölünür; hızlı kapama sırasında aradan nesne atlama sınanır.
- Kilitli durumda kısa handle yoklama ve geri bildirim vardır; son karantina kapısının mevcut kilit açma koşulu korunur.
- Sürgü/menteşe/kol sesleri gerçek evrelerden gelir; damage/death/focus-loss güvenli el bırakma davranışı tanımlıdır.

## 8. Buzdolabı kapağı

- Kaynak varlık yoksa gövde, iç hacim, raflar ve ayrı kapak hazırlanır; mevcut otomat buzdolabı olarak etiketlenmez.
- Gövde sabit collider; kapak hinge/handle/OBB ile ortak kapı animasyon sistemini kullanır.
- İç yüzey ve conta görünür; kapak açıldığında içi boş dış kabuk veya kaybolan kapak görülmez.
- Reach/grasp/open/release, action ipucu, kilit/engel ve ses ortak etkileşim altyapısını tüketir.
- Kapak açısına bağlı çarpışma ve yerel isabet izleri güncellenir; kapak duvar içinden dönmez.
- İçerik toplama veya yiyecek sistemi bu eylemin zorunlu bağımlılığı değildir; açma/kapatma bütünüyle çalışır.

## 9. Hastane sedyesine uzanma ve kalkma

- Profilde yatağın üst ankrajı, yatış yönü, giriş noktası ve en az iki güvenli kalkış noktası bulunur.
- Durumlar: `Standing → Approach → Lowering → Lying → Rising → Standing`; her geçiş iptal/failure sonucu taşır.
- Giriş öncesi sedye doluluğu, yaklaşma yolu ve kamera/beden hacmi doğrulanır; uzaktaki oyuncu doğrudan yatağa sıçratılmaz.
- Kamera ve kollar konum/quaternion blend ile yatağa iner; pitch/yaw sınırları yatar durumda daraltılır.
- Silah aşağı alınır; ateş, reload, sprint ve normal hareket bu durumda kilitlidir, etrafına bakma kontrollü sürer.
- Varsayılan olarak dünya ve NPC'ler ilerler; yatmak oyuncuyu hasara bağışık veya oyunu duraklatılmış yapmaz.
- Kalkışta yan noktalar ortak dünya sorgusuyla denenir; güvenli nokta yoksa oyuncu yatık kalır ve anlaşılır ipucu verilir.
- Ölüm/restart/scene unload occupancy'yi bırakır; pause/unpause kamera geçişini zaman atlamasıyla bitirmez.
- Çıkıştan sonra duruş, eye height, collider ve input durumu tutarlı geri yüklenir; sedye/zemin içine doğma test edilir.

## 10. Uygulama birimleri ve sahne verisi

- `game/fps_interaction_focus`, `fps_interaction_state`: hedefleme ve eylem yaşam döngüsü.
- `game/fps_hinged_object`, `fps_hand_interaction`: kapı/kapak ortak hareketi ve el temas adaptörü.
- `game/fps_gurney_interaction`: yatma, occupancy, güvenli kalkış.
- Yeni ECS component'leri POD ve reflection kayıtlı olur; scene serializer/editor DTO aynı alanları round-trip taşır.
- `fps_interactions.cfg`: süre, mesafe, açı, IK ve kamera sınırları; sahne entity'si: gerçek pose/socket/asset ve kalıcı kimlik.
- Sabit oda başına tek prop dizisi bu yeni bağımsız nesneleri temsil etmiyorsa tür/instance listesine genişletilir.
- `fps_hospital_room_solids` son elemanları prop sayarak ayırma varsayımı typed geometri kayıtlarıyla değiştirilir.
- Editörde taşınan kapı/buzdolabı/sedye aynı veriden native runtime'a gider; yalnız C# preview'da çalışan kopya mantık kurulmaz.
