# U08–U14: Çatışma, Hasar ve Görsel Geri Bildirim

Üst rehber: [12_fps_implementation_guide.md](12_fps_implementation_guide.md).
Ön koşul: U00–U07 kabul edilmiş. Davranış ayrıntıları: [11a](11a_fps_combat_feedback.md).

## U08 — Dünya yüzeylerini typed kayıtlarla birleştir

**Dosyalar:** `fps_hospital_geometry`, `fps_hospital_props`, `fps_hospital_motion`, `fps_combat`, yeni `game/fps_surface_query` ve geometri testleri.

1. `solid kind`, nesne referansı/nesli, material, transform, bounds ve collision mask içeren yüzey kaydı tanımla.
2. Sabit duvar/yüzey kimliğini room/side/segment semantiğinden üret; transient dizi indisini kalıcı kimlik sayma.
3. NPC/prop referanslarını mevcut generational handle/SlotMap yapısıyla doğrula; yeni özel handle konteyneri yazma.
4. `count - prop_kind_count` ve katı boyutundan kapı tanıma varsayımlarını kaldır; renderer kayıt türüne göre çizsin.
5. Hareket, raycast, LOS ve çizim aynı geometri sağlayıcısını tüketsin; çift odadaki kapıyı tek nesne olarak eşleştir.
6. Mevcut yatay hareket çözücüsünün davranışını koru; yeni sorgu arayüzünü Vec3/Mat4/Ray3 ile kur.

**Test:** eski oda/kapı/mobilya çarpışmaları, eşit mesafe ve receiver generation; kapasite aşımında çıktı tutarlılığı.
**Çıkış:** bütün mevcut geometri testleri geçiyor; her vurulabilir yüzeyin kimliği ve malzemesi sorgulanabiliyor.
**Commit:** `refactor(fps): share typed world surfaces across rendering and queries`.

## U09 — Statik material ve namlu socket hattını tamamla

**Bağımlılık:** U08. **Dosyalar:** `mesh_obj_loader`, `mesh_3d_types`, `mesh_gpu`, `mesh_pipeline`, `fps_gpu_mesh_assets`, import/asset manifestleri ve shader'lar.

1. NPC/silah için UV, normal ve submesh materyalinin mevcut loader'da hangi noktada kaybolduğunu fixture ile göster.
2. Statik vertex layout'u normal/UV taşıyacak şekilde bağla; eski position-only ve sprite vertex layout'larını ayrı tut.
3. Texture/material asset acquire, sampler ve shader binding'lerini ekle; kaynak normal yoksa cook aşamasında üret.
4. Mevcut OBJ kaynakları için uyumlu cook çıktısı üret; skeleton formatı gelene kadar ikinci bir rastgele binary format icat etme.
5. Namlu/grip/magwell socket'lerini ortak model-root uzayında import profiline ekle; U15 cook'unda aynı socket sözleşmesini kullan.
6. Viewmodel FOV/projection ile dünya socket projeksiyonunu karşılaştır; silahın mesh'iyle namlu işareti aynı noktayı göstermeli.
7. Yeni shader'ları Ninja kaydına ve paketlenen SPIR-V çıktısına ekle; MockRHI layout/texture capture testini yaz.

**Çıkış:** dokulu statik NPC/silah doğru yön ve ölçekte görünüyor; namlu socket debug capture'da model ağzıyla çakışıyor.
**Commit:** `feat(renderer): bind FPS materials and authored weapon sockets`.

## U10 — Ayrıntılı atış ve pellet hasarını bağla

**Bağımlılık:** U09. **Dosyalar:** `fps_combat`, `fps_weapon`, `fps_game`, yeni `game/fps_shot`, `fps_surface_query`; combat/weapon/game testleri.

1. `FpsShotRequest/Result` ve `FpsSurfaceHit` POD tiplerini oluştur; caller-owned sonuç kapasitesini açık geçir.
2. Ateş kabulünü hasar uygulamasından ayır; kabul edilen atış ammo'yu bir kez azaltsın ve tek ShotId alsın.
3. Kamera ray'iyle nişan noktası seç, namludan o noktaya ikinci ray ile yakın örtüyü çöz.
4. Ray/AABB temas normalini mevcut `ray3_intersect_aabb_contact` üzerinden al; prop detayında lokal OBB/üçgen dar sorgusu ekle.
5. Pompalı için deterministik ayrı pellet ray'leri at; pellet bazlı gerçek hasarı hedefte topla, tek ölüm/tek skor üret.
6. Menzil, sıfır yön, içten başlangıç, sonlu olmayan veri ve eşit mesafe politikasını testlerle sabitle.
7. Damage/fire/impact olaylarını U05 writer'ına bağla; tek kaynaktan türeyen iz/ses gerçek hit noktasını kullansın.

**Test:** duvar arkası, namlu örtüsü, kaçan atış, çok hedefli saçma, overflow ve duplicate ShotId tüketimi.
**Çıkış:** pompalı bütün saçmalar vurmuş gibi tek hedefe otomatik tam hasar vermiyor; yakın duvar hedefi koruyor.
**Commit:** `feat(fps): resolve muzzle-aware hits and per-pellet damage`.

## U11 — Hasar hedefi ve ilk GPU can barını ekle

**Bağımlılık:** U10. **Dosyalar:** `fps_monster`, `fps_game`, `fps_gpu_frame`, yeni `fps_training_target`, `fps_hud_model`; test scene verisi.

