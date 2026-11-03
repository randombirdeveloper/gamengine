# U15–U20: Cook, Animasyon, NPC, Bıçak ve Reload

Üst rehber: [12_fps_implementation_guide.md](12_fps_implementation_guide.md).
Ön koşul: U14 çatışma ara teslimi. Tasarım dayanağı: [11b](11b_fps_animation_interactions.md).
Kaynakta eksik klipler bu aşamanın üretim işleridir; boş klip veya statik poz tamamlanma kanıtı değildir.

## U15 — Skeletal cook dosyalarını ve yükleyicilerini üret

**Dosyalar:** `scripts/prepare_fps_weapons.py`, `prepare_fps_arms.py`, `prepare_hospital_assets.py`; yeni cook adımları, skeleton/skinned-mesh/clip loader'ları ve import manifestleri.

1. U00 envanterinden her asset için root, kemik, modifier, parça ve eylem adlarını kesinleştir; eksik klipleri hazırla.
2. Kaynak/ara çıktı/cook çıktısını ayır; Blender eski rig profiliyle tekrar üret, original dosyayı yazma.
3. Statik ve skeletal formatın ortak vertex/material/socket kayıtlarını tek authoritative şema üzerinden üret.
4. Skeleton, inverse-bind, joint index/weight, transform track ve marker section'larına version/endianness/offset/size koy.
5. Yeni `AssetTypeId` ve loader kayıtlarını manifest parser/registry/test fixture ile birlikte ekle; mevcut atlas animation türünü değiştirme.
6. Bone hierarchy'yi topolojik sıraya getir; döngü/geçersiz parent, non-finite matrix ve sıfır toplam ağırlığı reddet.
7. Yükleyicide bütün section aralıklarını parse öncesi denetle; disk kaydını C struct pointer'ına cast etme.
8. Eşleşen source/cook hash'leri ve lisans bildirimlerini provenance kaydına yaz; paket yalnız cook çıktılarını kullansın.

Yeni loader türleri mevcut registry kapasitesini aşarsa gerekli kapasiteyi şema/başlatma doğrulamasıyla güncelle; eski tür kaydının üstüne yazma.

**Test:** bind pose round-trip, dört etki sınırı, yanlış sürüm/offset/index, kesik dosya, OOM ve sıfır sızıntı.
**Çıkış:** tek kol rig'i ve tek NPC rig'i tamamen offline cook edilip runtime'da doğru verilerle yükleniyor.
**Commit:** `feat(assets): cook and validate skeletal mesh skeleton and clip assets`.

## U16 — CPU pose örneklemesi ve marker saatini uygula

**Bağımlılık:** U15. **Dosyalar:** yeni `src/animation/skeleton_pose`, `clip_sampler`, `clip_events`, `animation_player`, odaklı CMake/test target'ları.

1. Animation domain'ini math/foundation/asset veri kontratlarına bağla; FPS veya renderer header'ı include etme.
2. Clip track'ini zamana göre örnekle; local konum/ölçek lerp, quaternion shortest-path slerp kullan.
3. Parent sırasıyla global pose çıkar; palette = global pose × inverse bind; U15 bind pose'da identity sonucunu doğrula.
4. Idle→walk ve walk→attack geçişlerinde blend sürelerini dış veriden al; son pose ve olay saatini ayır.
5. Marker'ları `(previous_time, current_time]` aralığıyla işle; loop ve çoklu tur geçişini tekil olay kimlikleriyle destekle.
6. Gameplay marker'ı yalnız sabit adım üretir; preview seek/render interpolation hasar/ammo tetiklemesin.
7. Pose/palette/scratch alanlarını init'te ayır; model başına gerekli kapasite doğrulanınca frame'de heap kullanma.
8. Üçgen skinning referansını testte hesaplayıp bind/animated örnekleriyle palette doğruluğunu sınayacak fixture oluştur.

`cmake/engine_animation_targets.cmake` içinde yeni `engine_animation` target'ını tanımla; ana CMake include sırasına tüketicilerinden önce ekle.
Game ve skinned pass'in yalnız gerekli görünürlükle bu target'a bağlandığını, domain testlerinin runner'a kaydedildiğini doğrula.

