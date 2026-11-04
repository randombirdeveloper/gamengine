# FPS Doğrulanmış Tamamlama Planı

Tarih: 4 Kasım 2026. Durum: denetim ve uygulama planı hazır; Q00–Q16 oyun düzeltmeleri uygulanmadı.
Dayanak: `1a87b2c` üzerinde [20 bulgulu yeniden denetim](../validation/fps_gap_reaudit_2026-11-04.md).
Özgün davranışlar [11d](11d_fps_validation_delivery.md), mimari kararlar [12](12_fps_implementation_guide.md) ve [13](13_fps_gap_closure_plan.md) ile korunur.
Bu belge R sistemlerini yeniden yazdırmaz; eksik üretim bağlantılarını ve geçersiz kapanışları tamamlar. Güncel kalan iş sırası Q numarasıyla izlenir.

## 1. Başlangıç ve korunacak kazanımlar

Başlangıç: temiz Git ağacı; compliance 0, Ninja Debug başarılı; 376 suite / 1049 vaka / 654764 assertion geçiyor.
Kaynak rig cook, bağımsız paletler, bounded A*, gerçek pellet hit uçları, tek hasar yolu, training rolü ve önceden ayrılmış UI buffer'ları korunacak.
Hitscan hasarı, kozmetik tracer, normal/height oyuk, görevden bağımsız hedef ve dünyayı durdurmayan sedye kararları değişmez.
Bu tur yalnız denetim/plan üretir; uygulamaya geçildiğinde Q00'dan başlanır. Mevcut passing testler kapıdan çıkarılmaz.

## 2. Kesin iş sırası ve bağımlılıklar

| Sıra | Paket | Açık / eski R | Ön koşul | Somut sonuç |
| :--- | :--- | :--- | :--- | :--- |
| 1 | Q00 | D01 / R00,R18 | Denetim | Kabul kayıtları ve kanıt kimliği güvenilir |
| 2 | Q01 | D02,D06 / R13,R14 | Q00 | İki font atlasında doğru, hatası görünür text shaping |
| 3 | Q02 | D15 / R04 | Q01 | Zorunlu ayar ve opsiyonel tercih hataları ayrılmış |
| 4 | Q03 | D10 / R08 | Q02 | C#→native→runtime typed scene eşitliği |
| 5 | Q04 | D11 / R06,R08 | Q03 | Sahneye bağlı, yapılandırılmış training hedefi |
| 6 | Q05 | D07,D08 / R05,R07 | Q02,Q03 | Gerçek magazine parçaları ve kayıpsız marker olayları |
| 7 | Q06 | D07,D09 / R05,R09 | Q03,Q05 | Rig'e bağlı bıçak tutuşu, el teması ve kapı hareketi |
| 8 | Q07 | D12 / R10 | Q03,Q06 | Ortak kamera ve gerçek sedye entry/lying/exit kullanımı |
| 9 | Q08 | D13 / R11 | Q05,Q07 | Gerçek flash quad/ribbon batch ve animated muzzle |
| 10 | Q09 | D14 / R12 | Q03,Q08 | Gerçek normal/height shader ve receiver footprint |
| 11 | Q10 | D03,D04,D05 / R13 | Q01,Q02,Q07 | Okunur HUD, çalışan menü/prefs ve bağımsız UI saati |
| 12 | Q11 | D06 / R14 | Q10 | Değişmeyen metni koruyan bounded retained UI |
| 13 | Q12 | D16,D17 / R15 | Q04–Q11 | Gerçek girişlerden integration ve kanıtlı sanitizer |
| 14 | Q13 | D18 / R16 | Q12 | Talep başına gerçek görüntü, video ve cihaz sesi |
| 15 | Q14 | D16,D19 / R15,R17 | Q12,Q13 | Gerçek rota/stres runner ve kaynak telemetrisi |
| 16 | Q15 | D19 / R17 | Q14 | Dokuz adet gerçek 60 saniyelik performans ölçümü |
| 17 | Q16 | D01,D20 / R18 | Q13,Q14,Q15 | Hash'li bağımlılık paketi ve davranış eşitliği |

