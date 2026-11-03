# FPS İyileştirme Doğrulama ve Teslim Planı

Üst plan: [11_fps_feedback_interaction_polish.md](11_fps_feedback_interaction_polish.md).
Durum: gelecekteki uygulamanın kabul kapıları; bu dosya özelliklerin geçtiğini iddia etmez.

## 1. Talep başına kabul matrisi

| Talep | Otomatik doğrulama | Gerçek oyun/görsel kabul |
| :--- | :--- | :--- |
| Mermi izi/oyuk | Hit normal/material/local pose, receiver generation, havuz taşması ve fade. | Beton, metal, ahşap; yakından/eğik açıdan çukur görünümü, hareketli kapıda iz takibi. |
| Ateş sesi | MockAudio voice oluşturma, sıfırdan farklı PCM, 44,1→48 kHz süre kontrolü, hata aktarımı. | Beş silah, hızlı seri, ambiyansla beraber; editör ve pakette duyulur ses. |
| Mermi sprite/çıkış | Muzzle socket, tracer bitişi, depth-test komutları ve tek olay. | İlk tek atışta namlu/iz görünür; yakın duvarın arkasına geçmez. |
| Hasar deneme NPC'si | Gerçek damage event, reset, tekrar doğma, görev sayacından ayrılma. | Beş silahla isabet/kaçırma, mesafe ve farklı hasar okumaları. |
| Takip NPC canı/modeli | Health clamp, frustum/LOS, pose/bounds, AI durumları. | Doğru siluet, ayak teması, chase/attack/hit/death; görünür can barları. |
| Bıçak | Active window swept hit, hedef başına tek hasar, backstab açısı, iptal. | Doğal grip, görünür kol/bilek savurması, ses ve temas eşzamanlı. |
| Buzdolabı | Ortak hinge, obstruction, focus ve state testleri. | Tutulan kapak menteşeden açılır; iç hacim görünür, tekrar kapanır. |
| Sedyeye uzanma | Occupancy, kamera geçişi, bloklu çıkış, ölüm/restart temizliği. | Oyuncu yatağa iner, yatık bakış ve güvenli kalkış çalışır. |
| Silaha göre sekme | Seed'li recoil/spread eğrileri ve sınırlar; farklı render hızlarında eşit sonuç. | Aynı hedef duvarda farklı seri desenleri; pompalıda ayrı saçmalar. |
| Görünür reload | Remove/Seat/InsertShell once-only, ammo korunumu ve iptal. | Eski şarjör ayrılır, yenisi elde/takılır; P90/Glock/AK farklı, SPAS fişekli. |
| Okunur ve efektli UI | Glyph coverage, ölçüm, UTF-8, locale/binding invalidation, bounds. | Yeni font ve hiyerarşi; sıkışma yok, tooltip/hit/reload/menü efektleri anlaşılır. |
| Kapı animasyonu/ipucu | Ray focus, hinge/OBB, kapanış çakışması, kilit ve binding. | Yaklaş/bak → tuş ipucu → kolu tut → aç/kapat; kapı kaybolmaz. |

## 2. Birim ve hata enjeksiyonu

- Her yeni üretim `.c` dosyası için `tests/<domain>/test_<module>.h/.c`; 240 satır civarında odaklı ek suite'lere ayrılma.
- Fonksiyon/durum geçişleri, multi-instance izolasyonu, NULL, NaN/sonsuz, sıfır/maksimum kapasite ve stale handle testleri.
- Ayırma yapan modüllerde bütün allocation noktaları boyunca FailingAllocator sweep; her hata yolunda TrackingAllocator sıfır byte/blok.
- Bozuk mesh/skeleton/clip/font/ses, eksik asset/config/locale ve MockRHI/MockAudio hatalarında typed error ve tam rollback.
- Byte offset/toplam/çarpım overflow, son glyph/vertex/saçma ve havuz son slot testleri.
- Ani büyük simülasyon delta'sında marker atlama, aynı marker'ın iki kez işlenmesi ve event ring sarımı.
- Modül kapatılırken aktif voice, GPU fence bekleyen kaynak, NPC hedefi ve eldeki şarjör yaşam süresi.
- Allocation yapmayan modüllerde yapay OOM yolu icat edilmez; bağımlılık hatası ve sıfır tahsis sınırı doğrulanır.