**Test:** negatif/non-finite zaman, sıfır süre, uç keyframe, quaternion sarımı, büyük delta, loop marker'ı ve bağımsız oyuncular.
**Çıkış:** headless testte beklenen bone/socket konumları ve tam beklenen marker sayısı elde ediliyor.
**Commit:** `feat(animation): sample skeletal poses blends and fixed-step events`.

## U17 — GPU skinning'i native FPS'ye bağla

**Bağımlılık:** U16. **Dosyalar:** yeni `renderer/passes_3d/skinned_mesh_pass`, shader'lar; `fps_gpu_assets`, `fps_gpu_draw`, viewmodel animation adaptörü.

1. Joint index/weight vertex attribute'larını mevcut declarative RHI layout'uyla bağla; palette upload için mevcut buffer/uniform kapasitesini ölç.
2. Palette limiti backend'e sığmıyorsa RHI kontratını en küçük gerekli yetenekle genişlet; MockRHI ve SDL_GPU aynı işte güncellensin.
3. Normal dönüşümünü skinned pose/model dönüşümüyle doğru hesapla; nonuniform ölçek ve inverse-bind sırasını karşılaştır.
4. Statik/skinned renderer aynı material ve socket arayüzünü kullansın; silah parçası socket transform'u pose'dan türesin.
5. NPC dünya pass'inde, kollar viewmodel pass'inde çizilsin; bu iki kamera/derinlik sözleşmesi birbirine karışmasın.
6. Upload segmenti/frame fence kullanımını doğrula; eski palette in-flight frame bitmeden üzerine yazılmasın.
7. Snapshot animation cursor/pose generation taşısın; render ek gameplay marker'ı çalıştırmadan yumuşak pose çıkarsın.

**Test:** RHI buffer bounds, palette limiti, kaynak yaratma hatası ve teardown; CPU referansıyla birkaç kontrol vertex'i karşılaştırılır.
**Çıkış:** gerçek GPU'da kol ve NPC bind pose/klip hareketi doğru; statik silah ve dünya çizimi bozulmadı.
**Commit:** `feat(renderer): render skinned NPCs and first-person arms`.

## U18 — NPC görünümünü ve takip davranışını tamamla

**Bağımlılık:** U17. **Dosyalar:** `fps_monster`, `fps_monster_world`, spawn/render profilleri; yeni `fps_monster_visuals`, `fps_monster_animation`, `fps_monster_navigation`.

1. U00 kaynak/cook/GPU karşılaştırmasındaki mesh/modifier/normal/pivot hatalarını düzelt; salt ölçek ayarıyla nedeni gizleme.
2. Zombie/crawler/tank model ve rig profilini ayrı tanımla; crawler'ın pose/silueti sürünmeyi temsil etsin.
3. Idle/chase/attack/hit/death kliplerini state machine'e bağla; collider/root simülasyon konumunu otorite kabul et.
4. Ayak zemini, baş ankrajı, body bounds ve health bar aynı fiziksel ölçeğe dayansın; klip root motion ikinci hareket üretmesin.
5. Saldırıyı active marker'da menzil/LOS kontrolüyle işle; tek klip turu ikinci hasar veya ikinci death score üretmesin.
6. Oda graph'ı ve lokal engel yolunu bağla; C# pathfinding kodunu native uygulama sayma, mevcut genel veri yordamlarını tekrar kullan.
7. Kapı ve mobilya değişiminde nav revision üret; U23 hareketli kanat için bu invalidation'ı genişletecek.
8. Dar geçitte yığılma/sonsuz itiş için sınırlı local avoidance ve sıkışma timeout politikası ekle; ayarları config'e koy.

Oda bağlantıları üzerinde A*, mobilya etrafında hastane katına özel yerel grid sorgusu kullan; genel nav sınırı Vec3 node/waypoint taşır.
Yolu her kare sıfırdan üretme; hedef yer değiştirme eşiği, nav revision ve doğrulanmış tick bütçesiyle yeniden hesapla.

