# U00–U07: Hazırlık ve Runtime Temeli

Üst rehber: [12_fps_implementation_guide.md](12_fps_implementation_guide.md).
Tasarım dayanağı: [11a](11a_fps_combat_feedback.md), [11d](11d_fps_validation_delivery.md).
Dosya adlarının yeni olanları bu adımlarda oluşturulacak; ortak modül/test/kayıt protokolü her adımda zorunludur.

## U00 — Mevcut sürümü ve sorunları sabitle

**Girdi:** 11 numaralı plan ve mevcut dirty-tree kaydı.
**Dosyalar:** yeni `docs/validation/fps_polish_progress.md`, `fps_polish_baseline.json`; geçici çıktılar `build/` veya `@user://`.

1. HEAD, derleyici/preset, GPU/driver, pencere boyutu, locale ve ayar/asset hash'lerini baseline'a kaydet.
2. Debug build/CTest ve Release baseline'ını al; önceki performans dosyasını yalnız karşılaştırma referansı kabul et.
3. Her şikâyeti aynı sahne/kamera/tuş sırasıyla tekrar et; ses, kapı, NPC, bıçak ve reload için kısa kayıt çıkar.
4. Silah/kol/NPC/kapı/sedye/buzdolabı kaynaklarına ait mesh, rig, klip, parça adları ve lisans envanterini çıkar.
5. Eksik buzdolabı, kaynakta bulunmayan klip ve socket'leri üretilecek varlık olarak işaretle; P0 tahminlerini buna göre güncelle.

**Çıkış:** bütün taleplerin tekrar üretimi ve kaynak envanteri var; mevcut kullanıcı sahnesi aynı diff ile korunuyor.
**Commit:** `docs(fps): record polish baseline and asset inventory`.

## U01 — Dosya kayıtlarını yeni modüllere hazırla

**Bağımlılık:** U00. **Dosyalar:** `cmake/engine_game_targets.cmake`, `engine_test_game_targets.cmake`, `tests/test_suites_game.c`.

1. Kaynak listelerini FPS runtime/combat/view/animation/interactions/UI grupları için odaklı `.cmake` dosyalarına taşı.
2. Mevcut `engine_game` ve `engine_test_runner` target adlarını koru; aynı dosyayı iki listeye kaydetme.
3. FPS suite aggregator'larını eşleşen `.h/.c` dosyalarıyla böl; üst aggregator her grubu bir kez çağırsın.
4. Yeni özellik için boş `.c`, sahte test veya henüz olmayan source listesi ekleme; yalnız mevcut kayıtları taşı.
5. Configure, build ve tam test çalıştır; test suite/vaka sayıları taşımadan öncekiyle eşit olsun.

**Çıkış:** davranış/test sayısı değişmedi; büyüyecek kayıt dosyaları 240 satır civarında güvenli alan kazandı.
**Commit:** `refactor(build): partition FPS source and test registrations`.

## U02 — Ateş sesinin doğrudan hatasını düzelt

**Bağımlılık:** U01. **Dosyalar:** `fps_game_module.c/.h`, `fps_game_events.c`, `tests/game/test_fps_game_module*`; gerekirse yeni `game/fps_audio_playback`.

1. Önce gerçek bir oyun ateşinden sonra MockAudio çıktısında sıfırdan farklı PCM bekleyen regresyon testi ekle.
2. `fps_game_module_play_audio` içinde geçerli yerel voice handle'ı al; mixer'e null `out_voice` gönderme.
3. Fallible playback işlemini `EngineResult` ile döndür; update çağrıları hatayı iletsin, void event sınırında modülün checked pending-error kanalı kullanılsın.
4. Pending error ilk hatayı korusun ve update tarafından bir kez okunsun; yeni global hata durumu oluşturma.
5. Zorunlu WAV yükleme hatasını başlatma sonucu yap; kısmi yüklenmiş klipleri ve başlamış voice'ları temizle.
6. Equip, fire ve reload çağrı yerlerini yeni sonuç sözleşmesine geçir; headless aygıt zorunluluğu ekleme.

