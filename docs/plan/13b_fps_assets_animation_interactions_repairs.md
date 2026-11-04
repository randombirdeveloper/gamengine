# R05–R10: Gerçek İçerik, Animasyon ve Etkileşim Bağlantıları

Üst plan: [13](13_fps_gap_closure_plan.md). Ön koşul: R04 ayar/sahiplik kontratı.
U15–U26 modülleri tekrar yazılmayacak; üretim verisi ve runtime tüketim yolu tamamlanacak.

## R05 — Örnek üçgenleri gerçek rig/mesh/clip cook'u ile değiştir

**Bulgu:** F02. **Dosyalar:** `cook_fps_skeletal.py`, mevcut Blender import profilleri, skeletal loader'lar, manifest/provenance.

1. Önce üretim manifestinden yüklenen arms/NPC geometrisinin kaynak profile eşleşmesini sınayan kırmızı içerik testi ekle.
2. Üçgen skeleton örneklerini test fixture alanına taşı; genel mesh formatında üç vertex'i yasaklama, üretim profiline örnek içerik bağlama.
3. Kaynak Blender dosyalarını değiştirmeden kemik hiyerarşisi, bind-local transform, inverse bind, vertex group ve UV/material verisini çıkar.
4. Legacy rig için önce doğru Blender sürümünü/profilini seç; modifier'ın iki kez uygulanmasını ve rest/evaluated mesh karışmasını engelle.
5. Ortak basis/unit/root dönüşümünü mesh, skeleton, clip, normal ve socket'e aynı sırayla uygula.
6. Vertex başına en çok dört etkiyi normalize et; eksik ağırlık/bozuk joint index'i sessiz root binding ile örtme.
7. Gerçek karakter ve kollar için idle/fire/equip/knife/reload/reach/grasp; NPC için idle/chase/attack/hit/death kliplerini üret veya doğrula.
8. Kaynakta eksik klibi üretim işi olarak tamamla; tek identity track'i veya bütün mesh'in sallanması doğal hareket kabulü olmaz.
9. Silah body/magazine/slide ve socket kayıtlarını ortak root'ta çıkar; P90/Glock/AK mag parçası ve SPAS shell mekanizmasını ayır.
10. Source/cook hash, kaynak kemik/parça/clip adı, süre, bounds ve lisans bildirimiyle tekrar üretilebilir provenance oluştur.
11. Disk kayıtlarında version/endianness/section bounds'u doğrula; bind pose global×inverse-bind identity testini gerçek asset örneğinde çalıştır.

**Test:** gerçek asset profilinde vertex/bone/submesh/clip kaybı; yanlış source hash; bozuk parent/weight/offset; OOM ve bind round-trip.
**Kapanış:** native GPU'da doğru insan/kol silueti ve dokuları görülür; source/cook/runtime basis karşılaştırması kayıtlıdır.
**Commit:** `fix(assets): cook production FPS rigs meshes and authored clips`.

## R06 — Pose oynatımını ve NPC rotasını native çalışma yoluna bağla

**Bağımlılık:** R05. **Bulgu:** F03/F11. **Dosyalar:** animation modülleri, `fps_gpu_view/draw`, snapshot, monster anim/navigation/world.

1. Her NPC generation/session'ı ve oyuncu kolu için ayrı animation state/clock/blend bağlamı ayır; tüm NPC'lere tek palette verme.
2. Simülasyon state'i clip seçimini ve fixed-step marker üretimini belirlesin; renderer cursor/pose'dan palette çıkarsın.
3. Snapshot anim state/önceki-güncel cursor/blend generation taşısın; interpolasyon render'da event üretmesin.
4. `animation_player`→`clip_sampler`→`skeleton_pose`→skinning palette akışını gerçek skeleton/clip handle'larıyla bağla.
5. Bind pose identity, animated kontrol vertex'i ve source bone socket'ini CPU/GPU karşılaştırmasıyla doğrula.
6. Eksik/zorunlu skinned kaynak veya shader hatasında sessiz başarılı fallback kaldır; fixture fallback'i açık test profiliyle ayır.
7. Crawler/tank/zombie için ayrı body/head/eye/pose profili uygula; crawler yalnız küçük ayakta zombie olmasın.
8. Dead karakteri death klibi bitene kadar sun; health/score tek kez değişsin, root motion ikinci simülasyon hareketi üretmesin.
9. Hastane oda graph'ında geçilebilir kapı bağlantılarıyla A* kur; aynı katta mobilya çevresinde mevcut query'lerle lokal grid/waypoint çıkar.
10. No-path sonucunu açık temsil et; geçerli kapı yokken door0'a koşma. Revision/target eşiği/tick bütçesiyle path cache'i yenile.
11. Dar geçit avoidance ve stuck timeout'u validated config'ten al; kapanan kanadı ve sonradan yerleşen prop'u rota testine kat.

