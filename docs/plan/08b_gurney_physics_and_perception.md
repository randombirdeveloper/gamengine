# Sedye Fiziği, Saklanma ve Canavar Algısı

## Çalışma zamanı verisi ve kimlik

`FpsGurneyWorld`, başlangıçta `FPS_HOSPITAL_PROP_INSTANCE_CAPACITY` sınırını aşmayan sabit kapasiteli kayıtlar ayırır.
Her kayıt `persistent_id`, prop indeksi, prop nesli ve scene/session nesliyle doğrulanır.
Sahne nesnesinin adresi uzun ömürlü referans olarak saklanmaz.

`FpsGurneyBody` alan grupları:

- `Vec3 position`, `Quat orientation`, `Vec3 linear_velocity`, `Vec3 angular_velocity`.
- Kütle, ters kütle, sürtünme, yuvarlanma direnci ve restitution profil kimliği.
- `brake_locked`, `health`, `tipping_progress`, hareket durumu ve uyku sayacı.
- Tutucu/işgalci kimlikleri, `grab_socket`, `last_shove_id` ve ses kadans sayaçları.
- Son navigation bounds, son oda üyeliği ve deterministik temas sırası.

Fizik pozu otoritedir; sonuç her tick sonunda `FpsHospitalPropInstance` ve render snapshotına kopyalanır.
Sabit prop pozu ile dinamik poz aynı frame içinde birbirinden bağımsız değiştirilemez.
`yaw_degrees`, tam quaternion pozundan yalnızca mevcut uyumluluk alanları için türetilir.

## Ayrı durum makineleri

| Sistem | Durumlar |
| :--- | :--- |
| Sedye gövdesi | Parked → Grabbed → Rolling → Braking → Parked; dış darbeyle Tipping → Tipped |
| Oyuncu tutuşu | None → Reaching → Holding → Releasing → None |
| Üstte dinlenme | Mevcut Standing → Approach → Lowering → Lying → Rising akışı |
| Altına saklanma | Outside → Entering → Hidden → Exiting → Outside |

Barikat, ayrı bir ışınlanan nesne türü değildir; kapı geçiş hacmiyle kesişen ve freni kilitli sedyenin türetilmiş durumudur.
Bir oyuncu aynı anda sedyeyi tutamaz, üstünde yatamaz ve altında saklanamaz.
Yatan veya saklanan biri varken oyuncu tutuşu ve savurma reddedilir.
Bir canavar böyle bir sedyeye dış kuvvet uygulayabilir; önce oturan/saklanan oyuncunun güvenlik geçişi değerlendirilir.
Tipped sedye üstünde dinlenme veya altına yeni giriş kabul etmez; kalıcı fiziksel engel olarak sorgulanır.
İlk sürümde devrilmiş sedyeyi yeniden kaldırma ayrı bir oyuncu eylemi değildir.

## Bileşik çarpışma profili

Mevcut tek prop OBB'si yerine profil şu yerel hacimleri taşır:

- Yatak/üst tabla: hareketi, mermiyi ve görüşü engelleyen OBB.
- Şasi/kenar kirişleri: alttaki gerçek boşluğu koruyan OBB'ler.
- Ayaklar/tekerlekler: küçük ayrı OBB'ler; oyuncu kapsülünü ve sedye temasını engeller.
- Alt saklanma bölgesi: fizik katısı olmayan oriented trigger hacmi.
- Tutma, yatma ve iki yanal çıkış soketi: yerel Vec3/Quat pozları.

Modelin ölçüleri P0'da mesh üzerinden doğrulanır; alt açıklık oyuncunun gizlenme kapsülünü alamıyorsa profil ve gerekirse mesh güncellenir.
Kamera tavana/şasiye girmesin diye kapsül ve eye socket ayrı doğrulanır.
Sedye altına girebilmek için bütün sedyenin collider'ı kapatılmaz.
Diğer oyuncu/NPC, mermi ve görüş sorguları yatak ve ayakları görmeye devam eder.

## Ortak uzamsal sorgu hattı