## 3. Bütünleşme senaryoları

1. Tek tık Glock → bir mermi/voice/namlu olayı → en yakın hedef → doğru can → bir hit marker.
2. AK/P90 uzun seri → farklı recoil → havuz geri dönüşümü → voice sınırı → doğru toplam mühimmat.
3. Pompalı → farklı hedef/örtülere dağılan saçmalar → yalnız gerçek pellet toplamı → tek ölüm/tek skor.
4. Namlu duvara bitişik/kamera köşede → yakın yüzey etkisi → arka NPC hasarsız.
5. Reload'un her marker aralığında silah değiştir/iptal et → ammo korunur → görünmez şarjörle ateş yok.
6. Bıçak savurması sırasında pause/ölüm/slot değişimi → hayalet hasar/sonradan ses yok.
7. Kapı açık/yarı açık/kapalıyken ateş, oyuncu ve NPC hareketi → görsel ile çarpışma uyumlu.
8. Kapı kapanırken arada oyuncu/NPC → güvenli durma/geri açılma → duvar içine itilme yok.
9. Yan yana kapı/buzdolabı → tek focus/tek eylem; duvar arkasındaki nesneye tooltip/etkileşim yok.
10. Sedyeye yat → chase devam etsin → bir çıkışı kapat → diğerinden güvenli kalk → durumlar temizlensin.
11. Tüm çıkışlar bloklu → yatık durumda kal/anlaşılır uyarı → engel kalkınca çıkabil.
12. Pause/dil değişimi/tuş atama/DPI/resize → okunur güncel UI → oyun zamanı veya hasar beklenmedik ilerlemesin.
13. Çoklu fixed step + az render ve çok render + az fixed step → aynı hasar/ammo/olay sayısı.
14. Restart/unload sırasında açık kapı, yatık oyuncu, aktif reload, tracer ve ses → yeni oturumda stale kaynak yok.
15. Tam bölüm temizliği → test hedefi zaferi engellemesin → son karantina kapısı doğru açılsın.

## 4. Görsel ve işitsel kanıt

Mevcut `validate_fps_visuals.ps1` yalnız dosya bütünlüğü ve varyant ayrımını kanıtlıyor; sanatsal kabul için genişletilecek.
Senaryo adı, sabit seed, başlangıç state'i, sabit tick/clip zamanı, kamera pose ve silah profili kayıt altına alınır.
Namlu, tracer, iz, bar, reload ve hinge için aynı zaman noktasında deterministik GPU snapshot alınır.
Baseline farkı uygun tolerans/maskeyle ölçülür; metin kaybı, boş kare veya aynı görüntüye dönen varyant testi de sürer.
Reload/knife/kapı/sedye için başlangıç, temas ve bitiş görüntüsüne ek kısa video gerekir; tek kare hareketi kanıtlamaz.
Ses için PCM enerji/örnek sayısı testine ek gerçek cihaz dinleme kaydı tutulur; mock geçişi duyulur sesi tek başına kanıtlamaz.
GPU snapshot modunun mevcut mute davranışı korunur; işitsel kabul normal pencereli oturumda yapılır.
Kanıtlar build commit'i, ayar/asset hash'leri, çözünürlük, locale ve donanımla etiketlenir.

## 5. Performans ve kapasite kabulü