**Test:** aynı modelden farklı klipte iki NPC; spawn/despawn/slot reuse; loop marker; kapalı alternatif çok odalı rota; tamamen kapalı yol.
**Kapanış:** yürüyüş/saldırı/tepki/ölüm görünür; source bounds, ayak zemini, hasar collider'ı ve bar ankrajı uyuşur.
**Commit:** `fix(fps): animate independent characters and navigate connected rooms`.

## R07 — Reload'u gerçek parçalar ve tek marker saatine geçir

**Bağımlılık:** R06. **Bulgu:** F06/F22. **Dosyalar:** `fps_reload_state`, `fps_weapon`, `fps_magazine_props`, draw ve parça manifestleri.

1. Remove/Insert/Seat/Chamber/InsertShell/Ready marker'larını R05 kliplerinden çöz; eski stage timer'ını ikinci otorite olarak tutma.
2. Magazine state'ini slot başına koru; ammo ledger yalnız doğrulanmış marker geçişinde bir kez transfer yapsın.
3. Remove'da body mesh'teki magazine submesh'ini gizle; eski mag'i el socket'ine, yeni mag'i ayrı asset/pose'a bağla.
4. Bırakılan parçayı magwell/hand socket dünya pose'u ve son hızından presentation pool'una geçir; `(0,1,0)` spawn'ını kaldır.
5. Havuzdaki parçaları dünya pass'inde çiz; entry üretimi gameplay snapshot'ının sahip olduğu bir fizik pool'u olmasın.
6. Düşen parçada hastane geometri sorgusuyla basit sınırlı çarpışma kullan; yalnız sabit global floor varsayımına yaslanma.
7. Seat anına kadar has_magazine/ammo/fire politikası tutarlı olsun; stage seslerini ortak feedback writer üzerinden marker anında üret.
8. Tactical/empty reload ve P90/Glock/AK hareketlerini ayır; SPAS tüp beslemede her InsertShell yalnız bir fişek eklesin.
9. Her evrede pause/death/switch/restart iptalini sınayarak takılan fişeği ve absent-mag durumunu doğru koru.

**Test:** ammo korunumu; duplicate marker; büyük delta'da çoklu marker; reserve=0; pool dolu; no-mag ateş engeli; OOM/source kaybı.
**Kapanış:** normal runtime videosunda eski şarjör çıkıyor, yenisi elde ve sonra gövdede; gövde içinde çift kopya yok.
**Commit:** `fix(fps): render detachable reload parts from animation markers`.

## R08 — Scene sözleşmesini tamamla ve hedef/buzdolabını gerçekten yerleştir

**Bağımlılık:** R07. **Bulgu:** F09/F10. **Dosyalar:** `fps_scene_json/bindings`, reflection/scene loader, editor DTO converter, FPS sahnesi.

1. C# serialize→native load→runtime record karşılaştırmasını esas alan tek fixture oluştur; yalnız C# serialize→deserialize yeterli değil.
2. Elle substring/float okuyan FPS parser'ını mevcut genel JSON/token/reflection hattına geçir; ikinci format üretme.
3. Nested Children, escape, exponent, negatif değer, duplicate ID, yanlış role/profile ve eksik asset hatalarını açık doğrula.
4. PersistentId, entity generation, transform, local bounds, reach, socket ve enabled verisini uçtan uca koru.
5. Hinge offset/handle/leaf/open angle/direction/obstruction ve gurney entry/lying/iki exit/look alanlarını kayıpsız aktar.
6. Runtime prop kaydı bu typed profilleri taşısın; source değerleri bir sonraki adımda default ile ezilmesin.
7. Sahneye sabit training target, chase enemy, en az bir erişilebilir fridge ve gurney koy; konumlarını collision/LOS ile doğrula.
8. Training rolünü gerçek monster/spawn yoluna çevir; health/max health config'ten gelsin, reset interaction somut hedefe bağlansın.
9. Training ölüm/reseti görev kill/score/room-clear/final-door/victory sonucunu değiştirmesin; yeni nesilde stale marker/bar kalmasın.
10. Çoklu fridge/gurney/door instance'larında bağımsız state test et; editörde taşınan/dönen/yeni kaydedilen sahneyi native oyunda karşılaştır.