`FpsSpatialQueryContext` hastane katıları, kapılar, build wall'lar ve dinamik sedye gövdelerini bir araya getirir.
`fps_gurney_geometry` tek yerel profil üzerinden world OBB/AABB ve socket dönüşümlerini üretir.
`fps_gurney_collision` bu profili mevcut Capsule/OBB narrowphase matematiğiyle sorgular.
Core fizik matematiği kopyalanmaz; gerekiyorsa saf closest-point/contact yardımcıları mevcut narrowphase modülünden ayrılır.
Oyuncu için gerçek yükseklik ve yarıçap taşıyan `Capsule3` kullanılır.
Mevcut yalnızca yarıçap alan yatay hareket API'si bir uyumluluk adaptörü olur; saklanma yolu bunu kullanmaz.
Son geometri oyuncu hareketi, NPC hareketi, kapı taraması, raycast ve çıkış denetimlerinde ortaktır.

Geniş faz swept AABB ve oda komşuluklarıyla adayları azaltır.
Dar fazda ötelenen/dönen OBB ile katı teması çözülür; temas zamanı hesaplanır ve güvenli kesre kadar ilerlenir.
Dönme için konservatif advancement ve sınırlı alt adım kullanılır; sınır dolarsa kalan hareket reddedilir.
Sadece hedef pozda overlap testi yapmak savrulan sedyenin ince duvardan geçmesini önleyemez.
Normal oyuncu/kapı/build wall sorguları da aynı dinamik engel kümesini görür.

## Tutma ve hareket çözümü

1. E tutuşu tamamlanınca mesafe, LOS, prop nesli, doluluk, hız ve enerji modu doğrulanır.
2. Oyuncunun eli en yakın uygun socket'e kontrollü yaklaşır; tutuş için sedye kamera önüne ışınlanmaz.
3. W/S tutamağa göre kuvvet hedefi, A/D ve bakış sınırlı dönüş hedefi oluşturur.
4. Oyuncu ve sedye aday pozları birlikte taranır; daha kısıtlayıcı güvenli hareket kabul edilir.
5. Tutan oyuncu kendi sedyesini ikinci kez katı engel olarak çözmez; aradaki tutma mesafesi kısıtı uygulanır.
6. Oyuncu duvar ile sedye arasında kalacaksa gövde hareketi durur; oyuncuya sürekli penetration itmesi uygulanmaz.
7. E bırakılınca el ağırlığı geri iner; yeterince yavaş sedye frene geçer, hızlı olan yuvarlanmayı sürdürür.
8. Hasar, ölüm, menü veya tutamak erişiminin kaybı tutuşu güvenli biçimde bırakır.

Yerden destek vektörü ve normal sorgusu Vec3'tür; ilk hastane profili düz zemin ve sınırlı eğim kabul eder.
Gelecek haritalar için yükseklik veya dönüş public arayüzlerde iki koordinata indirgenmez.
Çalışma zamanı zaten tüm FPS nesnelerini `World3D` ile simüle etmediğinden sahnenin tamamı ikinci bir fizik dünyasına kopyalanmaz.
Bu kapsamda sedyeye ait gövde güncellemesi mevcut ortak dar fazı kullanır ve mevcut hastane otoritesiyle senkron çalışır.

## Fizik ve barikat ilk ayarları

Değerler `fps.gurney.` altında `fps_survival.cfg` içinden yüklenir; son geometriye göre playtest ile ayarlanır.

| Parametre | İlk öneri |
| :--- | :--- |
| `mass_kg` | 35 |
| `push_speed_mps` / `pull_speed_mps` | 1,8 / 1,2 |
| `fast_push_speed_mps` / `maximum_speed_mps` | 3,2 / 4,0 |
| `turn_rate_degrees_per_second` | 70 |
| `grab_hold_seconds` / `grab_reach_m` | 0,25 / 1,8 |
| `shove_speed_mps` / `shove_cooldown_seconds` | 4,0 / 1,0 |
| `brake_engage_speed_mps` | 0,15 |
| `rolling_deceleration_mps2` / `brake_deceleration_mps2` | 1,0 / 5,0 |
| `impact_minimum_speed_mps` / `stagger_seconds` | 1,8 / 0,9 |
| `maximum_impact_damage` | 15 |
| `heavy_slow_multiplier` / `heavy_slow_seconds` | 0,65 / 0,6 |
| `nav_displacement_m` / `nav_rotation_degrees` | 0,25 / 10 |
| `health` / `tip_impulse_threshold_ns` | 150 / 60 |
| `light_enemy_push_impulse_ns` / `heavy_enemy_push_impulse_ns` | 8 / 24 |
| `heavy_lunge_impulse_ns` | 75 |
| `tip_duration_seconds` / `contact_cache_capacity` | 0,65 / Sahne canavar kapasitesi |

