# Enerji, Girdiler ve Eylem Sözleşmeleri

## Kaynak sahipliği

Oyuncunun görünen tek enerji kaynağı `FpsGame.energy` olur.
`FpsPlayer`, HUD, dinlenme ve sedye fiziği bunun kopyasını bağımsız değiştiremez.
`FpsEnergyState`: `current`, `recovery_delay_seconds`, `exhausted`, `last_committed_tick`.
Maksimum değer ve eşikler değişmez yüklenmiş `FpsEnergyTuning` içindedir.
Frame sunumu `FpsRenderSnapshot.energy` üzerinden salt okunur anlık görüntü alır.
Yeni kaynak alanları doğrudan raw save-v4 tipi içine eklenmez; disk düzeni 08c'deki sürümlü DTO ile ayrılır.

Genel karakter kontrolcüsündeki kaynak matematiği `src/gameplay/stamina_resource.h/.c` içine çıkarılır.
Clamp, maliyet kabulü, yenileme ve eşik geçişlerinin tek uygulaması burada tutulur.
Mevcut `CharacterControllerState` kullanıcıları ve testleri taşınırken eski hareket davranışı ayrı regresyonla korunur.
FPS hareket hesabı `fps_player_update_movement` hattında kalır; genel kontrolcü ikinci kez hareket entegre etmez.
`fps_energy` ortak kaynağa FPS eylemlerini ve dinlenme politikasını bağlar.

## Başlangıç denge değerleri

Bunlar uygulanacak ilk ayar profilidir; oyun içi doğrulamadan sonra ayar dosyasından değiştirilebilir.

| Ayar anahtarı, `fps.energy.` altında | İlk değer | Birim ve davranış |
| :--- | ---: | :--- |
| `maximum` | 100 | Enerji puanı |
| `sprint_drain_per_second` | 12 | Gerçek koşu süresi başına |
| `jump_cost` | 8 | Kabul edilen yerden zıplama başına |
| `melee_cost` | 4 | Başlatılan yakın dövüş saldırısı başına |
| `breath_drain_per_second` | 2 | Kabul edilen nefes tutma süresi başına |
| `push_drain_per_second` | 6 | Normal sedye hareketi başına |
| `fast_push_drain_per_second` | 12 | Normal itme maliyetinin yerine geçer |
| `shove_cost` | 12 | Gerçekleşen sedye savurması başına |
| `recovery_delay_seconds` | 2 | Son enerji tüketiminden sonra |
| `idle_recovery_per_second` | 2 | Ayakta/çömelmiş halde beklerken |
| `walk_recovery_per_second` | 0,75 | Normal yürürken |
| `bed_recovery_per_second` | 12,5 | Sedyede tam yatış durumunda |
| `bed_settle_seconds` | 1 | Yatış tamamlandıktan sonraki bekleme |
| `low_threshold` | 25 | Kademeli yavaşlama başlangıcı |
| `exhausted_enter` | 5 | Koşu ve ağır eylemlerin kesilmesi |
| `exhausted_exit` | 20 | Tükenmiş durumundan çıkma eşiği |
| `minimum_walk_multiplier` | 0,65 | Sıfır enerjide yürüyüş tabanı |

Tam enerji yaklaşık 7,9 saniye kesintisiz koşudan sonra tükenme eşiğine ulaşır.
Sedyede sıfırdan tam dolma, yerleşme süresiyle yaklaşık 9 saniyedir.
Normal yürüyüş, nişan alma ve etkileşim menüsünü açmak tek başına enerji tüketmez.
Saklanırken yalnızca normal boşta yenilenme uygulanır; hızlı yenilenme yatağın üstüne aittir.
Dinlenirken hasar almak yatak bonusunu ve yerleşme sayacını keser; çıkış talebini güvenli çıkış sistemine gönderir.

## Hız ve tükenme hesabı

`r = clamp(current / low_threshold, 0, 1)`.
`fatigue = minimum_walk_multiplier + (1 - minimum_walk_multiplier) * r`.
`final_speed = configured_stance_speed * aim_modifier * interaction_modifier * fatigue`.
Bu katsayı gerçek yer değiştirme hesabına, animasyon hızına ve ayak sesi zamanlamasına aynı kaynaktan gider.
Kamera bakış hızı, frame zamanı, yerçekimi ve düşme hızı enerjiyle çarpılmaz.
Enerji 5 ve altına inince `exhausted` kilitlenir; 20'ye dönmeden koşu yeniden başlayamaz.
Yeterli enerjisi olmayan zıplama, savurma ve yeni melee saldırısı reddedilir; normal hareket sürer.
Havada tükenme oyuncunun mevcut zıplamasını veya inişini bozmaz.
Geri çekme ve eğilerek hareket kendi temel hızları üzerinden yorgunluk katsayısı alır.

## Maliyet muhasebesi

- Başlamayan, engellenen veya girdi tekrarı nedeniyle yinelenen eylemden puan düşülmez.
- Zıplama ücreti yalnızca grounded→airborne kabulünde; melee ücreti yalnızca saldırı başlangıcında düşer.
- Savurma, temas alanı ve bırakma koşulları doğrulanıp fizik hareketi kabul edildikten sonra ücretlendirilir.
- Koşma ve itme sürekli maliyetleri, çarpışma sonrası gerçekleşen hareket/aktif efor süresinden hesaplanır.
- Duvara dayanıp Shift tutmak tam koşu tüketimi üretmez; tutamağı hareketsiz tutmak ücretsizdir.
- Hızlı sedye itmede ayrıca sprint maliyeti eklenmez.
- Aynı adımda kabul edilen eylemler ortak bütçe ayırır; toplam maliyet mevcut enerjiyi aşamaz.
- `FpsEnergyBudget` planlanan sürekli maliyeti ve tek seferlik maliyetleri ayırır; gerçekleşmeyen bölüm iade edilir.
- `tick + action_kind + action_ordinal` kimliği tekrar tüketimi önler; hiçbir mutable global kullanılmaz.
- Tüketim olan adımda yenilenme yoktur; tüketim sonrası gecikme sıfırlanır.
- NaN/sonsuz değer, negatif süre/maliyet ve bozuk eşik sıralaması açık hata döndürür.

