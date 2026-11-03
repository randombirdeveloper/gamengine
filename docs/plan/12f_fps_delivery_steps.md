# U32–U35: Bütünleşik Kabul ve Paket Teslimi

Üst rehber: [12_fps_implementation_guide.md](12_fps_implementation_guide.md).
Ön koşul: U31. Ayrıntılı kabul ölçütleri: [11d](11d_fps_validation_delivery.md).
Bu adımlarda bulunan hata ilgili U paketinin sorumluluğunda düzeltilir; kabul eşiği düşürülmez.

## U32 — Bütünleşme, iptal ve kaynak güvenliğini kapat

**Dosyalar:** `tests/integration`, `fixture_fps_scenario`, allocation/event telemetry, progress kaydı; gerektiğinde hatanın sahibi modül.

1. 11d'deki 15 bütünleşme senaryosunu U07 runner'ında otomatikleştir; deterministik gameplay ve olay sonuçlarını doğrula.
2. Her reload/knife/door/gurney aşamasında pause, death, focus loss, slot change ve restart kombinasyonlarını çalıştır.
3. Audio/VFX/HUD tüketicilerinin yavaş/çoklu render altında her olayı bir kez işlemesini test et.
4. Maksimum NPC/iz/tracer/voice ve ring wrap koşullarında kritik olay kaybı, ammo çoğaltma ve double score'u ara.
5. Bütün allocating yeni modüllerde OOM/acquire/backend hata noktalarını sweep et; sıfır leaked byte/blok doğrula.
6. Native 30 dakika stres yap; heap allocation sayısı, havuz watermark'ı, asset refcount ve GPU retirement büyümesini kaydet.
7. Windows UBSan trap ve Linux Clang ASan+UBSan kontrollerini ayır; Windows sonucunu ASan kanıtı olarak etiketleme.

**Çıkış:** uzun oturumda kaynaklar sınırlı; cancel/reset yolları ve bütün testler yeşil, kritik event-drop sıfır.
**Commit:** `test(fps): verify combined gameplay cancellation and resource safety`.

## U33 — Gerçek GPU ve ses kanıtlarını üret

**Bağımlılık:** U32. **Dosyalar:** `scripts/validate_fps_visuals.ps1`, capture senaryoları ve `docs/validation` kanıt manifesti.

1. Mevcut script'in BMP bütünlüğü/varyant ayrımı kontrolünü koru; U07 senaryo/tick seçimini kullanacak genişletmeyi ekle.
2. Her firearm için idle/fire/hit/reload ve bıçakta windup/active/recovery karelerini sabit zamanlarda al.
3. Kapı için grasp/yarım/tam açı, buzdolabı içi ve sedye lowering/lying/rising karelerini kaydet.
4. NPC can barı/LOS, texture/skin pose ve Türkçe UI için referans görüntü farklarını toleranslı karşılaştır.
5. Hareketi tek kareyle kabul etme; knife/reload/door/fridge/gurney için kısa normal runtime videosu ekle.
6. Snapshot mute davranışını koru; beş silah, reload, bıçak ve etkileşim seslerini gerçek aygıt oturumunda dinle/kaydet.
7. Mock PCM testiyle gerçek ses kaydının aynı build/settings/asset sürümünden olduğunu manifestte eşleştir.

**Çıkış:** 11d talep matrisinin her satırı görsel/işitsel kanıta bağlı; dosya varlığı sanatsal doğruluk yerine sayılmıyor.
**Commit:** `test(fps): record native visual and audible acceptance evidence`.

## U34 — Tam rota ve yoğun çatışma performansını kabul et

**Bağımlılık:** U33. **Dosyalar:** `scripts/measure_performance.ps1`, U07 rota senaryoları, frame/pass/heap telemetry ve performans raporları.