Sıra uygulama sırasıdır. Bir paketin kodu bittiğinde gerekli runtime/kabul kanıtı eksikse paket “kısmi” kalır.
Sonraki paket yalnız ihtiyaç duyduğu alt kontrat geçmişse başlayabilir; eksik kabul sonraki paket adına sessizce kapatılamaz.

## 3. Paket başına uygulama ve çıkış

### Q00 — Durum ve kanıt otoritesi

R kayıtlarını silmeden D01–D20 ile yeniden aç; kod/test, runtime/içerik, kabul ve kanıt geçerliliğini ayrı sütunlara taşı.
Full commit + dirty diff/untracked source hash + executable/settings/asset/shader/scene hash'i taşıyan tek evidence şeması tanımla.
Çıkış: ses/video/sanitizer eksikse otomatik “açık” üreten rapor doğrulayıcı; eski kabulü geçerli sanan negatif fixture kırmızı olur.

### Q01 — İki atlas arasında güvenli font/cache

Cache anahtarı font handle/generation, atlas, codepoint ve locale/shaping generation içersin; farklı font cache'i kullanılmasın.
Regular/bold için doğru cache ve texture eşleşmesini `ui_text_shaper` ve widget oluşturma yolunda düzelt; kapasite/format hatasını EngineResult ile taşı.
İlk regresyon: gerçek regular/bold atlasla aynı Türkçe metnin cached ve uncached UV/metric çıktısı eşit olmalı; yanlış cache ile eşit olmamalı.
Çıkış: güncel HUD glyph'leri doğru; eksik glyph, pool sınırı ve OOM sessiz yazı kaybı üretmiyor.

### Q02 — Ayarların bootstrap ve hata politikası

Magazine, hand/gurney ve UI'nin gerçekten kullanılan tunable alanlarını mevcut config/schema/VFS hattına taşı; header fallback envanterini kapat.
Prefs dosyası yokken default kullanılabilir; bozuk sürüm/UTF-8/parse/OOM ve zorunlu theme/asset hatası açık typed sonuç üretsin.
İlk regresyon: gerçek module bootstrap'ta eksik theme anahtarı ve prefs OOM; acquire edilmiş kaynaklar ters sırada sıfır sızıntıyla bırakılmalı.
Çıkış: kullanılan her alanın config sahibi ve reset ömrü belli; hata ignore ederek başarılı init yok.

### Q03 — Tek typed scene hattı

Mevcut `scene_json_loader` ve reflection altyapısını genişlet; FPS key/float tarayıcısını ikinci format parser'ı olarak koruma.
PersistentId'yi doğrudan sınır kontrollü integer oku; nested parent world transform, role/profile/asset/socket/reach/bounds/enabled alanlarını kayıpsız taşı.
İlk regresyon: C#'ın ürettiği ortak fixture native girişten yüklenip alan digest'iyle karşılaştırılır; 16777217/UINT32_MAX kimlikleri, duplicate ve taşma sınanır.
Çıkış: dönen/ölçeklenen parent altındaki iki door/fridge/gurney native Game ve standalone'da aynı kaydı kullanır; başarısız yükleme yarım world bırakmaz.

### Q04 — Hedefin sahne ve spawn kimliği

Training health/reset profili typed scene/config'ten gelsin; enabled/generation/PersistentId korunsun, ortak spawn/timing yordamı yeniden kullanılsın.
Kapasite dolu veya init başarısızken hedefi sessizce atlama; gerekli actor kurulumu açık hata ve rollback ile sonuçlansın.
İlk regresyon: kapalı hedef doğmaz; capacity sınırında hata; reset sonrası yeni generation, aynı mission score/kill/door/victory durumu.
Çıkış: üretim sahnesinde beş silahın hasarı görünür test edilebilir ve hedef kendi reset etkileşiminden tekrar kullanılabilir.

### Q05 — Gerçek reload parçaları ve marker commit'i