## Yenilenme ve dinlenme

Yatak bonusu yalnızca `FPS_GURNEY_PHASE_LYING`, geçerli sedye nesli, geçerli doluluk ve kilitli tekerlek koşullarında çalışır.
Yaklaşma, alçalma, kalkma, sedye altı ve geçiş animasyonları bonus vermez.
Sedyenin hareket etmesi, devrilmesi, silinmesi veya neslinin değişmesi bonusu aynı adımda iptal eder.
Oyuncu yatarken dünya ve canavarlar normal hızda çalışır.
Hasar sonrasında güvenli çıkış yoksa oyuncu eski pozisyona ışınlanmaz; enerji bonusu kesilmiş halde kalır ve çıkış uyarısı gösterilir.
Enerji tam dolunca artış clamp edilir; tekrar tekrar yatıp kalkmak gecikmeyi atlatamaz.

## Girdi ve eylem hakemi

Yeni `fps_gurney_input` mevcut yeniden bağlanabilir `FPS_INPUT_INTERACT` eyleminin pressed/held/released durumunu yorumlar.
Tutma süresi sabit simülasyon süresidir; işletim sistemi tuş tekrarı veya render frame sayısı kullanılmaz.
Basışta hedefin persistent ID/nesil bilgisi saklanır; menü, ölüm, hedef kaybı ve odak kaybı bekleyen komutu temizler.
Mevcut `is_lying_on_gurney` gibi uyumluluk bayrakları faz makinesinden türetilir; bağımsız ikinci durum otoritesi olamaz.
Kısa basış yatma/saklanma kararı verir; uzun basış yalnızca tutmaya geçer ve bırakmada kısa basış üretmez.
Mevcut kapı, anahtar ve eşya etkileşimlerinde yeni sedye gecikmesi uygulanmaz.
`fps_action_arbiter` şu hareket izinlerini tek noktadan üretir:

| Mod | Hareket ve izinler |
| :--- | :--- |
| Serbest | Mevcut silah/koşu kuralları ve enerji izinleri |
| Sedye tutma | Yürüme/itme; silahlar, ADS, dürbün ve zıplama kapalı |
| Yatağa geçiş/yatma/kalkış | Mevcut kontrollü kamera; standart hareket ve saldırılar kapalı |
| Saklanmaya giriş/içeride/çıkış | Kısıtlı bakış, güvenli çıkış; silah/kurma/fırlatma kapalı |
| Savurma sonrası | Tutamak bırakılır; ateş için sol farenin yeniden basılması gerekir |

## Sabit adım sırası

1. Pause/ölüm/menü kontrolü ve semantic input edge tüketimi.
2. Hedef yeniden doğrulama, sedye komutunu çözümleme ve eylem izinlerini belirleme.
3. Enerji bütçesi ayırma; zıplama/itme/savurma izinlerini üretme.
4. Oyuncu ve sedyenin istenen hareketini hazırlama; tutan oyuncu/sedye kısıtını birlikte çözme.
5. Çarpışma, çarpma olayları, güvenli bırakma ve oturma/saklanma geçişlerini uygulama.
6. Kabul edilmiş silah ve yakın dövüş eylemlerini mevcut hasar hattından yürütme.
7. Ayak, tekerlek ve çarpma seslerini bu adımın dünya koordinatlarında yayımlama.
8. Canavar algısı, yol bulma, barikat tepkisi ve hasar sonuçları.
9. Gerçek maliyeti tek kez commit etme; hasar/dinlenme koşullarına göre yenileme.
10. Snapshot çıkarma; HUD, animasyon ve ses sunumu yalnızca sonuçları okur.

Mevcut sonda çalışan `fps_interaction_state_step` bu sıra için karar/güncelleme aşamalarına ayrılır.
Bir frame içinde birden fazla fixed tick çalışınca pressed komut yalnızca ilk uygun tickte tüketilir.

## Modüller ve sözleşmeler

| Yeni veya ayrılacak modül | Sorumluluk |
| :--- | :--- |
| `src/gameplay/stamina_resource` | Saf kaynak hesapları; NPC veya FPS bağımlılığı yok |
| `fps_energy` | FPS maliyetleri, bütçe ve dinlenme politikası |
| `fps_survival_tuning` | `@config://fps_survival.cfg` yükleme ve şema doğrulama |
| `fps_gurney_input` | Kısa/uzun basış ve hedef kimliği |
| `fps_game_player` | `fps_game.c` içinden oyuncu hareketinin ayrılması ve enerji katsayıları |
| `fps_ui_energy` | HUD çubuğu ve yerelleştirilmiş enerji durumları |

Örnek API aileleri: `stamina_resource_step`, `fps_energy_begin_tick`, `fps_energy_reserve_action`, `fps_energy_commit_tick`, `fps_gurney_input_resolve`.
İstekler POD request/result yapılarıyla taşınır; fallible işlevler `ENGINE_NODISCARD EngineResult` döndürür.
Son API imzaları uygulanırken mevcut tip bağımlılıkları ve dört parametre sınırı denetlenir.
