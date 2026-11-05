# 16b Varlıklar, NPC ve Kırılabilir Saz Duvar Planı (W04–W06)

Ana belge: [16](16_fps_arsenal_world_expansion_plan.md). Başlangıç: `6cc4e3e`.

## 1. W04 Kırılabilir saz duvarlar

### 1.1 Kavram

- Saz duvar, segmentli (panel) bir engeldir: her panel kendi sağlığına, çarpışma/ışın/navigasyon kaydına ve kırılma durumuna sahiptir.
- Amaç: oyuncuya taktik seçenek (kısa yol, pusu odası, kapalı hazine odası) ve canavara engel/yıkıcı rol (Tank duvarı kırar).
- Duvarlar `FpsSurfaceQuery` içinde yeni yüzey türüdür (`FPS_SURFACE_BREAKABLE_WALL`), mevcut kapı/prop yüzeylerini bozmaz (Open/Closed).

### 1.2 Veri modeli

| Alan | Anlam |
| :--- | :--- |
| `FpsReedPanel.health`, `max_health` | Panel sağlığı (cfg) |
| `FpsReedPanel.state` | `INTACT`, `DAMAGED` (≤ yarı sağlık), `BROKEN` |
| `FpsReedPanel.generation` | Kırılma/yenileme jenerasyonu (eski odak/decal geçersiz) |
| `FpsReedPanel.persistent_id` | `FPS_PERSISTENT_ID_REED_BASE + index` (yeni taban, çakışma testli) |
| `FpsReedWorld.panels[FPS_REED_PANEL_CAPACITY = 128U]` | Sabit kapasiteli havuz |
| `nav_revision` | Her kırılmada artar; canavar yol arama yeniden doğrulanır |

- Yerleşim cfg'den: `[fps.reed_walls]` içinde `wall<N> = (x, z, yaw_deg, panel_count, panel_height)` demetleri; her panelin genişliği ve kalınlığı ortak ayardır. Doğrulama: oda içinde, kapı açıklığını kapatmaz, panel sayısı sınırlı.
- Kırılan panel çarpışmadan, ışın sorgusundan ve navigasyon engellerinden çıkar; dünya AABB'si `fps_surface_query` içinde `BLOCK_MOVE | BLOCK_RAY` maskesini kaldırır.

### 1.3 Hasar kaynakları

Hepsi tek `fps_damage_event` girişinden gelir (16a §3.3):

| Kaynak | Panel hasarı |
| :--- | :--- |
| Kurşun/saçma | Silah hasarı × `reed_bullet_scale` (düşük direnç, saz zayıf) |
| Bıçak | Süpürme teması; kılıç hareketi başına bir panel hasarı |
| Bomba | Yarıçap içi kare başına bir kez; mesafeyle azalan; komşu panelleri zincir kırar (`splash_panels`) |
| Taş/silah fırlatma | `damage_min..max` panel ölçeği ile |
| Canavar saldırısı | Tank ve golem `wall_break_scale` ile doğrudan kırar; zombi yavaş hasar verir |

### 1.4 Geri bildirim

- Kırılma: saz parçaları (sabit havuzlu parçacık, `reed_debris_count`), toz, çıtırtı/kırılma sesi (`fps_audio.manifest` yeni klipler); `DAMAGED` aşamasında panelin görünümü kararır/lif açar (ikinci doku ve mesh varyantı).
- Hasar izi: kurşun/bıçak panelde yırtık decal bırakır, kırılan panelin decal'ları serbest bırakılır.
- Tooltip yoktur (etkileşimsiz), ancak odak halkası "kırılabilir" ipucu için isteğe bağlı kırmızı çerçeve: HUD ayarı `show_breakable_hint`.
- Ses/VFX/kamera sarsıntısı mevcut tek olay yolundan tüketilir (A01 kuralı, plan 15).

### 1.5 Varlık

- Panel meshi ve dokusu lisans temizliği için üretimsel olarak oluşturulur: `scripts/cook_fps_reed.py` düşük poligon (≤ 200 üçgen) dikey saz demetleri ve bağlama kuşağı üretir, `reed_panel.mesh3d`, `reed_panel_damaged.mesh3d`, `reed_panel.tex` pişirir; kaynak betik deterministik tohum kullanır.
- `fps_assets.manifest` ve `data/licenses/` kaydı: "Proje içi üretim, lisans: proje".

### 1.6 Modüller ve testler

| Modül | Sorumluluk |
| :--- | :--- |
| `fps_reed_defs.h` | Kapasite/durum sabitleri |
| `fps_reed_settings.c/.h` | cfg ayrıştırma ve doğrulama |
| `fps_reed_world.c/.h` | Panel havuzu, hasar uygulama, kırılma |
| `fps_reed_surface.c/.h` | `fps_surface_query` kaydı, çarpışma/ışın maskesi |
| `fps_reed_effects.c/.h` | Debris/ses/decal olayları |

