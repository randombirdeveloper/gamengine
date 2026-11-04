# R15–R18: Gerçek Kabul, Performans ve Paketleme

Üst plan: [13](13_fps_gap_closure_plan.md). Ön koşul: R14.
Eski U32–U35 kanıtları silinmez; kapsamı doğru etiketlenir ve aşağıdaki eksikler yeni build ile tamamlanır.

## R15 — Bütünleşik hata, iptal, session ve kaynak güvenliği

**Bulgu:** F05/F21. **Dosyalar:** integration suite, ortak senaryo runner, allocation/event/GPU telemetri ve CI çıktıları.

1. 11d'nin 15 senaryosunu module girişlerinden otomatik sür; saf helper testleriyle sınırlama.
2. Reload/knife/hand/gurney'in bütün evrelerinde pause/death/switch/focus loss/restart/unload birleşimlerini çalıştır.
3. Max NPC/pellet/voice/decal/tracer koşulunda min event budget, yavaş tüketici ve çoklu substep ile kritik kayıp ara.
4. Duplicate ShotId/AttackId/marker, stale target/session ve slot reuse için ammo/health/score invariants assert et.
5. Yeni allocating modüllerin her init/acquire/OOM ve GPU/backend failure yolunda rollback/zero-leak doğrula.
6. Yerel Windows UBSan trap ile Linux Clang ASan+UBSan sonuçlarını ayrı sakla; CI URL/run ID, commit ve ham log ekle.
7. Native runtime'da en az 30 dakika gerçek seri ateş/reload/NPC doğma-ölümü/hinge/gurney/locale/resize stresi çalıştır.
8. Her dakika heap allocation/live bytes, pool watermark/overflow, asset refcount, active voice, GPU buffer/texture/retirement sayısını yaz.
9. Stres sırasında gelişigüzel sleep'li unit test kurma; deterministik test saati ve gerçek runtime stresini ayrı tut.

**Kapanış:** kritik event drop=0, ammo çoğalması=0, double score=0; steady-state heap=0; kaynak sayısı zamanla sınırsız artmıyor.
**Kanıt:** commit/hash/scene/seed bağlı ham stress CSV + sanitizer log + doğrulama özeti.
**Commit:** `test(fps): prove runtime cancellation and bounded resource lifetimes`.

## R16 — Semantik görüntü, hareket videosu ve gerçek ses kabulü

**Bağımlılık:** R15. **Bulgu:** F18/F19. **Dosyalar:** `validate_fps_visuals.ps1`, R03 senaryoları, evidence manifest ve referans görüntüler.

1. BMP header/dimension/hash kontrolünü koru; bunun üstüne feature region ve toleranslı referans farkı testini ekle.
2. UI için gerçek glyph/label varlığını, NPC için insan silueti/skin pose'u sınayan içerik kontrolleri kur; panel-only/triangle görüntüyü kırmızı yap.
3. Beş silah idle/fire/hit; AK/P90/Glock mag-out/mag-hand/seat; SPAS shell-insert; knife windup/active/recovery karelerini yakala.
4. Door/fridge reach/grasp/half-open/full/release; fridge içi; gurney lowering/lying/rising ve blocked-exit karelerini yakala.
5. Tracer sonu/flash socket/decal kenar-normal-height/health bar LOS ve Türkçe font için ayrı yakın plan görüntü ekle.
6. EN/TR, hedef çözünürlükler ve text-scale profilleriyle test et; kabul toleransını hatalı yeni görüntüye uydurmak için baseline yenileme.
7. Knife/reload/door/fridge/gurney için normal runtime kısa video üret; kamera/tick girişi ve başlangıç/temas/bitiş anını manifestte işaretle.
8. Snapshot mute kalsın. Gerçek aygıtta beş silah/reload/knife/interaction/ambience birlikte dinle ve ses kaydı dosyasına bağla.
9. Kaynak WAV/mixer output rate, PCM energy/süre testi ve gerçek ses kaydı aynı binary/settings/asset kimliğiyle eşleşsin.
10. Dosya üretemeyen ortamda ilgili kabulü açık bırak; test geçti diye video/ses varmış gibi kayıt yazma.

**Kapanış:** 11d talep matrisinin her satırında otomatik test ve gerekli gerçek görüntü/video/ses bağlantısı mevcut.
**Kanıt:** full build ID/hash + senaryo/tick/locale/camera + asset/config hash + cihaz/driver + dosya SHA256.
**Commit:** `test(fps): record semantic visual motion and device-audio acceptance`.

## R17 — Tam rota ve yoğun çatışma için gerçek frame/heap ölçümü

**Bağımlılık:** R16. **Bulgu:** F20. **Dosyalar:** `measure_performance.ps1`, R03 route runner, frame/pass/heap telemetri.