**Test:** hedefi bul/kaybet, kapalı/açık kapı, alternatif rota, mobilya çevresi, melee LOS, ölme ve yeniden doğma.
**Çıkış:** takip NPC'si düzgün model/kliple kovalıyor; canı ve temas hasarı gerçek davranışla uyuşuyor.
**Commit:** `feat(fps): repair NPC visuals animation and obstacle-aware pursuit`.

## U19 — Bıçak tutuşunu ve savurmayı tamamla

**Bağımlılık:** U18. **Dosyalar:** `fps_weapon`, yeni `fps_viewmodel_animation` alt birimleri ve yakın dövüş sorgusu; bıçak/kol klip/pose asset'leri.

1. Idle grip'te kabzayı avuçla hizala; destek elini tüfek pozundan çıkar ve parmak/bilek deformasyonunu düzelt.
2. Equip/idle/windup/active/recovery kliplerini U16 oynatıcıyla bağla; yalnız bütün gruba roll vermeyi kaldır.
3. Önceki/güncel blade tip/root socket'lerinden swept temas sorgusu üret; aktif pencerede dünya engelini de sınayarak hasar ver.
4. AttackId ile bounded hedef hit set'i tut; aynı hedef bir salınımda yalnız bir kez hasar alsın.
5. Mevcut konumsal backstab kuralını koru; menzil/yön/LOS kontrolünü gerçek temas zamanında tekrar değerlendir.
6. Equip ile swing seslerini ayır; hit/slash olaylarını gerçek hareket/temasa bağla.
7. Pause/ölüm/slot değişiminde saldırı penceresini kapat; render'da görünen son poz sonradan hasar vermesin.

**Test:** ıskalama, ince hedef, duvar engeli, çoklu hedef politikası, backstab ve her evrede iptal.
**Çıkış:** kamera kaydında tutuş ve kol savurması doğal; temas kareleri ve gerçek hasar birbirini tutuyor.
**Commit:** `feat(fps): animate knife grip swings and contact-timed melee`.

## U20 — Silaha özgü görünür reload'u tamamla

**Bağımlılık:** U19. **Dosyalar:** `fps_weapon`, yeni `fps_reload_state`, `fps_magazine_props`; silah/kol clip ve parça manifestleri.

1. AK/P90/Glock şarjörlerini ve gerekli sürgü/mekanizma parçalarını cook'ta ayır; ortak model root/socket ölçeğini koru.
2. Reload başlangıcında türü seç: partial/empty magazine veya doğrulanan SPAS tüp besleme.
3. Lower/release/remove/insert/seat/chamber/finish marker'larını state transition tablosuna bağla; görsel ve ammo için ayrı timer kullanma.
4. Remove anında şarjörü magwell'den ele geçir; bırakılırsa son dünya pose/hızıyla presentation havuzuna aktar.
5. Silah gövdesindeki eski kopyayı gizle; yeni şarjör elde görünsün ve seat'te magwell'e bağlansın.
6. Kalan eski mermileri bir kez envantere döndür; seat'te reserve→mag transferini atomik yap, ready öncesinde ateşi engelle.
7. Remove öncesi iptal eski durumu korusun; remove sonrası magazine-absent durumu slot değişiminde de saklansın.
8. Pompalıda her insert-shell bir fişek aktarır; kesinti yerleşmiş fişekleri korur, olmayan kutu şarjör görseli üretmez.
9. Reload seslerini marker'lara bağla; eski genel reload timer/roll davranışını bütün çağrılar taşınınca kaldır.

**Test:** her marker aralığında iptal/death/switch/restart; ammo korunumu, sıfır reserve, partial mag, tekrar marker ve havuz doluluğu.
**Çıkış:** eski şarjörün çıktığı ve yenisinin takıldığı video ile açık; dört firearm'ın doğru reload türü çalışıyor.
**Commit:** `feat(fps): animate detachable magazines and weapon-specific reloads`.