- Testler: kurşun/bıçak/bomba/taş/canavar ile kırılma; kırılan panelin ışını/yürüyüşü engellememesi; navigasyon yolunun yeniden açılması; kapasite aşımı; aynı karede çift hasar; generation ile eski decal geçersizliği; snapshot izolasyonu; OOM.

## 2. W05 Varlık edinimi ve `kayaadam`

### 2.1 free3d.com kuralları (bağlayıcı)

- Free3D indirme için hesap girişi ister ve her modelin lisansı farklıdır; bu planda erişim kısıtlaması aşılmaz, otomatik toplu indirme yapılmaz.
- Süreç: aday listesi hazırlanır, kullanıcı kendi oturumuyla seçilenleri `C:\Users\Syrox\Desktop\free3d_downloads\` klasörüne indirir (veya `/browser` oturumunda kullanıcı girişi yaparak ajan sayfayı görüntüler); ajan yalnız bu klasörü işler.
- Kabul ölçütleri: lisans ticari olmayan/oyun içi kullanıma izin vermeli, "Editorial" veya telifli oyun/film çıkarması olmamalı, model OBJ/FBX/Blend, ≤ 15 000 üçgen, doku ≤ 2048 px, ölçek makul.
- Her model için `data/licenses/free3d_models.html` içine: model adı, sayfa URL'si, yazar, lisans metni, indirme tarihi, kullanıldığı varlık anahtarı kaydedilir. Kayıtsız model manifeste girmez ve compliance betiği bunu doğrular.
- İstenen kategoriler (aday arama anahtarları): `zombie`, `mutant`, `skeleton`, `nurse`, `doctor`, `patient`, `rat`, `bat`, `ghost`, `crow`; ayrıca ortam: `reed bundle`, `rock`, `wooden crate`, `medkit`, `barrel`, `lamp`.
- Hedef: en az 3 yeni NPC türü, 6 yeni prop (taş, varil, sandık, lamba, medkit, saz demeti).

### 2.2 Dönüştürme hattı

- Mevcut hat yeniden kullanılır: Blender 2.79 `prepare_fps_npc.py` kaynak OBJ/FBX/Blend'i normalleştirir (yükseklik, pivot ayak, ölçek, eksen), `cook_fps_meshes.py` `mesh3d` ve `tex` üretir; iskeletli ise `cook_fps_skeletal.py` `.smesh/.skel/.sclip` üretir.
- Doku: `.tif` → PNG → `.tex` (mevcut doku pişirici); normal/pürüz haritaları ileride PBR için pişirilir ama yalnız albedo kullanılır (mevcut renderer sınırı).
- Kaynak ve pişmiş dosyalar `@assets://models/` altına, `fps_static_cook_profile`'a eklenir; kaynak hash'leri `data/manifests/` içine yazılır.

### 2.3 `kayaadam` (Stone/ICE)