1. Hedef rolünü mesh/türden ayır: mission enemy ve training target; mevcut zafer/oda temizliği hesabını role göre yap.
2. Test alanına sabit, canı sıfırlanan hedef ve ayrı chase NPC'si koy; NPC maximum health gerçek profilden gelsin.
3. U06 snapshot'ından health/head anchor verisini HUD modeline çıkar; kamera matrisi projeksiyonunu tek işlevde yap.
4. LOS/ekran sınırı/mesafeyi denetle; mevcut CPU HUD compositing aşamasına modelden üretilmiş bar çizimini bağla.
5. Bu presenter/layout verisini U28 GPU UI taşımasında yeniden kullan; ikinci can barı mantığı yazma.
6. Gerçek damage event ile kısa hit marker/hasar sayısı üret; dünya isabeti NPC hit marker'ı oluşturmasın.
7. Reset etkileşimi için yalnız test fixture/UI test eylemi kullan; U22 gerçek action/focus yolunu bağlayacak.

**Test:** training kill zaferi etkilemez; max-health sıfırı, hedef arkada, duvar arkası, despawn/restart.
**Çıkış:** native GPU oyunda hem test hedefinin hem görünür saldırgan NPC'nin canı okunabiliyor.
**Commit:** `feat(fps): add damage training target and visible enemy health`.

## U12 — Silah recoil/spread profillerini uygula

**Bağımlılık:** U11. **Dosyalar:** `fps_weapon`, `fps_gpu_draw`, `fps_shot`, yeni `game/fps_recoil`, `fps_weapons.cfg` ve şema testleri.

1. Mevcut farklı recoil sabitlerini dış profile taşı; pitch/yaw, desen, limit ve toparlanmayı ayrı alanlar yap.
2. Kamera recoil'i ve viewmodel kick için tek authoritative durum kullan; gerçek atış yönüne doğru sırada uygula.
3. Spread tabanı/artışı/sönümü ile hareket/stance çarpanlarını bağla; sinyal görsel crosshair genişliğini de beslesin.
4. AK/P90/Glock/pompalı için 11a'daki farklı hissi başlangıç profillerine işle; bıçakta firearm recoil üretme.
5. Sabit seed'li 1/10/30 atış desenlerini kaydet; kozmetik PRNG hasar deseninin sayacını tüketmesin.
6. Slot değişimi fire cooldown veya reload durumunu sıfırlamasın; recoil reset politikasını açık testle sabitle.

**Test:** 30/60/144 render FPS altında eşit fixed-step sonuç, farklı stance, uzun seri ve doğru toparlanma.
**Çıkış:** test duvarında silah desenleri farklı; kamera, crosshair ve gerçek isabet yönü aynı davranışı açıklıyor.
**Commit:** `feat(fps): add weapon-specific recoil and spread profiles`.

## U13 — Namlu parlaması, tracer ve kısa parçacıkları bağla

**Bağımlılık:** U12. **Dosyalar:** yeni `fps_muzzle_effects`, `renderer/passes_3d/tracer_pass`, sprite/texture asset'leri; `fps_gpu_frame`, effect settings.

1. U05 atış sonuçlarından bounded pool slotu ayır; ShotId tüketimini tekilleştir, pool doluluğunu sayaçla gözle.
2. Namlu flash atlasını authored socket'te oynat; tracer ribbon'ı namludan gerçek hit/menzil noktasına uzat.
3. Camera/world FOV farkını U09 eşlemesiyle çöz; yakın duvarda çizgi silah ağzından kopmasın.
4. Dünya depth'ini efekt pass'ine load et; depth test açık/write kapalı olsun, alpha/additive blend profillerini ayır.
5. Viewmodel pass'i dünya depth'i tüketildikten sonra temizlesin; UI her ikisinin ardından gelsin.
6. Sabit GPU upload kapasitesi ve batch kullan; bir parçacık/atış için pipeline veya OS heap oluşturma.
7. Tek atış, uzun otomatik seri ve saçmalı atışta görünürlük/yoğunluk sınırlarını config'den ayarla.

**Test:** yanlış derinlik sırası, pool wrap, tekrar render, restart ve near-plane; RHI komutları capture edilir.
**Çıkış:** tek Glock atışında çıkış açıkça görünür; tracer duvar/gerçek isabetin arkasına taşmaz.
**Commit:** `feat(fps): render muzzle flashes tracers and impact particles`.

## U14 — Malzemeye bağlı oyuk izlerini tamamla

**Bağımlılık:** U13. **Dosyalar:** yeni `game/fps_impact_pool`, `renderer/passes_3d/decal_pass`, iz atlas/material'leri, `fps_gpu_frame` ve shader kayıtları.

1. Impact olayından normal, local hit ve receiver reference al; tangent tabanını kararlı yardımcı eksenden oluştur.
2. Albedo/alpha/normal/height ile çukur ve kırık kenar profillerini bağla; beton/metal/ahşap farklı olsun.
3. Alıcı yüzeyin sınırına kırp; depth bias ve min offset ile z-fighting'i çöz, kapı boşluğuna havada iz taşıma.
4. Opak dünya→decal→saydam efekt→viewmodel→UI sırasını RHI testinde doğrula; dünya depth'ini decal öncesinde temizleme.
5. İzleri receiver-local sakla; o anki pose ile çiz, receiver generation değişince temizle.
6. Sahne yüklemede kapasite ayır; yaş/fade/yoğunluk geri dönüşümü deterministik olsun.
7. Fiziksel duvar delme ekleme; görünür oyuk ile mevcut collision/örtü davranışını kabul kaydında açık tut.

**Test:** eğik/kenar/çok yakın isabet, farklı malzeme, maksimum iz, silinen receiver ve reset.
**Çıkış:** gerçek GPU'da yakın/eğik bakışta oyuk görünümü okunuyor; ilk çatışma ara teslimi U02/U10–U14 kanıtlarıyla kapatılabilir.
**Commit:** `feat(fps): add material-aware persistent impact decals`.