1. Önce aynı donanım/driver üzerinde Release build al; VSync ve config profilini ölçüm kaydında sabitle.
2. Mevcut benchmark'ın spawn-rotation kapsamını doğrula; tam rota/çatışma seçimi için U07 girdilerini script'e ayrıca bağla.
3. Yeni seçenekler uygulandıktan sonra rota başına 10 saniye ısınma + üç adet 60 saniye ölçüm çalıştır.
4. Rotalar: normal tüm bölüm, yoğun seri ateş/çok NPC ve bütün etkileşimleri kullanan rota.
5. Ham CSV'den FPS, p50/p95/p99, worst frame, 16,67/50 ms üstü sayıları çıkar; CPU/GPU sürelerini ayrı belirt.
6. Scene load sonrasında update/render OS heap sayısının sıfırını ölç; font shaping/GPU upload dahil et.
7. 11d referans donanım eşiği sağlanmıyorsa en pahalı pass/algoritmayı düzelt, ilgili görsel ve davranış testlerini yeniden çalıştır.
8. Alt/orta/yüksek kalite profilleri gerekirse config ile tanımla; iz/tracer görünürlüğünü kullanıcının istediği geri bildirimi yok edecek şekilde azaltma.

Mevcut script'in doğrulanmış parametre örneği aşağıdadır; bu hali tam rota oynatımı eklenmiş demek değildir:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/measure_performance.ps1 -Preset ninja-release -Width 1920 -Height 1080 -WarmupSeconds 10 -MeasureSeconds 60 -Iterations 3
```

**Çıkış:** her rota için ham/özet sonuç var ve tanımlı referans donanımda 60 FPS/p99 16,67 ms/50 ms üstü sıfır kapısı geçmiş.
Eşik geçmezse U34 açık kalır; düşük sonucu yalnız raporlamak U35'e geçme koşulunu sağlamaz.
**Commit:** `perf(fps): validate full-route combat and interaction frame budgets`.

## U35 — Editör, paket ve nihai kabulü tamamla

**Bağımlılık:** U34 eşikleri ve bütün talep matrisi geçmeli. **Dosyalar:** `BuildService`, packaging testleri, asset manifestleri, progress ve `PROJECT_MEMORY.md`.

1. Debug, Release ve sanitizer preset'lerinde ilgili Ninja/CTest kapılarını çalıştır; shader SPIR-V/source eşleşmesini doğrula.
2. Oluşturulan editör çalıştırıcısında `--self-test` ve `--self-test-native-fps` çalıştır.
3. Cook/import değişiklikleri için `--self-test-blender`, self-contained paket için `--self-test-package` çalıştır.
4. BuildService'in yeni font/texture/clip/rig/ses/config/license bağımlılıklarını paketlediğini dependency manifestiyle sınayarak kontrol et.
5. Paketi temiz bir çalışma dizinine çıkar; kaynak repo/Blender/masaüstü asset'lerine erişmeden başlat ve test rotasını oyna.
6. Editor native Game ile standalone aynı scene/settings altında aynı atış, NPC ve etkileşim sonucunu vermeli.
7. `11d` talep matrisini evidence kaydıyla kapat; eksik sanatsal kabulü yeşil unit testle örtme.
8. `10_fps_runtime_delivery.md` ve `PROJECT_MEMORY.md` dosyalarını yalnız uygulanmış/kanıtlanmış sonuçlarla güncelle.
9. Kullanıcı autosave diff'ini koru; yalnız görevin dosyalarını stage et, son commit ve repo durumunu raporla.

**Çıkış:** bütün özgün talepler paket üzerinde çalışıyor; tüm kanıtlar, performans ve test sonuçları build kimliğiyle eşleşiyor.
**Commit:** `feat(fps): deliver verified combat animation interaction and UI polish`.

## Son teslimde kullanıcıya verilecekler

- Çalışan paket yolu ve build commit'i.
- Hangi taleplerin nasıl değiştiğini anlatan kısa sonuç listesi.
- Görsel/işitsel örnekler ve tam talep kabul matrisi bağlantısı.
- Debug/Release/sanitizer/editör/paket test sonuçları; test edilen donanımda gerçek performans sınırları.
- Kalan bir sorun varsa somut etkisi ve yeniden üretimi; eksik iş varsa bütün teslim “tamamlandı” olarak sunulmaz.