Minimum/maksimum hız, kütle, kuvvet, alt adım ve kapasiteler birlikte şemayla doğrulanır.
Fren kilitliyken gövde sonsuz kütleli olmaz; ağır düşmanın profil kuvveti fren direncini aşabilir.
Tek temas impulse'u veya pencere içinde sönümlenerek biriken impulse devrilme eşiğini aşarsa Tipping başlar.
Impulse birikim penceresi ve sönüm katsayısı ayrıca profile yüklenir; ilk profil 1 saniyelik pencere kullanır.
Sağlık sıfırlanınca sedye devrilmiş/hasarlı profile geçer; oyuncu varken hacmi bir anda silinmez.
Kütle ve profil boyutlarından türeyen atalet, üst sınırlandırılmış açısal ivmeyi belirler; görsel dönüş yalnız başına fizik sonucu değildir.
Canavar gövdeye ulaşmadan uzaktan barikat hasarı veya devrilme uygulayamaz.
Kapı menteşesinin açılma taraması sedyeyle çakışırsa mevcut obstruction politikası uygulanır; kapı sedyeyi yok saymaz.
Özel barikat düğmesi gerektirilmez; sedyeyi kapı önüne getirip durdurmak yeterlidir.

## Navigation ve canavar tepkisi

Sedye anlamlı mesafe/dönüş eşiğini geçtiğinde veya fren/devrilme durumu değişince `nav_revision` artar.
Eşik altındaki sallanma bütün canavarların yolunu her tick geçersiz kılamaz.
Oda geçişinde oda üyeliği ve engel sınırları aynı tickte güncellenir.
Mevcut `path_queries_per_tick` bütçesi korunur; yeniden hesaplama sıraya alınır.
Canavar önce geçilebilir yanal yol arar; geçiş yoksa temas ettiği sedyeyi itme/saldırı eylemine geçer.
Zombi/crawler profili barikatı yavaş iter; tank/golem/brute profilleri daha yüksek impulse ve devrilme yeteneği taşır.
Canavar türü davranışı profil tablosundan gelir; enum sayısal sırasına göre büyüklük tahmin edilmez.
Devrilme destek çokgeni, uygulanan impulse ve konfigüre eşiklerle başlar; quaternion dönüşü her alt adımda çarpışmaya tabidir.
Sedye arkasındaki hedefe aynı anda pençe hasarı verilmez; saldırı ya barikata ya görünür/erişilebilir oyuncuya gider.

## Çarpma ve sendeletme

Çarpışmada sedye ve hedefin bağıl hızı temas normaline izdüşürülür.
`J = effective_mass * max(0, relative_normal_speed)` şiddetinin eşik altında olması saldırı olayı üretmez.
Enerjiye dayalı hasar `clamp(damage_scale * 0,5 * effective_mass * speed², 0, maximum_impact_damage)` ile sınırlandırılır.
Küçük düşmanlarda stagger; ağır düşmanlarda süreli hız katsayısı uygulanır.
Hasar mevcut `fps_combat_apply_damage` hattından geçer; skor, eğitim hedefi ve ölüm sayaçları tekrar uygulanmaz.
`shove_id + target persistent_id/generation` tekrar aynı teması her tick hasarlandırmayı engeller.
Sabit boyutlu temas önbelleği savurma bitince temizlenir; kapasite aşımı yinelenen hasara dönüşmez.
Gövde temas sonrası momentum kaybeder; savurma bir koridordaki bütün canavarları sınırsız biçimde deviremez.

## Sesle yanıltma

`fps_noise_field` silah seri atış eşiğini korur; sedye sesleri sahte mermi ekleyerek üretilmez.
Yeni `FpsAcousticStimulus` kaydı tür, kaynak kimliği, tick, Vec3 origin, yarıçap, süre ve güven düzeyi taşır.
Sabit kapasiteli çevresel ses kuyruğunda tekerlekler kaynak başına birleştirilir; önemli çarpma seslerine yer ayrılır.
Yürüme, itme ve enerji nefes sesi ile işitilebilir SFX sunumu farklı tüketicilerdir; sesi kapatmak AI işitmesini değiştirmez.