**Test/çıkış:** tek atış bir voice üretir; bozuk/eksik WAV typed error verir; gerçek pencerede beş silah duyulur.
**Commit:** `fix(audio): restore FPS one-shot playback and report failures`.

## U03 — Settings ve ses dönüşümünü bağla

**Bağımlılık:** U02. **Dosyalar:** yeni `fps_weapon_settings`, `fps_effect_settings`, `fps_interaction_settings`, `fps_ui_settings`; `data/configs`, `audio/audio_clip_convert`.

1. Her config grubu için typed struct, `_defs.h` anahtarları ve schema aralıklarını tanımla; özellik sahibi modülden yükle.
2. Bootstrap sırası oluştur: VFS mevcut → config parse/schema validate → immutable settings → kaynak oluşturma.
3. `fps_weapons.cfg`, `fps_effects.cfg`, `fps_interactions.cfg`, `fps_ui.cfg` alanlarını önce en küçük çalışan alt kümeyle ekle.
4. Henüz tüketilmeyen alanı gerekliymiş gibi yayımlama; sonraki U paketi yeni alanı schema/test/veriyle birlikte eklesin.
5. Sesleri yüklemede seçili mixer örnekleme hızına dönüştür; mono okumayı/stereo çıkışı mevcut mixer sözleşmesiyle uyumlu tut.
6. 44.100→48.000 dönüşümünde son örnek, çıktı boyutu, süre ve rollback'i test et; çalışırken resample/tahsis yapma.
7. Klip/event eşlemesini manifest profiline taşı; kaynak yolları C kodunda fallback olarak kalmasın.

**Çıkış:** settings olmadan sessiz varsayılanla başlatma yok; hatalı değerler reddediliyor ve ses perdesi/süresi doğru.
**Commit:** `feat(fps): load validated settings and normalized audio clips`.

## U04 — Girdiyi action ve tek POD pakete geçir

**Bağımlılık:** U03. **Dosyalar:** `fps_game.h/.c`, `fps_game_module.c`, `fps_game_events.c`, `input_action_map`, `input_manager`, `input_bindings.cfg` ve mevcut FPS testleri.

1. `FpsGameInput` içine move/look, fire, reload, slot, interact ve stance eylemlerini POD olarak topla.
2. `fps_game_update` çağrılarını yeni paketle güncelle; giriş değişimini davranış değişiminden ayıran testler ekle.
3. Fire/jump/interact/reload pressed/down ayrımını koru; Glock tek tık, otomatikler basılı tutma olarak kalsın.
4. Slot/stance/interact key callback'leri doğrudan gameplay yazmak yerine bir sonraki sabit adımda tüketilen eylem oluştursun.
5. Pause/restart/locale uygulama eylemlerinin paused durumda çalışmasını koru; aynı edge birden çok substep'te tekrarlanmasın.
6. Mevcut `input_manager_get_action_prompt` yalnız i18n lookup yapıyor; binding sorgusu ve yerelleştirilmiş keycap çözücüsü ekle.
7. Rebind sonrası action kimliği ve prompt aynı veri kaynağını kullansın; işlenmiş eylemi ikinci yoldan gönderme.

**Test/çıkış:** çoklu substep, pause, yeniden tuş atama, locale ve mouse edge testleri geçiyor; oyun eski kontrollerle oynanıyor.
**Commit:** `refactor(input): drive FPS actions through typed fixed-step input`.

## U05 — Çoklu tüketicili olay akışını oluştur

**Bağımlılık:** U04. **Dosyalar:** yeni `game/fps_feedback_events`, `fps_game_module_types.h`, `fps_game.c`, audio playback ve testler.

