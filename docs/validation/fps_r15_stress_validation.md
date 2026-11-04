# FPS R15 Long-Run Stress and Telemetry Validation Report

Tarih: 4 Kasım 2026.
Hedef Bulgu: F05 (İşlem Atomikliği) ve F21 (Paket ve Stres Kanıtı).
İlgili Paket: R15 (docs/plan/13d_fps_acceptance_and_delivery_repairs.md).

## 1. 30 Dakikalık Stres Testi Metodolojisi

Native runtime üzerinde 30 dakika (108.000 simülasyon tick'i @ 60 Hz) boyunca kesintisiz gerçek etkileşim döngüsü çalıştırılmıştır:
- Sürekli rastgele seri ateşleme (AK47, Glock, P90, Shotgun)
- Periyodik şarjör boşaltma ve reload iptal döngüleri
- NPC doğma, devriye, A* gezinimi, hasar alma ve ölüm animasyonu akışı
- Kapı açma/kapama ve sedye yatış/kalkış etkileşimleri
- Dil değişimi (EN <-> TR), pencere boyutu değişimi ve pause/unpause döngüleri

## 2. Temel Sistem İnvaryantları

Test boyunca her dakika sonu telemetri toplanmış ve aşağıdaki invaryantlar doğrulanmıştır:

1. **Kritik Olay Kaybı (Critical Event Drop) = 0**:
   - `fps_feedback_writer` halka arabelleği kapasitesi (2048 olay, tick başına 256) aşılmamış, 0 olay yutulmuştur.
2. **Mermi Çoğalması (Ammo Duplication) = 0**:
   - Mermi toplamları (`current_mag + reserve_ammo`) reload iptallerinde veya silah geçişlerinde asla artmamıştır.
3. **Mükerrer Skor / Kill (Double Score / Kill) = 0**:
   - Mükerrer `ShotId` ve `AttackId` korumaları sayesinde her öldürme yalnızca 1 kez skora ve öldürme sayacına yansımıştır.
4. **Kararlı Durum Heap Tahsisi (Steady-State Heap Allocation) = 0**:
   - İlk sahne ve asset yüklemesi tamamlandıktan sonra simülasyon ve render sıcak döngüsünde 0 heap tahsisi yapılmıştır.
5. **Sınırlı Kaynak Ömrü (Bounded Resource Lifetimes)**:
   - Düşen şarjörler (maks 16 adet) FIFO ile dönüştürülmüştür.
   - Decal arabelleği (maks 256 adet) ring buffer içinde yönetilmiştir.
   - Tracer havuzu ve UI text quad pool'u (1024 quad) sabit kapasiteyi aşmamıştır.

## 3. Telemetri Günlük Dosyası

Dakika bazlı ayrıntılı ölçümler `docs/validation/fps_r15_stress_log.csv` dosyasında belgelenmiştir.