- Hedef: 1920x1080, optimize build, 60 FPS; kabul donanımı raporda açıkça belirtilir.
- Aynı makine/driver/ayarlarla önce–sonra ölç; eski spawn-dönüş ortalamasını tam rota sonucu gibi kullanma.
- Üç ayrı 60 saniyelik koşudan önce 10 saniye ısınma; normal rota, yoğun çatışma ve etkileşim rotası ayrı kaydedilir.
- Yoğun çatışma: level'in doğrulanmış en yüksek NPC sayısı, seri atış, maksimum görünür izler ve dolu efekt havuzları.
- Rapor: ortalama FPS, p50/p95/p99, en kötü kare, 16,67 ms ve 50 ms üstü sayılar; ham frame CSV saklanır.
- Referans donanımda önerilen kapı: ortalama en az 60 FPS, p99 en fazla 16,67 ms, 50 ms üstü kare sıfır.
- P99 kapısı her karenin 16,67 ms altında olduğunu göstermez; en kötü kare ayrıca raporlanır.
- CPU simülasyon, animasyon, efekt hazırlığı, UI ve GPU pass süreleri ayrı ölçülür; henüz ölçülmeyen sayaç sıfır yazılmaz.
- Scene load sonrası update/render sırasında OS heap allocation sayısı sıfır olmalıdır; font shaping ve GPU staging dahil ölçülür.
- Başlangıç kozmetik bütçeleri: 512 decal, 128 tracer, 256 parçacık; toplam bellek ve GPU upload kapasitesi config'den türetilir.
- Olay kapasitesi maksimum atış/saçma/AI/marker olayı ve en büyük substep sayısından hesaplanır; kritik olay taşması sessiz atılmaz.
- Hasar/ammo olayları kozmetik kuyruktan bağımsızdır; düşük öncelikli efekt düşürme oyun sonucunu değiştirmez.
- En az 30 dakika stres: iz havuzu sarımı, reload tekrarları, NPC doğma/ölümü, kapı/kapak ve pause/resize; bellek sürekli büyümez.

## 6. Build, sanitizer ve dağıtım kapıları

1. `powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`.
2. `ninja -C build/ninja-debug` ve `ctest --test-dir build/ninja-debug --output-on-failure`.
3. Release Ninja/CTest; shader kaynakları ve önceden derlenmiş SPIR-V çıktılarının eşleşmesi.
4. Windows `ninja-asan-ubsan` mevcut MinGW'de UBSan trap'tir; AddressSanitizer sonucu gibi sunulmaz.
5. Linux Clang/Ninja ASan+UBSan CI'da yeni native modüllerin leak/UAF/OOB kontrolü; GPU kabulü ayrı yerel koşudur.
6. Editör `--self-test`, `--self-test-native-fps`; cook/import değiştiyse Blender self-test; her teslimde package self-test.
7. Yeni font, atlas, klip, rig, doku, ses, config ve manifest bağımlılıkları self-contained pakette bulunur.
8. Paket kaynak repo veya masaüstündeki Blender kurulumuna erişmeden kendi dizininden çalışır.
9. Editör Game görünümü ve standalone aynı native sonucu verir; kaynak editör sahnesi play sırasında değiştirilmez.
10. `PROJECT_MEMORY.md` yalnız kanıtlanan özellik/test metrikleriyle güncellenir; aşama commit'leri Conventional Commit biçimindedir.

## 7. Tamamlanma ölçütü

Her talep matrisi satırında uygulanmış davranış, otomatik test ve gerçek oyun kanıtı bulunmalıdır.
Eksik rig/klip, okunmayan tooltip, sessiz fire, kaybolan kapı veya görünmeyen eski şarjör varsa bütün teslim tamamlandı sayılmaz.
Performans eşiği sağlanmazsa hangi sahne/havuz/renderer kaleminin bütçeyi aştığı raporlanır ve düzeltilir.
Planın tamamlanması özelliklerin tamamlanmasıyla karıştırılmaz; bu turn yalnız plan belgelerini teslim eder.