| Girdi | Değer |
| :--- | :--- |
| Konum | `C:\Users\Syrox\Desktop\kayaadam\` |
| Mesh | `Stone.obj` 1425 köşe, 2264 yüz; nesneler `eyes_Esfera.007` ve gövde; malzemeler `EYES`, `STONE` |
| Dokular | `diffuso.tif` (2.0 MB), `normal.png`, `rough.tif` |
| Ek | `ICE.blend`, `Stonefbx.fbx` |
| Ölçek | Köşeler yüksekliği yaklaşık 8.8 birim; oyunda golem boyu ≈ 2.8 m'ye normalleştirilir |

- Adım 1: `ICE.blend` Blender ile incelenir (armatür, kemik sayısı, animasyon). Sonuç `docs/validation/` altına yazılır ve dal seçilir.
- Dal A (armatür var): `cook_fps_skeletal.py` ile skinned golem; yürüme/boşta/saldırı/hasar/ölüm klipleri kaynaktan.
- Dal B (statik): prosedürel katı gövde animasyonu: `fps_golem_motion` yürüme sırasında gövde yalpası/öne eğilme, saldırıda geri çekilip öne atılma (ezme), hasarda sarsılma, ölümde parçalanıp dağılma (6–8 parça mesh bölümü ve kısa süreli parça fiziği). Bu animasyon `fps_monster_animation` durum makinesini yeniden kullanır.
- Gözler ayrı alt mesh olduğu için `EYES` malzemesi emissive renkle (kırmızı/turuncu) çizilir; durum rengi canavar durumuna bağlıdır (sakin: sönük, takip: parlak).
- Lisans: kaynak belirsiz; kayıt "kullanıcı sağlamış, lisans doğrulanmadı" ile eklenir ve dağıtım öncesi kullanıcıdan teyit istenir.

### 2.4 Testler

- Yükleyici: köşe/yüz/indeks doğrulama, ölçek/pivot sınır kutuları, doku yüklemesi, eksik dosya reddi.
- `scripts/test_fps_npc_assets.py`: her yeni modelin sınır kutusu, üçgen sayısı, doku boyutu ve lisans kaydı varlığı.
- Manifest ve `fps_static_cook_profile` yeniden üretilebilirlik (aynı kaynaktan aynı SHA256).

## 3. W06 NPC türleri, sayısı ve performans

### 3.1 Tür kataloğu (cfg tabanlı)

`fps_npc_kinds.cfg` her tür için: `hp`, `speed`, `damage`, `detect`, `hearing`, `attack_distance`, `attack_cooldown`, `body_radius`, `body_height`, `scale`, `mesh/skeleton/clip` anahtarları, `thrown_damage_scale`, `wall_break_scale`, `spawn_weight`, `min_difficulty`.

| Tür | Rol | Kaynak | Özel davranış |
| :--- | :--- | :--- | :--- |
| `ZOMBIE`, `CRAWLER`, `TANK` | Mevcut | Mevcut | Değişmez, ayarlar cfg'ye taşınır |
| `GOLEM` | Yavaş, çok sağlam, ezme | `kayaadam` | Bıçak arkadan vurma ve taş etkisiz, bomba/kafa zayıf noktası; duvar kırar; yürürken zemin sarsıntısı |
| `NURSE`/`DOCTOR` | Orta hız, ranged | Free3D | Şırınga/tıbbi alet fırlatır (düşman projektili) |
| `RAT_SWARM`/`BAT` | Hızlı, düşük sağlık | Free3D | Gruplar, yan kaçış, bomba flaşından kör olur |
| `SPITTER` | Uzaktan asit | Free3D | Düşman projektili, kısa görüş menzili, duvar arkasından görünmez |
| `BRUTE` (patron) | Final | Free3D veya golem varyantı | Faz bazlı saldırı |

- Düşman projektili `fps_projectile` çekirdeğini yeniden kullanır (DRY); hasar `fps_damage_event` → oyuncu yoluyla gider; zırh/can değişimi mevcut sistemi korur.

### 3.2 Sayı ve kapasite

- `FPS_MONSTER_MAX_COUNT` 32 → 96; `fps_level_settings` toplam spawn denetimi ve oda toplamı yeni sınıra uyar.
- Normal zorlukta başlangıç sayısı 22 → hedef 48; Zor ve Kabus daha fazla (16c). Sayı `fps_difficulty.cfg` ile çarpanlanır, oda başına üst sınır `room_cap` ile korunur.
- Spawn ızgarası ve çarpışma kontrolü mevcut mantığı korur; tür seçimi `spawn_weight` ve `min_difficulty` tablosundan gelir; rastgelelik deterministik tohumludur (`level_seed`).
- Bellekte `FpsMonster` dizisi, `FpsRenderSnapshot` ve interpolasyon POD kopyaları büyüklük bütçesine göre ölçülür: hedef snapshot ≤ bugünkü boyutun 3×'ü; aşılırsa uzak canavar durumu sıkıştırılmış POD olarak taşınır.

### 3.3 Performans

- Mesafe LOD: yakın (≤ 20 m) tam güncelleme; orta (20–45 m) 30 Hz yol güncelleme ve düşük animasyon örnekleme; uzak (> 45 m) 15 Hz, animasyon dondurulur; görünmeyen canavar çizimi kırpılır.
- Yol sorguları tick başına `path_queries_per_tick = 2` tavanını korur, kuyruk round-robin; açlık (starvation) testi.
- Çizim: skinned mesh çizim sayısı için tavan (`max_skinned_draws`), aşırısı tek kareli düşük LOD.
- Kapı: 1080p'de `p99 ≤ 16.6 ms`, ortalama ≥ 100 FPS; ölçüm 96 canavar ve kalabalık oda senaryosuyla yapılır; aşılırsa W06 kapanmaz.
- Çerçeve başına heap ayırımı sıfır kalır (ölçüm).

### 3.4 Testler

- Her tür için spawn/animasyon/saldırı/ölüm; golem Dal A/B ayrı vakalar; ranged canavar projektili oyuncuya hasar verir ve duvara çarpar.
- 96 kapasite sınırı, 97. spawn reddi, `room_cap` aşımı, tohum determinizmi (aynı tohum aynı dağılım).
- Kalabalık navigasyonu: takılma tespiti, kapı sıkışması yok; mevcut `fps_monster_navigation` testleri yeşil kalır.
- LOD geçişlerinde sıçrama (pop) yok; interpolasyon snapshot'ı canavar sayısı değişiminde güvenli.
- Performans raporu `docs/validation/fps_w06_perf.json` olarak kaydedilir (kimlik/derleme hash'li).
