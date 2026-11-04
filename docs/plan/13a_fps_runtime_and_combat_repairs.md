# R00–R04: Kabul Temeli, Görünür HUD ve Hasar Güvenliği

Üst plan: [13](13_fps_gap_closure_plan.md). Bulgular: [F01–F22](../validation/fps_plan_audit_2026-11-04.md).
Dosya/API adlarından mevcut olanlar değişim noktasıdır; yeni isim önerileri oluşturulmadan var kabul edilmez.

## R00 — Gerçek başlangıç ve yeniden açılan kabul kaydı

**Bağımlılık:** yok. **Bulgu:** F19–F21. **Dosyalar:** progress, acceptance, memory, senaryo metadata.

1. `747e620` denetimini referans al; güncel HEAD/worktree/executable/config/asset hash'lerini yeni koşuya kaydet.
2. Eski U durumlarını “kod testi geçti / runtime açık / kabul açık” olarak ayır; geçmiş commit sonuçlarını silme.
3. F01 yazısız HUD ve F02 üçgen NPC için aynı variant 6/720p/TR sahnesini yeniden üret.
4. `fps_gap_closure_progress.md` dosyasına R00–R18 satırlarını ve açık bulgu kimliklerini aç.
5. U33'te video/ses yoksa işitsel/hareket kabulünü; U34'te spawn ölçümünü tam rota kabulünden ayır.
6. İlk talep matrisini test adı ve kanıt türüyle doldur; henüz olmayan dosyaya başarılı sonuç yazma.

**Kapanış:** hangi iddianın kod, içerik veya kanıt eksiği olduğu açık; bütün bulgular bir R sahibine bağlı.
**Commit:** `docs(fps): reopen acceptance gates from implementation audit`.

## R01 — Native GPU HUD yazılarını geri getir

**Bağımlılık:** R00. **Bulgu:** F01. **Dosyalar:** `fps_ui_renderer`, `ui_widget_tree`, UI integration testleri.

1. Üretim font fixture'ıyla `fps_ui_renderer_prepare` üzerinden sağlık ve ammo metin widget'ı bekleyen kırmızı test ekle.
2. `add_text` için daima geçerli yerel widget index al; caller `out_idx` istemiyorsa yerel çıktıyı yine kullan.
3. Gölge çağrısına da geçerli çıktı ver; `create_text_direct` sözleşmesini sessizce gevşeterek hatayı gizleme.
4. `build_*` helper'larını fallible yap; widget/shape/canvas hataları prepare→frame→module sınırından yayılsın.
5. Unit testte yalnız toplam draw/quad sayısına bakma: metin widget türü, doğru font texture'ı ve boş olmayan glyph quad'ı ara.
6. Variant 6/TR/720p native görüntü al; sağlık/ammo okunuyor mu gözle kontrol et, panel-only görüntüyü başarısız say.

**Test:** gölge açık/kapalı, eksik font, kapasite/OOM, Türkçe çok baytlı metin, gerçek glyph texture binding.
**Kapanış:** F01 görüntüsündeki yazı kaybı giderildi. Localization, ölçek ve sıcak döngü kabulü R13/R14'te sürer.
**Commit:** `fix(ui): propagate text widget outputs and native HUD failures`.

## R02 — Atış ve melee hasarını tek otoritede güvenli uygula

**Bağımlılık:** R01. **Bulgu:** F04/F05. **Dosyalar:** `fps_shot`, `fps_melee`, `fps_game`, feedback ve shot testleri.

1. Şu kırmızı entegrasyonları önce yaz: windup sırasında sıfır hasar; aktif temas başına tek hasar; aynı sonucu ikinci uygulama.
2. Firearm kabulü ile melee başlangıcını ayır. Knife kabulü yalnız AttackId/window/slash üretip firearm ray/pellet yolundan dönsün.
3. Melee contact sonucunu ortak damage uygulayıcısına geçir; gerçek DAMAGE/IMPACT/hurt/kill olayları buradan bir kez çıksın.
4. ShotId/AttackId ve hedef generation/session doğrulamasını uygula; aynı event/result replay health/score'u ikinci kez değiştirmesin.
5. İlk saçma dahil bütün pellet'leri aynı seeded spread ray çözümünden geçir; kamera hedefi damage shortcut'ı olmasın.
6. Caller buffer pointer/capacity çiftlerini, pellet/damage üst sınırlarını, menzili, finite veriyi ve ID overflow'u preflight et.
7. Ammo/cooldown/recoil commit'inden önce geometri/pose/sorgu doğrula; fallible yoldan dönüşte yarım atış bırakma.
8. Kritik event budget'ını gerçek en kötü atış+saçma+AI+melee sayısından ayır; yetersiz writer'da state değişmesin.
9. `engine_result_ignore` ile world ray/event/damage hatası atlama; helper request/result struct'larıyla en fazla dört argüman tut.

