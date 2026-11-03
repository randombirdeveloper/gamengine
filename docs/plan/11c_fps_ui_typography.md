# FPS Font ve Arayüz Teknik Tasarım Planı

Üst plan: [11_fps_feedback_interaction_polish.md](11_fps_feedback_interaction_polish.md).
Durum: tasarım; aşağıdaki ölçüler önerilen dış config başlangıç değerleridir.

## 1. Görsel yön ve font seçimi

Koyu nötr paneller, açık metin, soğuk tıbbi vurgu ve yalnız kritik durumlarda sıcak uyarı rengi kullanılır.
Birincil sayı, yardımcı etiket ve etkileşim ipucu arasında belirgin hiyerarşi kurulur; tüm yazılar aynı boyda çizilmez.
Gölgeler ve kenar çizgileri yazıyı dünyadan ayırır; animasyonlar dikkat isteyen durumları belirtir.

Oyun için Noto Sans Regular ve SemiBold seçilir; rakam kolonları sabit yer ayrımıyla hizalanır.
Resmî kaynak: [Noto Latin/Greek/Cyrillic](https://github.com/notofonts/latin-greek-cyrillic).
Font lisansı ve yeniden dağıtım koşulları [kaynak OFL metniyle](https://github.com/notofonts/latin-greek-cyrillic/blob/main/OFL.txt) paketlenir.
Kesin font dosyası/sürümü ve hash'i cook manifestine sabitlenir; sistemde yüklü fonta veya oyun sırasında ağ erişimine bağımlı olunmaz.
Türkçe `ĞğÜüŞşİıÖöÇç`, sayılar, noktalama ve bütün katalog kod noktaları gerçek fonttan cook edilir.

## 2. Font varlık hattı

1. EN/TR katalogları ve binding simgelerinin gereken kod noktaları otomatik toplanır.
2. Offline font cook aracı antialias'lı atlas ve advance/bearing/ascent/descent/line-gap metriklerini üretir.
3. İlk yol normal alpha atlasıdır; 1080p/1440p ve DPI sınıfları için yeterli boyutlarda rasterize edilir.
4. Atlas sürümü, sayfa kimliği, glyph dizisi ve metrikler açık byte formatıyla kaydedilir; native struct padding'ine güvenilmez.
5. Mevcut `AssetFontAtlas` ve yükleyici yeniden kullanılır; gerekirse eski formatla birlikte sürümlü yeni kayıt desteklenir.
6. Font boyutu, atlas boyutu, UV aralıkları, glyph taşması, duplicate codepoint ve NaN metrikler yüklemede reddedilir.
7. Font/glyph indeksi ve layout cache başlangıçta oluşturulur; metin başına glyph linear scan sıcak döngüye yayılmaz.
8. Eksik glif fallback'i görünür ve deterministiktir; Türkçe gliflerin yokluğu teslim kabulünü engeller.
9. `UiTextShaper` ölçü/satır kırma için genişletilir; mevcut glyph başına kırma yerine kelime sınırları ve güvenli uzun-token bölme uygulanır.
10. Kerning ve line-height ölçümü çizimle aynı metrikleri kullanır; noktalama ve Türkçe büyük harfler kırpılmaz.
11. Shaper çağrıları cache veya FrameArena/önceden ayrılmış çıktı tamponu kullanır; her kare OS heap alloc/free yapmaz.
12. Dinamik sayılar için önceden ayrılmış bounded UTF-8 tamponları kullanılır; locale hot swap cache neslini yeniler.

Önerilen modüller: `ui/ui_font_cache`, `ui/ui_text_layout`, `game/fps_ui_theme`, `fps_hud_layout`.
Mevcut `ui_text_shaper` ile aynı metrik/UTF-8 algoritmaları ikinci kez yazılmaz.

## 3. GPU çizim yolu ve ölçekleme

Mevcut 540 yüksekliğindeki CPU bitmap HUD, büyük oyun metinlerini keskin çizmek için GPU glyph/UI batch yoluna taşınır.
Font atlası scene/init sırasında yüklenir; her kare bütün arayüzü CPU piksel dokusuna yeniden çizip yüklemek hedef mimari değildir.
Mevcut `UiCanvasPass`, RHI tamponları ve batch yaklaşımı kullanılır; FPS yalnız presenter/layout adaptörü sağlar.

- UI ekran uzayı ortografik Mat4 ile aynı RHI üzerinden çizilir; çözünürlük shader içine gömülmez.
- 1920x1080 tasarım referansı, framebuffer boyutu, pencere DPI ve kullanıcı metin ölçeği ayrı kavramlardır.
- 720p/1080p/1440p için layout sınıfları ve min/max boyutlar vardır; yalnızca tüm UI'ı küçültme uygulanmaz.
- Küçük pencerede bilgi satırları yeniden akar; birincil metin 16 fiziksel pikselin altına inmez.
- 640x360 için sade yerleşim kullanılır: can, mühimmat ve aktif tooltip öncelikli; ikincil skor/gürültü satırları menüye taşınabilir.
- Metin ölçeği başlangıç aralığı %100–%150; pencere/DPI ile birleşiminde kartlar ölçülen metne göre büyür.
- UI safe-area dış sınırı önerisi 1080p'de 32 px; kompakt profilde 12–16 px, widget iç boşluğu 12–20 px.
- Atlas örneklemesi linear; panel/simge kenarlarında piksel hizası ve alpha/premultiplication politikası açık olur.
- İndeks tipi/batch kapasitesi taşması kontrol edilir; 16-bit batch sınırı aşılırsa yeni batch açılır.
- Resize/DPI değişimi layout ve gerekli atlas seçimini yeniler; GPU kaynakları fence güvenli emekliye ayrılır.
- Geliştirici software/snapshot yolu varsa aynı layout verisini kullanır; kabul görüntüleri gerçek native GPU yolundan alınır.

## 4. Tipografi başlangıç ölçüleri

| Metin rolü | 1080p boyut | Ağırlık | Yerleşim |
| :--- | :--- | :--- | :--- |
| Sağlık ve mühimmat ana sayısı | 30–36 px | SemiBold | Sabit sayı kolonları, yüksek kontrast. |
| Silah adı ve ana durum | 22–24 px | SemiBold | Kart içinde tek başına; uzun metin ölçülür. |
| Tooltip eylemi | 24 px | SemiBold | Tuş rozeti ve eylem arasında en az 12 px boşluk. |
| HUD yardımcı etiketleri | 18–20 px | Regular | Birincil bilgiyle yarışmayan açık gri. |
| Menü başlığı | 36–42 px | SemiBold | Geniş üst boşluk ve ayrı alt açıklama. |
| Menü seçenekleri | 24–28 px | Regular/SemiBold | En az 44 px yüksekliğinde odaklanabilir satır. |
| NPC sağlık/hasar metni | 18–22 px | SemiBold | Arka plandan ayrılan gölge/outline. |

Satır yüksekliği yaklaşık font boyutunun 1,25–1,4 katı, metin blokları arası boşluk 8–16 px başlangıç aralığıdır.
Bu sayılar C kaynak literal'i değil `fps_ui.cfg` değerleridir; min/max ve pozitiflik şemayla doğrulanır.
Okunabilirlik kriteri ekran görüntüsünde yalnızca harf varlığı değil, gerçek fiziksel boyut ve metin kutusu sınırıdır.

## 5. Bütün FPS ekranlarının yerleşimi

| Bölge/ekran | Yenilenecek düzen |
| :--- | :--- |
| Sol alt oyuncu durumu | Büyük can sayısı/barı; armor ve duruş ayrı satır; gürültü kendi doğru etiketiyle. |
| Sağ alt silah kartı | Silah adı, büyük mevcut şarjör sayısı, küçük rezerv; reload aşaması/progress, net aktif slot. |
| Üst bölüm | Görev/oda bilgisi; skor/öldürme ikincil alanda, uzun kontrol metniyle aynı satıra sıkışmaz. |
| Merkez | Dinamik crosshair ve kısa hit marker; sürekli büyük açıklama metni yok. |
| Merkez altı | Tek hedefe ait keycap + etkileşim eylemi; gerektiğinde kilit/engel açıklaması. |
| NPC üstü | Görünür düşmanın can barı; sabit minimum okunur boyut, baş ankrajından güvenli uzaklık. |
| Duraklatma | Ayrı başlık, seçenek satırları, belirgin focus/hover/pressed, ayar/tuş/dil/metin ölçeği alanları. |
| Yenilgi/zafer | Sonuç, istatistik ve yeniden başlatma eylemi ayrı; arka plan hafif karartılır. |
| Hasar test alanı | Hedef canı, gerçek son hasar, reset eylemi ve test rolü; görev HUD'ıyla çakışmaz. |

Mevcut gürültü çubuğu stamina adı/renk varsayımıyla sunulmaz; oyun verisinin gerçek anlamı etikete bağlanır.
Bıçakta mermi sayacı/barı yerine yakın dövüş durumu ve kısa cooldown geri bildirimi gösterilir.
Tam silah adları ve reload çevirileri ölçülür; sabit X ofsetiyle bir sonraki metnin üstüne yazılmaz.
Kontrol listesi pause/yardım alanına taşınır; sahnede o an anlamlı action gösterilir.

## 6. NPC can barlarının GPU yoluna bağlanması

- Renderer, interpolasyonla gösterilen NPC pose'undan head socket veya profile ait head anchor alır.
- Aynı dünya view-projection ile clip uzayına çevrilir; `w <= 0`, near-plane dışı ve ekran dışı noktalar elenir.
- NDC→framebuffer→UI koordinat dönüşümü tek işlevdedir; UI mantıksal yüksekliği ile dünya pikseli karıştırılmaz.
- LOS ortak surface query'den gelir; duvar/kapı arkasındaki can barı görünmez.
- Varsayılan bütün görüşteki düşmanlarda gösterimdir; uzaklık/fade limiti config'de açıkça belirtilir.
- Çok hedefte barlar ekran bölgesine göre istiflenir, mesafe önceliği ve sınırlı yer değiştirme uygulanır.
- Can oranı `health/max_health` gerçek verisidir; max-health sıfırsa hatalı bölme yapılmaz, oran clamp edilir.
- Gerçek hasarda ana dolgu anında düşer; gecikmeli arka dolgu 150–300 ms içinde eski canı takip eder.
- Ölüm fade'i son hasarla başlar; despawn/restart eski handle'a ait barı temizler.
- HUD yalnız `fps_view_hud_draw_enemy_health` çağrısı eklenerek eski kamera/depth tamponuna bağımlı bırakılmaz.

## 7. Efektler ve erişilebilirlik

- Tooltip 120–180 ms giriş/çıkış; odak kaybında kısa ve tutarlı fade, UI zamanında yürür.
- Can kaybında dolgu animasyonu, kısa kenar vurgusu ve yönlü hasar göstergesi bulunur.
- Hit marker yalnız doğrulanmış damage event'te çıkar; duvara atış NPC vurulmuş gibi işaretlenmez.
- Kill marker ayrı kısa vurgu kullanır; çoklu saçma aynı ölüm için çok kez ekranı titreştirmez.
- Reload progress gerçek durum/marker ilerlemesine bağlıdır; iptal edilince temizlenir.
- Düşük mermi ve kilitli kapı renk yanında simge/metinle açıklanır; yalnız kırmızı/yeşile güvenilmez.
- Yazı için ince koyu outline/drop shadow; panel için sınırlı saydam dolgu ve yumuşak gölge kullanılır.
- Sürekli yanıp sönme ve okunurluğu azaltan chromatic/glitch filtreleri ana metne uygulanmaz.
- Reduced motion ayarı HUD kayması/pulse ve isteğe bağlı kamera sarsıntısını azaltır; zorunlu oyun bilgisi görünür kalır.
- Normal metinde 4,5:1, büyük metinde 3:1 kontrast hedefi tasarım kabul ölçütü olarak kullanılır.
- Parlak duvar, karanlık oda, namlu parlaması ve kırmızı hasar vignette'i altında okunurluk ayrı kontrol edilir.
- Menü klavye/fare odakları görünürdür; native pencere odağı kaybolduğunda takılı hover/pressed kalmaz.

## 8. Dil, binding ve durum yaşam süresi

- Metinler `LOCALE_KEY_*` üzerinden EN/TR kataloglarında; `{key}`, `{action}`, `{damage}`, `{health}` gibi named parametreler kullanılır.
- F10 ile dil değişimi pause dahil anında label, ölçüm, tooltip ve menü layout'unu geçersiz kılar.
- Tuş yeniden ataması tooltip keycap'ini ve yardım listesini aynı action verisinden günceller.
- UI cache anahtarı locale generation, font/atlas generation, metin ölçeği, DPI, içerik ve kullanılabilir genişliği içerir.
- Action ile UI zamanları ayrıdır; pause menü geçişi çalışırken dünyadaki reload/kapı zamanı ilerlemez.
- Bozuk UTF-8, eksik çeviri ve aşırı uzun metin güvenli sonuç üretir; metin byte ortasından kesilmez.
- Tamamlayıcı dosyalar: `fps_ui.cfg`, font asset manifesti, cook/provenance kaydı ve font lisansı.

## 9. Kabul için tasarım çıktıları

1. Aynı kamera/sahneyle eski ve yeni HUD karşılaştırma görüntüsü.
2. EN/TR normal oyun, NPC çatışması, tooltip, reload, pause, zafer ve yenilgi görüntüleri.
3. 640x360, 1280x720, 1920x1080, 2560x1440 ve tek sayılı 641x361 boyut kontrolü.
4. %100/%125/%150/%200 DPI ile %100/%125/%150 metin ölçeği kombinasyonlarının temsilî matrisi.
5. Metin bounds/safe area/çakışma raporu; kasıtlı bar dolgu/arka plan kesişimleri whitelist yerine widget ilişkisiyle ayrılır.
6. Gerçek oyuncu okuma kontrolü: Türkçe glif, sayı ayrımı, tooltip eylemi ve tuş rozeti rahat okunur.
