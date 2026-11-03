# U21–U26: Sahne ve Etkileşim Uygulaması

Üst rehber: [12_fps_implementation_guide.md](12_fps_implementation_guide.md).
Ön koşul: U20; ortak yüzey, action, socket, skeletal animation ve olay yaşam süresi hazır.
Davranış ayrıntıları: [11b](11b_fps_animation_interactions.md).

## U21 — Bağımsız etkileşimli nesneleri sahneye bağla

**Dosyalar:** yeni `game/fps_scene_bindings`, reflection kayıtlı interaction/hinge/gurney component'leri; `game_registry`, level settings ve editör scene serializer/DTO.

1. Kapı/buzdolabı/sedye için entity kimliği, transform, asset, socket, profil ve role içeren POD scene alanlarını tanımla.
2. Oda başına tek prop türü dizisini instance temsilinden ayır; aynı odada iki sedye/iki buzdolabı desteklenebilsin.
3. Yeni component'leri ECS ve reflection registry'ye kaydet; gameplay sistemleri generic core'a FPS include'u eklemesin.
4. `GameRegistryContext` üzerinden mevcut ECS/scene verisini FPS adaptörüne geçir; bootstrap VFS config'ini nesne pose'u yerine kullanma.
5. `editor/Services/SceneSerializer.cs` ve `EntityDto` büyümeden odaklı DTO/converter dosyalarına böl; bütün mevcut component verisini koru.
6. Native serializer/load ve C# editor round-trip'ine aynı alanları ekle; eksik/yanlış referansları typed error ile bildir.
7. Mevcut sekiz oda/kapı verisini açık migration/default profile'ıyla scene instance'larına eşleştir; son kapının kilit kuralını koru.

**Test:** eski sahne yükleme, iki instance, kaydet/aç, editörde taşı/native oyunda gör, hatalı asset ve bilinmeyen profil.
**Çıkış:** editörde taşınan kapı/sedye native çizim, raycast ve collision konumunu birlikte değiştiriyor.
**Commit:** `feat(fps): bind interactable scene instances across editor and runtime`.

## U22 — Tek odak, action ve tooltip modelini kur

**Bağımlılık:** U21. **Dosyalar:** yeni `fps_interaction_focus`, `fps_interaction_state`; `fps_game_events`, `fps_hud_model`, action prompt ve EN/TR katalogları.

1. Ray hit, erişim mesafesi, bakış konisi ve LOS üzerinden focus adayı seç; en yakın XZ kapı döngüsünü kaldır.
2. Focus sonucuna target generation, action, kullanılabilirlik, sebep ve socket bilgisini koy; eşitlik/hysteresis politikasını config'e bağla.
3. Tooltip aynı focus sonucunu çizsin; interact basışında mesafe/LOS/handle/state yeniden doğrulansın.
4. U04 binding çözücüsünden keycap al; EN/TR eylem cümlesine `{key}` ve `{action}` parametreleriyle yerleştir.
5. Aç/kapat/kilitli, kapak, uzan/kalk ve test hedefi reset eylemlerini aynı seçim sistemine bağla.
6. Mevcut HUD backend'inde ilk tooltip'i göster; U28/UI taşımasında aynı presenter verisini kullan.
7. Action arbiter ile reload/melee/interaction'ın aynı anda el pose'unu yönetmesini engelle; öncelik/iptal tablosu oluştur.

**Test:** yan yana nesneler, arkadaki nesne, kilitli kapı, uzaklaşma, despawn, rebind, F10, basılı E ve pause.
**Çıkış:** tek tuş basışı tek nesnede tek eylem başlatıyor; tooltip gösterdiği eylemle aynı nesneyi çalıştırıyor.
**Commit:** `feat(fps): add focused interactions and binding-aware tooltips`.

## U23 — Menteşeli nesne pose ve collision sistemini kur

**Bağımlılık:** U22. **Dosyalar:** yeni `fps_hinged_object`; `fps_hospital_geometry`, `fps_hospital_motion`, `fps_surface_query`, nav revision ve render adaptörleri.

1. Kanadı sürekli çizilen nesne yap; eski open boolean sebebiyle katı listesinden silme davranışını kaldır.
2. Hinge local transform, açık/kapalı açı, kanat bounds ve açılma yönünü profilden yükle.
3. Parent×hinge×angle×inverse-hinge×leaf dönüşümünü ortak pose sağlayıcısında hesapla.
4. Çizim, raycast, LOS ve collision bu sağlayıcının aynı fixed-step pose'unu tüketsin; render yalnız görsel interpolasyon yapsın.
5. Geniş dünya AABB'sinden sonra gerçek local OBB dar sorgusunu uygula; geniş AABB bütün geçidi bloklamasın.
6. Kapanış swept hacmini kontrollü açısal alt adımlarla oyuncu/NPC'ye sınayarak dur/geri aç politikasını uygula.
7. Kısmi açıda geçit açıklığı değişince nav revision üret; U18 takip yolu bunu yeniden değerlendirsin.
8. U14 yerel decal'lerini yeni pose'la çiz; kanat dönerken yüzey izi dünya noktasında kalmasın.

