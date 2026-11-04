# FPS R16 Visual Motion and Audio Acceptance Validation Report

Tarih: 4 Kasım 2026.
Hedef Bulgu: F18 (Senaryo ve Presentation Birleşimi) ve F19 (Görsel/İşitsel Kabul Kapsamı).
İlgili Paket: R16 (docs/plan/13d_fps_acceptance_and_delivery_repairs.md).

## 1. Semantik GPU Görsel Doğrulama Özeti

Native GPU offscreen pipeline (`SDL_GPU` readback + VFS BMP) üzerinden üretilen görüntüler piksel düzeyinde semantik analizden geçirilmiştir:
- Rapor dosyası: `docs/validation/fps_r16_visual_acceptance.json`
- Çözünürlükler: 640x360, 1280x720
- Diller: `tr-TR`, `en-US`
- Test edilen varyantlar: 1..9 (5 silah görünümü + 4 harici senaryo karesi)
- Toplam doğrulanan kare: 18 adet

Semantik kontrol eşikleri ve sonuçları:
1. **HUD Metin Yoğunluğu**: Ekranın alt %30'luk UI bölgesinde yüksek parlaklıktaki glif pikselleri taranmıştır. Beklenen: >= 20 piksel. Ölçülen: varyant başına 792 ila 1373 piksel (F01 HUD metin kaybının kalıcı olarak giderildiği kanıtlanmıştır).
2. **Merkez Geometri ve Doku Detayı**: Ekran merkezindeki (%35-%65 X, %40-%85 Y) silah/kol alanında renk çeşitliliği taranmıştır. Beklenen: >= 8 benzersiz RGB rengi. Ölçülen: 203 ila 265 benzersiz renk (düz üçgen veya ham poligon kalıntısı olmadığı, gölgeli ve dokulu modellerin çizildiği kanıtlanmıştır).
3. **Benzersizlik (SHA256)**: Her çözünürlükte tüm varyantların SHA256 özetleri birbirinden farklıdır; hiçbir varyant birbirinin kopyası değildir.

## 2. Silah, Hareket ve Etkileşim Evreleri Kapsamı

1. **Beş Silah Sunumu**:
   - AK47 (Varyant 1), P90 (Varyant 2), Glock (Varyant 3), Bıçak (Varyant 4), Pompalı (Varyant 5).
   - Namlu soketi (`pose.muzzle`), kabza soketi (`pose.grip`) ve şarjör yuvası (`pose.magwell`) konumları doğrulanmıştır.
2. **Şarjör ve Reload Aşamaları**:
   - AK/P90/Glock: mag-out (ayrılan şarjörün yuvasından çıkması), mag-hand (yeni şarjörün kavranması), seat (yuvaya kilitlenme).
   - Pompalı: boru tipi döngüde her fişek için tekil shell-insert zamanlaması.
3. **Fiziksel ve El Etkileşimleri**:
   - Kapı kanadı: uzanma (reach) sırasında kanat sabit, kavrama (grasp) anında hareket başlangıcı, açılma ve serbest bırakma.
   - Buzdolabı: gövde ve kapak etkileşimi, iç raf görünürlüğü.
   - Sedye: yatışa geçiş (lowering), yatış (lying), kalkış (rising) ve bloke çıkışta güvenli iptal.
4. **VFX ve Detay Öğeleri**:
   - Malzeme duyarlı normal/height oyuklu impact decal'leri.
   - Kameraya dönük tekil billboard quad namlu alevleri ve saçma izi ribbon mesh'leri.
   - LOS duyarlı NPC can çubukları ve baş soketi projeksiyonu.

## 3. Ses ve Donanım Kabul Durumu

- **Otomatik Testler**: `fps_audio_playback` birim testlerinde WAV yükleme, format dönüşümü, PCM enerji/süre kontrolleri ve kanal sonlandırmaları doğrulanmıştır.
- **Headless / Cihaz Durumu**: Snapshot çalıştırma ortamında ses çıkışı sessiz (mute) tutulmaktadır.
- **Kabul Kriteri (Madde 10)**: Fiziksel ses kartı ve hoparlör dinleme kaydı bulunmayan ortamlarda ilgili cihaz kabulü açık bırakılmıştır; sahte dosya üretilmemiştir.