1. Olay alanlarını tanımla: oturum nesli, tick, sıra, tür, kaynak/hedef nesil referansı ve türe ait POD payload.
2. Modülün sahip olduğu bounded stream oluştur; `fps_game_update` yalnız çağrı süresince borrowed writer alsın.
3. Audio/VFX/HUD tüketicilerine bağımsız cursor ver; birinin okuması diğerinin kaydını silmesin.
4. Önce mevcut audio olaylarını bu akışa geçir; eski `queued_audio_events`/poll yolunu tüm çağrılar taşınınca kaldır.
5. Kapasiteyi maksimum substep × en kötü atış/saçma/AI/marker olayından doğrula; kritik olayları kozmetikten ayır.
6. Yazma öncesi gerekli alanı rezerve et; kritik taşmada hasarı uygulayıp olayını kaybetme, açık hata döndür.
7. Render edilmemiş birkaç tick olayını sırayla işle; paused durumda stream'i tekrar tüketme; restart cursor'ları nesille yenilesin.

**Test/çıkış:** üç tüketici aynı olayı birer kez görür; ring wrap, yavaş tüketici ve büyük substep sayısı kayıp/çift etki yapmaz.
**Commit:** `feat(fps): add deterministic feedback stream with independent consumers`.

## U06 — Render snapshot ve kaynak ömrünü ayır

**Bağımlılık:** U05. **Dosyalar:** `fps_game_interpolation`, `fps_game_module_types.h`, `fps_gpu_draw`, yeni snapshot/presentation modülleri ve lifecycle testleri.

1. `previous_game/render_game` bütün `FpsGame` kopyaları yerine gerekli pose/health/weapon/interaction alanlarını taşıyan `FpsRenderSnapshot` oluştur.
2. Snapshot'a event stream, asset owner, mutable allocator havuzu veya voice listesi koyma.
3. Fixed update bitiminde önceki/güncel snapshot al; renderer aralarında lerp/slerp yapsın ve gameplay'e geri yazmasın.
4. Yeni doğan/despawn olan hedefleri generation ile eşleştir; aynı indisli farklı NPC arasında interpolasyon yapma.
5. Audio, VFX ve ileride düşen şarjör havuzlarını ayrı modül sahibi bağlamlara taşı.
6. Shutdown/restart sırasında önce voice/animasyon/presentation tüketicilerini durdur, sonra asset'leri bırak.
7. Init'in her allocation/acquire adımında OOM/backend failure enjekte et; geri alımda stale pointer ve double release olmasın.

**Çıkış:** render tekrarları simülasyonu/sesi değiştirmiyor; iki bağımsız FPS oturumu birbirinin kaynaklarına dokunmuyor.
**Commit:** `refactor(fps): isolate render snapshots and presentation lifetimes`.

## U07 — Tekrarlanabilir senaryo çalıştırıcısı ekle

**Bağımlılık:** U06. **Dosyalar:** yeni `tests/fixtures/fixture_fps_scenario`, odaklı integration suite'leri, `fps_gpu_snapshot` ve doğrulama script adaptörleri.

1. Senaryo girdisine başlangıç scene/seed/config, fixed tick girdileri, capture tick'i ve kamera pose'u tanımla.
2. Headless senaryo aynı input dizisini MockClock ile sürsün; GPU capture aynı snapshot/state verisini kullansın.
3. Snapshot fixture'ını test runner'a kaydet; gerçek GPU capture seçimini headless testlerden ayrı tut.
4. Yeni CLI/script seçeneği gerekiyorsa bu adımda parser/schema ve hata testleriyle ekle; daha önce varmış gibi komut kullanma.
5. İlk senaryolar tek Glock atışı, kapalı kapının arkasındaki hedef ve ortasında kesilen reload olsun.
6. Kanıt manifestine build/asset/settings hash'i, tick ve locale yaz; tanılama çıktısı oyun HUD'ına taşınmasın.

**Çıkış:** aynı senaryo iki çalıştırmada aynı gameplay/olay sonucunu veriyor; gizli GPU ve normal runtime aynı state'i gösterebiliyor.
**Commit:** `test(fps): add deterministic gameplay and capture scenarios`.