**Test:** null buffer + yeterli capacity, bozuk world/pose, sıfır yön/inside/range edge, ince hedef, cover, iki hedef, shotgun dağılımı.
**Test:** her melee evresinde pause/death/switch; duplicate shot/attack; stale target/session; event reservation failure; ammo korunumu.
**Kapanış:** tek atış/tek temas tek hasar/tek skor üretir; failed operation gözlenebilir state'i değiştirmez.
**Commit:** `fix(fps): unify contact damage and commit shots atomically`.

## R03 — Senaryo ve presentation tüketimini runtime ile birleştir

**Bağımlılık:** R02. **Bulgu:** F15/F18. **Dosyalar:** `fps_scenario`, `fps_game_module`, `fps_gpu_snapshot`, scenario testleri.

1. Şu an digest için AUDIO/VFX/HUD cursor'larını boşaltan fixture yolunu runtime dispatch ile ortak bir tüketim adaptörüne geçir.
2. Senaryo girdisine scene/seed, birden çok tick action kaydı, capture tick, kamera ve isteğe bağlı state assertion ekle.
3. Modülün gerçek fixed update + feedback + presentation ömrü yolunu sür; capture için ikinci bir simülasyon yazma.
4. Digest recorder ek gözlemci olsun; gameplay/VFX/HUD tüketicileri yerine kuyruk boşaltmasın.
5. Kamera/idle/fire/hit/reload/interact/stance girişlerini typed POD olarak sür; normal InputManager ile aynı eylem sözleşmesini koru.
6. Olay tüketilince VFX/HUD sonuçlarını kanıtta sakla: shot/damage sayısı, flash/tracer/decal/pending marker ve ammo/health.
7. Render-only tekrar, seek ve snapshot kaydı yeni hasar/ses üretmesin. UI ayrı render saatini alsın, simülasyon marker'ı çalıştırmasın.
8. Restart anında audio/voice, effect/decal, HUD, menu ve animation presentation session'ını birlikte yenile; yeni olayı bekleyip temizleme.
9. Variant katalogunu gerçek slot sırasıyla eşleştir: 1 AK, 2 P90, 3 Glock, 4 knife, 5 shotgun; 6–8 senaryo adları metadata'dan gelsin.

**Test:** aynı seed/input iki koşu; eşit fixed step altında 30/60/144 render; çoklu substep; capture'da gerçek flash/marker; pause/restart ayrımı.
**Kapanış:** script, headless ve native capture aynı state/olay/presentation sonucunu kullanır; hiç çizilmeyen VFX başarı sayılmaz.
**Commit:** `refactor(fps): replay scenarios through shared presentation consumers`.

## R04 — Ayar, kaynak sahipliği ve katman sınırını düzelt

**Bağımlılık:** R03. **Bulgu:** F17/F22. **Dosyalar:** bootstrap/settings, `fps_gpu_view`, renderer pass kontratları, config fixture'ları.

1. Feature owner yükleme sırasını kesinleştir: VFS→schema→typed immutable settings→kaynak yaratma→ilk snapshot.
2. Effects/decal/UI theme loader'larını gerçek bootstrap'a bağla; required profile eksik/bozuksa typed hata ver.
3. Null config ile header default'una dönmeyi runtime'dan kaldır; headless fixture açık typed test profili enjekte etsin.
4. Melee/reload/IK/nav/hinge/gurney/UI süre ve eşiklerini tüketildikleri pakette validated config'e taşı; kullanılmayan alan yayımlama.
5. `_defs.h` yalnız format/enum/schema/key/derleme sabiti taşısın; ayar dosyası ile farklı fallback kopyaları olmasın.
6. Renderer pass girişlerini Vec3/Mat4/texture/instance POD listelerine ayır; renderer'ın `game/*` include ihtiyacını kaldır.
7. Düşen şarjör ve VFX havuzlarını module presentation sahibine geçir; gameplay snapshot yalnız gerekli pose/ID/clock taşısın.
8. Acquire edilmiş skeleton/clip/font verisini tüketici bitene kadar tut; GPU upload sonrası serbest kalan CPU verisine pointer bırakma.
9. Failure/teardown hatalarını üst sınıra taşı; void callback için ilk hatayı koruyan pending-error kanalı kullan.

**Test:** config değerini değiştir→runtime davranış farkı; missing/corrupt/NaN schema; init'in her allocation/acquire noktasında OOM.
**Kapanış:** gerekli config gerçekten tüketiliyor, renderer bağımlılığı game'e dönmüyor; iki bağımsız oturum birbirini etkilemiyor.
**Commit:** `refactor(fps): enforce validated settings and presentation ownership`.