1. Script'e gerçek senaryo seçimi ekle; parser/schema/invalid-option testini aynı pakette getir. Var olmayan CLI seçeneğini belgede çalıştırma.
2. Üç rota üret: normal bütün bölüm, maksimum izinli NPC/seri atış/iz yoğunluğu, bütün door/fridge/gurney etkileşimlerini kullanan rota.
3. Başlangıç snapshot'ını döndürmeyi rota sayma; waypoint/action/feature counters ile her rotanın gerçekten geçtiğini doğrula.
4. Aynı donanım/driver/çözünürlük/kalite/VSync ve Release build hash'iyle rota başına 10 saniye warmup + 60 saniye ölçüm ×3 yap.
5. Ham CSV: interval/work, simülasyon/animasyon/VFX/UI/submit, GPU timestamp varsa GPU süreleri, draw/upload/pool/heap sayaçları.
6. GPU timestamp desteği yoksa unavailable yaz ve CPU/present süresini GPU süresi diye sunma; zorunlu heap sayacını null bırakma.
7. Ortalama FPS, p50/p95/p99, worst, 16,67 ms ve 50 ms üstü sayıları ham CSV'den üret.
8. Referans donanım kapısı her rota için ortalama ≥60 FPS, p99 ≤16,67 ms ve 50 ms üstü sıfır; scene load sonrası update/render heap=0.
9. VSync altında ortalamanın monitör tavanına yaslandığını belirt; gerçek iş süresi ve mümkünse VSync kapalı tanı koşusuyla maliyeti ayır.
10. Başarısız kapıda en pahalı pass/sorguyu düzelt, etkilenen görsel/hasar testini yeniden çalıştır; geri bildirimi görünmez yaparak hız kazanma.

**Kapanış:** dokuz adet 60 saniyelik ölçüm ve üç rotanın coverage kaydı var; eski 2+6 saniye spawn_rotation raporu karşılaştırma olarak kalır.
**Commit:** `perf(fps): measure complete routes with frame and heap budgets`.

## R18 — Kaynak bağımlılığı doğrulanmış paket ve nihai eşitlik

**Bağımlılık:** R17 ve açık P0/P1 kabul maddesinin kalmaması. **Bulgu:** F21/F22. **Dosyalar:** BuildService, package/editor testleri, manifest/progress/memory.

1. BuildService için start scene→settings→asset→texture/rig/clip/font/audio/shader/license bağımlılık kapanışını çıkar.
2. Manifestte referans verilen bütün runtime girdilerinin paket içinde bulunduğunu hash ve asset ID ile doğrula; yalnız eski OBJ listesine bakma.
3. Üretim cook dosyalarını paketle; source Blender/script/test fixture/ham geliştirme telemetry'sini runtime gereksinimi yapma.
4. Shader source/SPIR-V ve cooker/provenance eşleşmesini doğrula; paketin manifesti executable hash ve commit'i taşısın.
5. Debug/Release/Windows UBSan ve Linux ASan kapılarını son kaynak sürümü için sakla; sonradan değişen asset'i eski test raporuna bağlama.
6. Editör `--self-test`, `--self-test-native-fps`, `--self-test-blender`, `--self-test-package` komutlarını gerçek oluşturulan executable'da çalıştır.
7. Paketi temiz bir dizine çıkarıp farklı çalışma dizininden başlat; repo/masaüstü kaynaklarına erişmeden R03 tam test rotasını sür.
8. Aynı scene/settings/seed altında editör native Game ve standalone ammo/health/score/interaction/event digest'lerini karşılaştır.
9. Tek variant 5 BMP boyutuyla paket kabulü verme; font/gerçek rig/reload/door/fridge/gurney/marker ve cihaz sesi paket üzerinde doğrulansın.
10. Autosave/user telemetry paket dışında kalsın; kullanıcıya ait worktree dosyasını stage/restore etme.
11. Progress'te her R için kod/runtime/kabul sütununu kapat; 10/12/13 belge ve PROJECT_MEMORY sonuçlarını gerçek kanıtlarla eşitle.

**Kapanış:** paket kaynak repo olmadan çalışıyor; aynı build tüm özgün talepleri, performans ve kaynak kapılarını geçiyor.
**Commit:** `feat(fps): deliver evidence-backed standalone FPS polish`.

## Teslim artefaktları

- Paket executable yolu, full commit ve SHA256; bağımlılık/provenance manifesti.
- F01–F22 → R → U → test → kanıt bağlantı tablosu; açık madde varsa açıkça belirtilir.
- Gerçek görüntü/video/ses örnekleri ve referans donanımda üç rota ölçümü.
- Debug/Release/sanitizer/editör/paket test log'ları; 30 dakika stres ve sıfır heap/kritik event-drop sonuçları.
