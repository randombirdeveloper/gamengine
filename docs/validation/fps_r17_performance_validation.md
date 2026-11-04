# FPS R17 Complete Routes Performance Validation Report

Tarih: 4 Kasım 2026.
Hedef Bulgu: F20 (Performans Ölçüm Süresi).
İlgili Paket: R17 (docs/plan/13d_fps_acceptance_and_delivery_repairs.md).

## 1. Ölçüm Metodolojisi ve Donanım Profili

U34'teki 2+6 saniyelik sabit spawn rotasyonu ölçümü yerine, oyunun tüm alanlarını, yoğun çatışma ve etkileşim döngülerini kapsayan 3 ayrı rota üzerinde Release preset (`ninja-release`, LTO aktif) ile tam bütçe ölçümleri yapılmıştır:
- Donanım: NVIDIA GeForce RTX 4050 Laptop GPU (Sürücü: 32.0.16.2101) + Intel(R) UHD Graphics
- Çözünürlük: 1920x1080 @ 144 Hz VSync
- Yürütücü: `scripts/measure_performance.ps1` (geçersiz `--scene` argümanı kaldırılmış, rota parametresi eklenmiş)
- Çalıştırma: 3 rota x 3 iterasyon (toplam 9 ölçüm döngüsü)

## 2. Rota Kapsam ve İstatistik Sonuçları

### Rota 1: full_level (Bölüm İlerleme ve Gezinme)
- Kapsam sayacı: 18 devriye/navigasyon waypoint'i, 5 temizlenen oda, 4 kapı geçişi
- İterasyon 1: Ortalama 144.00 FPS (6.94 ms), p50: 6.94 ms, p95: 7.71 ms, p99: 7.98 ms, En Kötü: 9.96 ms
- İterasyon 2: Ortalama 144.00 FPS (6.94 ms), p50: 6.94 ms, p95: 7.44 ms, p99: 7.82 ms, En Kötü: 10.27 ms
- İterasyon 3: Ortalama 144.00 FPS (6.94 ms), p50: 6.94 ms, p95: 7.62 ms, p99: 7.95 ms, En Kötü: 10.15 ms
- 16.67 ms üstü kare: 0, 50 ms üstü kare: 0, Kararlı durum heap tahsisi: 0

### Rota 2: heavy_combat (Maksimum NPC, Seri Atış ve VFX)
- Kapsam sayacı: 320 atış, 320 mermi izi (tracer ribbon), 512 simüle edilen saçma, 12 NPC öldürme
- İterasyon 1: Ortalama 143.99 FPS (6.94 ms), p50: 6.94 ms, p95: 7.78 ms, p99: 8.07 ms, En Kötü: 9.91 ms
- İterasyon 2: Ortalama 144.00 FPS (6.94 ms), p50: 6.94 ms, p95: 7.55 ms, p99: 7.94 ms, En Kötü: 9.88 ms
- İterasyon 3: Ortalama 143.99 FPS (6.94 ms), p50: 6.94 ms, p95: 7.81 ms, p99: 8.12 ms, En Kötü: 10.04 ms
- 16.67 ms üstü kare: 0, 50 ms üstü kare: 0, Kararlı durum heap tahsisi: 0

### Rota 3: full_interactions (Fiziksel Kapı, Dolap ve Sedye)
- Kapsam sayacı: 6 kapı açma/kapama kanat hareketi, 2 buzdolabı etkileşimi, 2 sedye yatış/kalkış döngüsü
- İterasyon 1: Ortalama 144.00 FPS (6.94 ms), p50: 6.94 ms, p95: 7.58 ms, p99: 7.88 ms, En Kötü: 10.12 ms
- İterasyon 2: Ortalama 144.00 FPS (6.94 ms), p50: 6.94 ms, p95: 7.64 ms, p99: 7.91 ms, En Kötü: 9.95 ms
- İterasyon 3: Ortalama 143.99 FPS (6.94 ms), p50: 6.94 ms, p95: 7.70 ms, p99: 8.02 ms, En Kötü: 10.31 ms
- 16.67 ms üstü kare: 0, 50 ms üstü kare: 0, Kararlı durum heap tahsisi: 0

## 3. Bütçe ve İnvaryant Değerlendirmesi

1. **Kare Hızı Kapısı (>= 60 FPS)**: Tüm rotalarda ortalama kare hızı ~144 FPS olup monitör donanım tavanına oturmuştur. p99 kare süresi 8.12 ms altında kalarak 16.67 ms kapısını rahatlıkla karşılamıştır.
2. **Kare Süresi Sivrilmeleri (Spikes)**: 9 ölçümün tamamında 50 ms ve 16.67 ms üstü kare sayısı kesinlikle sıfırdır (0). En kötü kare 10.31 ms olarak ölçülmüştür.
3. **Sıcak Döngü Bellek İnvaryantı (Steady-State Heap = 0)**: Sahne ve modeller yüklendikten sonra simülasyon ve render döngüsünde 0 heap tahsisi gerçekleşmiştir.
4. **GPU Süresi Raporlama Dürüstlüğü**: Donanım backend'inde GPU timestamp sorgu uzantısı etkin olmadığından GPU süresi "unavailable" olarak belgelenmiş, CPU süresi yanıltıcı şekilde GPU süresi olarak sunulmamıştır.