AK/P90/Glock body/magazine/slide parçalarını aynı source root'ta cook et; authored magwell/hand/part socket kimliklerini manifest/provenance'a bağla.
Remove→elde eski parça→drop→elde yeni parça→Insert→Seat görünürlüğünü slot/generation ile yönet; SPAS shell döngüsünü ayrı tut.
Tek audio/bool yerine sıra ve marker kimliği korunan bounded batch kullan; marker'ları preflight sonrası ledger ve feedback ile bir kez commit et.
İlk regresyon: tek büyük dt ve çok küçük dt aynı ammo, ordered marker ve parça geçişlerini üretir; reserve=0, dolu event/pool, pose/query hatası ve her evrede cancel sınanır.
Çıkış: body içinde çift magazine yok; droplar el/magwell world pose ve hızından çıkar, duvar/masa/zemin sweep'iyle çarpışır; gerçek aşama sesleri duyulur.

### Q06 — Görünür el ve bıçak rig kontratı

Idle dahil her silah için doğru grip seç; bıçak idle/windup/active/recovery bilek ve kol pozlarını kaynak rig üzerinde tamamla.
El hedef/weight/instance generation verisini snapshot'a taşı; animasyon bind/animated shoulder-elbow-wrist zincirinden IK çöz ve palete blend et.
Muzzle/grip/hand socket'lerini aynı sampled pose'tan çöz; kapı yönünü index yerine instance pose belirlesin, hareket temas marker'ından sonra başlasın.
İlk regresyon: aynı frame'de render edilmiş wrist ve handle hata ölçümü; dönen parent, iki taraftan yaklaşma, focus/death/pause/unload iptali.
Çıkış: grasp/yarım/tam/release normal videoda görünür; helper IK sonucu veya yalnız weapon-lower kabul edilmez.

### Q07 — Kamera ve sedye socket eşitliği

Position+orientation+projection içeren tek kamera kontratını world/HUD, focus, aim ve weapon pose tüketimine geçir; paralel yaw/pitch otoritesi bırakma.
Authored entry ve lying X/Y/Z'yi Parent×Local dönüşümüyle kullan; sıfır değerlerini “eksik” sayma, iki çıkışı istek ve RISING bitişinde tekrar doğrula.
İlk regresyon: eğik/dönük/ölçekli sedyede camera/reticle ray/widget projeksiyonu eşit; sonradan bloke iki çıkış oyuncuyu yatık bırakır.
Çıkış: yaklaş/yat/bak/kalk geçişinde silah doğru iner; dünya/AI/hasar sürer, iyileşme veya dokunulmazlık eklenmez.

### Q08 — Gerçek VFX geometrisi ve batch

Küp buffer yerine flash için gerçek quad, tracer için bounded ribbon instance/vertex batch kullan; alpha ve additive malzemeyi ayır.
Q06 animated muzzle world socket'i ile pellet hit ucunu aynı tick kimliğinde bağla; texture alpha shader'da tüketilsin, world depth korunsun.
İlk regresyon: shotgun farklı uçları/tek flash, ilk tek atış, örtülü namlu, near-plane, aynı event tekrar tüketimi ve pool wrap.
Çıkış: kutu görünümü yok; flash namludan kopmuyor, tracer yüzeyi aşmıyor; draw/upload sayacı gerçek batch maliyetini raporluyor.

### Q09 — Gerçek oyuk shader'ı ve footprint

Dedicated decal shader'da albedo-alpha ve tangent-space normal/height örnekle; RHI sampler layout ile paket SPIR-V aynı kontratı taşısın.
Receiver face/mesh sınırında footprint'i polygon/triangle seviyesinde kırp; merkez testi veya kareyi küçültme tam clipping yerine geçmesin.
İlk regresyon: aynı albedo ile normal/height on/off GPU ROI farkı; kapı boşluğu/raf/mesh kenarı, receiver rotation ve nonuniform scale.
Çıkış: yakın/eğik beton-metal-ahşap oyuk okunur; texture asset varlığı tek başına kabul değildir, collision/penetration davranışı değişmez.