**Test:** native/editor ortak JSON altın fixture; bütün özel alanlar; iki aynı tür prop; farklı ölçek/yaw; training kill/reset ve final zafer.
**Kapanış:** paketlenen gerçek sahnede hedef ve fridge bulunur; bütün tüketiciler aynı scene kaydını kullanır.
**Commit:** `fix(scene): preserve FPS interaction profiles and playable scene actors`.

## R09 — El teması ve menteşe hareketini görünür rig'e bağla

**Bağımlılık:** R08. **Bulgu:** F07. **Dosyalar:** `fps_hand_interaction`, `fps_hinged_object`, snapshot/animation adapter, door/fridge draw.

1. REACHING başlangıcında leaf toggle etmeyi kaldır; hedef niyetini sakla, GRASP/temas marker'ında hareket isteği üret.
2. Shoulder/elbow/wrist zincirini gerçek bind/animated rig pose'undan çıkar; hardcoded dünya noktalarıyla çözülen IK'yi sonuç kabul etme.
3. IK sonucunu animation palette'ine blend et; elin handle world socket'ine konum/yön temasını her fixed step ve render pose'unda koru.
4. Weapon lower ağırlığını hand action arbiter ile authoritative presentation'a geçir; firearm/knife/reload ile aynı eli paylaşmasın.
5. Handle socket'i Parent×Hinge×Angle×InverseHinge×Leaf ile çöz; door index yerine instance yaw/hinge eksenini kullan.
6. Görsel kapı kanadı/kolu authored mesh/parça olsun; collision/query ile aynı pose'u tüketip tutulduğu anlaşılır biçimde çizilsin.
7. Locked jiggle, dışarı/içeri açılma, kapanırken oyuncu/NPC engeli ve stop/reopen politikasını contact klibiyle eşleştir.
8. Focus loss, mesafe aşımı, death, pause, unload ve receiver generation değişiminde el/voice/leaf niyetini güvenli bırak.
9. Fridge aynı protokolü kullansın; kapak açıldığında gerçek iç hacim görünür ve mermi sorgusu iç yüzeye ulaşır.

**Test:** oyuncunun iki yandan yaklaşması; dönen instance; temas öncesi kanat sabit; temas karesinde el-handle hata toleransı; clip iptali.
**Kapanış:** grasp/yarım/tam/release kareleri ve normal video ile el teması gösterilir; kanat elden önce hareket etmez.
**Commit:** `fix(fps): drive hinged interactions from visible hand contact`.

## R10 — Sedye kamerası ve viewmodel geçişini tamamla

**Bağımlılık:** R09. **Bulgu:** F08. **Dosyalar:** `fps_gurney_interaction`, shared camera contract, weapon pose, snapshot/HUD/focus.

1. Renderer için tek authoritative kamera pose'u çıkar: position+orientation+projection; yaw/pitch ve quaternion paralel otorite olmasın.
2. Gurney APPROACH/LOWERING/LYING/RISING quaternion geçişini GPU kamera, HUD projeksiyonu, focus ve aim ray'ine aynı kaynaktan uygula.
3. Snapshot viewmodel_lower_weight ve hand lower weight'i ortak pose resolve'a taşı; yatarken silah/kol doğru şekilde iner/gizlenir.
4. Enter/look/exit socket'lerini R08 scene profilinden al; yatış collider/eye height ile görsel yatak boyu aynı ölçeğe dayansın.
5. Kalkış isteğinde ve RISING bitiminde iki exit için sweep/overlap/LOS tekrar doğrula; araya giren NPC/kapıyı dikkate al.
6. Her iki çıkış blokluysa konumu zorlayarak ışınlama; yatık halde kal ve localized unavailable açıklaması göster.
7. Dünya/AI/hasar ilerlesin; death/restart güvenli release yapsın, otomatik iyileşme veya dokunulmazlık oluşmasın.

**Test:** eğik/dönük sedye; yüksek ölçek; bloke exit'in sonradan dolması; ara geçişte pause/death/scene unload; kamera/UI aynı pozisyon.
**Kapanış:** lowering/lying/rising görüntüleri ile yatık bakış ve geri kazanılan stance/weapon görünümü doğrulanır.
**Commit:** `fix(fps): present gurney camera and safe viewmodel transitions`.