| Ses türü | Önerilen işitme profili |
| :--- | :--- |
| Yavaş yuvarlanma | 5 m; 0,35 saniye kadans; düşük güven |
| Hızlı yuvarlanma | 10 m; 0,20 saniye kadans; orta güven |
| Duvar/kapı çarpması | Şiddete göre 12–20 m; kaynak başına 0,30 saniye debounce |
| Yorgun nefes | En çok 3 m; düşük güven; seri atış sayacını etkilemez |

Tek güçlü sedye çarpması araştırma başlatabilir; tek silah atışına ilişkin mevcut kural değişmez.
Engel, mesafe ve malzeme sesi zayıflatır; belirsiz hedef güvenli/navigable yakın bir noktaya projekte edilir.
Hedef sedyenin ses çıkardığı pozudur; oyuncu konumu değildir.
Yeni tekerlek sesleri hedefi hareket eden sedyeyle güncelleyebilir; kaynak sessizleşince son işitilen konum korunur.
Araştırma süresi bitince canavar normal davranışına döner; ses almak karanlıkta görüşü açmaz.
Kalabalık seslerde seçim, tehlike/güven/mesafe ve son olarak kaynak ID sırasıyla deterministiktir.

## Saklanma ve tanıklık

Giriş için sedye dik ve frenli, alt trigger boş, giriş kapsül taraması açık ve güvenli bir çıkış adayı mevcut olmalıdır.
`fps.gurney_hide` ilk profili 0,22 m yarıçap, 0,44 m toplam kapsül yüksekliği, 0,25 m eye yüksekliği ve 0,03 m clearance payı kullanır.
Giriş/çıkış blend süreleri 0,40/0,35 saniye, yaw sınırı ±60 derece ve pitch sınırı ±25 derece olarak başlar.
Bu ölçülerin mesh alt boşluğuna sığması zorunludur; P0 doğrulaması geçmeden profil etkinleştirilmez.
Yeni `FpsGurneyHideState`, sedye handle'ını, giriş/çıkış soketini ve geçiş fazını taşır.
Kamera alt socket'e yumuşak geçer; oyuncu kapsülü geçerli gizlenme yüksekliğine dönüşür.
Yatak collider'ı üstten görüşü keser; yanlardan açıkta kalan kapsül örnekleri hâlâ görülebilir.
Işık, bakış konisi, LOS ve gerçek örtülme birlikte değerlendirilir; `hidden=true` tek başına görünmezlik sağlamaz.
Canavar bazında giriş anını görme veya çok yakın net ses duyma, süreli bir bilinen saklanma noktası oluşturur.
Bu bilgi yeni bir otoriter `FpsMonsterAwareness` dizisinde tutulur; tüm canavarlara küresel alarm olarak yayılmaz.
Girişi gören canavar sedyeye gidip yanını araştırabilir; erişilebilir oyuncuya normal saldırı uygulayabilir.
Girişi görmeyen ve ses duymayan canavar oyuncunun gizli socket'ine yönlendirilmez.
Üstte dinlenmek saklanma avantajı vermez; dışarıdan normal görünürlük kuralları uygulanır.

E ile çıkışta iki yanal soket ve yakın son güvenli konum kapsül taramasıyla denenir.
Ayağa kalkmak için ayrı standing-capsule clearance testi yapılır; tavan alçaksa çıkış prone/crouch durumunda tamamlanır.
Çıkış doluysa oyuncu içeride kalır; duvara, kapıya veya canavara ışınlanmaz.
Dış kuvvet sedyeyi devirecekse oyuncunun son geçerli fizik pozu ve swept-safe çıkışları değerlendirilir.
Hiçbir güvenli poz yoksa oyuncuyla çakışacak dönüş kesilir; sedye çevresinde kayabilir, oyuncu zarar bağışıklığı kazanmaz.
Hasar, ölüm ve scene unload, tutuş/doluluk kayıtlarını stale handle bırakmadan temizler.

## Modül ayrımı

Yeni odaklı aileler: `fps_gurney_world`, `fps_gurney_geometry`, `fps_gurney_collision`, `fps_gurney_grab`, `fps_gurney_impact`, `fps_gurney_hide`, `fps_acoustic_stimulus`, `fps_monster_awareness`.
`fps_gurney_interaction` yatma/kalkma sahibi kalır; yeni aileler public request/result sözleşmeleriyle bağlanır.
Kapı, oyuncu, AI ve raycast adaptörleri `FpsSpatialQueryContext` alır; farklı alt sistemlerde sedye collider listesi çoğaltılmaz.