### Q10 — UI akışı, okunabilirlik ve gerçek frame clock

Gerçek glyph ölçülerine göre HUD kolonları/menü/wrap düzenle; reload/no-mag uyarısı progress'i gizlemesin, tüp toplam reload süresi kullanılsın.
Help/Back/locale/text-scale/reduced-motion eylemlerini tek UI state üzerinden uygula; action map, DPI mouse dönüşümü ve atomic prefs save bağlansın.
Frame dt/id engine'den gelsin; render UI güncellemesi bir kez tüketilsin, paused alt ekranı her prepare'da sıfırlanmasın.
İlk regresyon: aynı bir saniyede 30/60/144/240 render FPS, sıfır/çoklu fixed update; menü eyleminden sonraki kare ve yeniden başlatma aynı tercihi gösterir.
Çıkış: EN/TR × 640×360/720p/1080p/1440p × 100/125/150% matrisinde gerçek metin çakışması/kırpılma yok.

### Q11 — Retained layout, kapasite ve ömür

Widget kimliklerini koru; locale/font/text-scale/binding/sayı değişmedikçe shape etme; dirty nedenini açık kaydet.
En kötü glyph/shadow/help/bar bütçesinden kapasite seç, preallocated buffer ve frame arena kullan; hiçbir overflow sessiz boş yazıya dönüşmesin.
İlk regresyon: init sonrası allocator tahsisini yasakla, binlerce fontlu HUD/menü karesi ve maksimum yükte typed capacity hatasını doğrula.
Çıkış: heap=0 ile beraber shape sayısı/draw/upload ölçülü; resize/font generation/restart GPU retirement ve sıfır leak kapıları geçer.

### Q12–Q16 — Son doğrulama ve teslim

Q12 gerçek module/InputManager/scene girişlerinden hata/iptal matrisi ve doğru enstrümantasyonla Windows/Linux sanitizer kanıtını üretir.
Q13 her özgün talebi gerekli yakın plan, normal runtime video ve cihaz ses kaydıyla bağlar; eksik cihaz kanıtı kabulü açık tutar.
Q14 gerçek route/action runner ve runtime sayaçlarını kurar, native 30 dakika stresi tekrar üretilebilir CSV/kimlikle çalıştırır.
Q15 üç farklı rota için 10 saniye warmup + 60 saniye ölçüm ×3 alır; sabit coverage/heap/draw değerini rapora yazmayı reddeder.
Q16 runtime bağımlılık kapanışını hash'ler, temiz dizinde paketi çalıştırır; editor native Game/standalone aynı input digest'ini ve kabul artefaktlarını eşler.
Ayrıntılı yöntem ve kapılar [14b](14b_fps_evidence_delivery_gates.md); davranış sözleşmeleri [14a](14a_fps_behavior_repair_contracts.md).

## 4. Her paketin zorunlu teslimi

1. Gerçek girişten ilk kırmızı regresyon, düzeltme, odaklı test ve gerekli native kanıt.
2. Config/schema/EN-TR/VFS/manifest/CMake/suite kayıtları; yeni modülde eşleşen header/source/test ve enjekte allocator.
3. NULL/NaN/sınır/duplicate/cancel/session/generation/overflow; allocating modüllerde OOM rollback ve zero-leak.
4. 240 satırda sorumluluğa göre bölme, 300 satır sert sınır; sekiz soruluk öz denetim ve bounds/overflow/UAF incelemesi.
5. Compliance → Ninja Debug → tam CTest → diff check; gerekli shader/Release/sanitizer/editor/paket kapıları ayrıca.
6. Q/D/R/U, commit, komut, kod/runtime/kabul, kanıt/hash ve açık engel kaydı; yalnız görev dosyalarıyla atomik Conventional Commit.

Kullanıcı autosave/diff'i restore/stage etme. Q00–Q16'dan her satır gerçek kanıtla kapanmadan tüm FPS talepleri tamamlandı sonucu verilmez.