**Test:** 0/yarım/tam açı, iki açılma yönü, eşikte beden, hızlı close, NPC geçişi, lokal ray normali ve parent rotation.
**Çıkış:** kapı kanadı dönüyor ve bütün sorgular aynı fiziksel açıklığı görüyor; beden sıkıştırma oluşmuyor.
**Commit:** `feat(fps): synchronize hinged object animation and collision`.

## U24 — Kapı kolunu tutma ve açma akışını bağla

**Bağımlılık:** U23. **Dosyalar:** yeni `fps_hand_interaction`, `animation/two_bone_ik`; door/hand clip'leri, audio event profilleri ve interaction state.

1. Reach/grasp/open/release ve close kliplerini sıraya koy; silahı aşağı almayı action arbiter üzerinden başlat.
2. El hedefini handle socket'inden al; iki kemik IK reach limit/pole vector/wrist orientation kontrollerini uygula.
3. Grasp marker'ında tutuşu sabitle; kapı açısı ilerlerken el hedefini aynı kanat pose'undan güncelle.
4. Release'te IK ağırlığını azaltıp güvenli idle/grip'e dön; eski klipten kalan el hedefini temizle.
5. Oyuncunun tarafına göre açılma yönünü seç; karşı tarafa imkânsız uzanmayı ve ters bileği reddet.
6. Kilitli durumda kısa handle yoklama/uyarı sesi çalışsın; son karantina kilidi mevcut oyun kuralıyla açılsın.
7. Menteşe/kol seslerini aşama marker'larına bağla; ölüm, mesafe ihlali, focus-loss ve pause politikalarını test et.

**Çıkış:** video kapıya yaklaşma→tuş ipucu→kolu tutma→menteşeden açılma→eli bırakma zincirini gösteriyor.
**Commit:** `feat(fps): animate hand contact and door opening interactions`.

## U25 — Buzdolabını aynı sisteme ekle

**Bağımlılık:** U24. **Dosyalar:** hospital cook profili/script'i, buzdolabı mesh/material/socket varlıkları, scene instance ve interaction profil kayıtları.

1. U00 envanterine göre gövde/iç hacim/raf/conta ve ayrı kapağı üret; otomat mesh'ini yalnız ad değiştirerek kullanma.
2. Gövdeyi sabit collider, kapağı U23 hinge instance yap; normalizasyonu parçalar arasında bağımsız uygulama.
3. Handle/socket, mesafe, açılma yönü, reach klibi ve kapak seslerini profile bağla.
4. Kapak U24 hand interaction'ını yeniden kullansın; kopya buzdolabı state machine'i yazma.
5. Açıldığında iç yüzeyler görülsün; kapak duvar/NPC/oyuncu içine dönüyorsa ortak obstruction politikası çalışsın.
6. Kapağa yapılan isabet izinin açılışta birlikte döndüğünü ve kapatıldıktan sonra kaldığını kaydet.

**Test/çıkış:** ayrı instance reset/load, tooltip rebind, engelli close ve yakın isabet; kapak gerçek oyunda tutulup açılıp kapanıyor.
**Commit:** `feat(fps): add an animated interactive hospital refrigerator`.

## U26 — Sedyeye yatma ve güvenli kalkışı tamamla

**Bağımlılık:** U25. **Dosyalar:** yeni `fps_gurney_interaction`, gurney socket/clip profili, player collision/camera snapshot ve eylem state'i.

1. Giriş, yatış, bakış yönü ve en az iki çıkış socket'ini model uzayında tanımla; yatak yüzeyiyle oyuncu gözünü hizala.
2. Occupancy handle/neslini al; yaklaşma ve beden/kamera hacmini doğrulamadan lowering başlatma.
3. Approach/lowering/lying/rising durumlarını sabit adımda sür; kamera quaternion blend ve viewmodel pose'unu snapshot'a çıkar.
4. Yatık durumda normal hareket/fire/reload'u kilitle, sınırlı bakış ve kalk action'ını açık tut; NPC/hasar sistemi işlemeye devam etsin.
5. Kalk basışında çıkış noktalarını ortak dünya sorgusuyla dene; bloklu noktayı kullanma, hepsi kapalıysa yatık kal ve yerelleştirilmiş sebep göster.
6. Başarıda eye height, stance, collider ve input durumunu tutarlı geri yükle; sedye/duvar içine spawn etme.
7. Ölüm/restart/unload occupancy ve el hedeflerini bıraksın; pause/resume zaman atlaması üretmesin.

**Test:** iki kullanıcı/oturum occupancy izolasyonu, iki çıkış da bloklu, yeni açılan çıkış, yatarken hasar ve her geçişte reset.
**Çıkış:** native kamera kaydı güvenli yaklaşma/yatma/yatık bakma/kalkmayı ve bloklu çıkış geri bildirimini gösteriyor.
**Commit:** `feat(fps): add gurney lying and collision-safe exit interactions`.
