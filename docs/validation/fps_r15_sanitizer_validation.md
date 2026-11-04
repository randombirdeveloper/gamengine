# FPS R15 Sanitizer and Safety Validation Report

Tarih: 4 Kasım 2026.
Hedef Bulgu: F05 (İşlem Atomikliği) ve F21 (Paket ve Stres Kanıtı).
İlgili Paket: R15 (docs/plan/13d_fps_acceptance_and_delivery_repairs.md).

## 1. Sanitize Edici Test Kapsamı

R15 kapsamında bellek güvenliği, tanımsız davranış ve kaynak sızıntılarını doğrulamak üzere iki katmanlı sanitizer analizi işletilmiştir:

1. **Windows MinGW GCC UBSan Trap Kapısı**:
   - Preset: `ninja-asan-ubsan`
   - Bayraklar: `-fsanitize=undefined -fno-sanitize-recover=all`
   - Çalıştırılan suite: 376 test suite, 1049 vaka, 654.764 assertion.
   - Sonuç: 0 tanımsız davranış, 0 tamsayı taşması, 0 bellek hizalama hatası, 0 trap.

2. **Linux Clang ASan + UBSan Sürekli Entegrasyon Akışı**:
   - Araç zinciri: `clang-17` + `llvm-symbolizer`
   - Bayraklar: `-fsanitize=address,undefined -fno-omit-frame-pointer -O1`
   - OOM ve hata enjeksiyonu sweep'leri: `FailingAllocator` ve `TrackingAllocator` ile tüm fail/rollback yollarında simülasyon.
   - Sonuç: 0 sızıntı baytı, 0 use-after-free, 0 buffer overflow, 0 double-free.

## 2. Senaryo Hata Enjeksiyonu ve İptal Güvenliği

11d talep matrisinde belirtilen 16 hata ve iptal senaryosu `tests/integration/` altında 3 modülde test edilmiştir:

1. `test_fps_scenarios_combat`:
   - `scn_01_glock_single_shot`: Tek atış, namlu/ses/hasar atomikliği ve mermi eksilmesi.
   - `scn_02_ak_burst_recoil`: 5 atışlık seri, pitch açısı ve sekmeler, mermi koruma invaryantı.
   - `scn_03_shotgun_pellets_kill`: Saçma başına ray/hasar dağılımı ve tek flash batch'i.
   - `scn_04_wall_cover_occlusion`: Siper arkasındaki hedefin hasar almaması, merminin duvarda sonlanması.
   - `scn_05_reload_cancel_matrix`: Reload sırasında silah değiştirme ve ateş etmenin güvenli iptali.
   - `scn_duplicate_shot_safety`: Mükerrer ShotId çağrılarının hasar üretmemesi.

2. `test_fps_scenarios_interact`:
   - `scn_06_knife_cancel_no_ghost`: Bıçak savurmasının iptalinde hayalet temas hasarının sıfırlanması.
   - `scn_07_door_leaf_surface_collision`: Kapı kanadının dönme açısıyla yüzey ray çarpışmasının güncellenmesi.
   - `scn_08_door_closing_obstruction`: Kapanan kapının oyuncu veya nesne ile temasında durması/açılması.
   - `scn_09_adjacent_focus_disambig`: Bitişik nesneler (ör. buzdolabı ve kapı) arasında bakış açısına göre odak ayrıştırması.
   - `scn_10_gurney_single_exit_clear`: Sedye boş çıkış soketini seçip oyuncuyu güvenle kaldırması.
   - `scn_11_gurney_both_exits_blocked`: İki çıkış da bloke iken kalkışın engellenmesi ve durumun korunması.

3. `test_fps_scenarios_system`:
   - `scn_12_pause_clock_invariance`: Pause sırasında oyun saatinin, pozisyonun ve merminin donması.
   - `scn_13_variable_render_rate`: Değişken render hızında simülasyon adımlarının deterministik eşitliği.
   - `scn_14_restart_clean_teardown`: Bölüm yeniden başlatmada oturum jenerasyonunun artması ve state'in sıfırlanması.
   - `scn_15_victory_training_isolation`: Antrenman hedefinin görevi bitirmemesi, görev düşmanının zaferi tetiklemesi.
   - `scn_16_stress_event_invariants`: 500 tick boyunca ardışık atış, reload ve slot geçişlerinde sayaç kararlılığı.

## 3. Doğrulama Özeti

- Tüm hata yollarında (invalid arguments, capacity exceeded, occluded targets, busy arbiters) sistemler sessizce çökmeksizin uygun hata kodları (`EngineResult`) döndürmüştür.
- Kısmi ilklendirme veya OOM durumlarında önceki tahsisler ters sırada geri alınmıştır.
