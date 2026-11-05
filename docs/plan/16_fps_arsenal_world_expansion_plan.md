# FPS Cephanelik, Dünya ve Zorluk Genişletme Ana Planı

Tarih: 5 Kasım 2026. Durum: plan hazır; kod değişikliği bu turda yapılmadı. Başlangıç: `6cc4e3e`.
Alt belgeler: [16a silah/fırlatma/sedye](16a_fps_weapon_drop_throw_gurney_plan.md), [16b varlık/NPC/duvar](16b_fps_assets_npc_reed_walls_plan.md), [16c renk/zorluk/uzunluk](16c_fps_palette_difficulty_length_plan.md).
Mevcut passing testler kapı dışına çıkarılmaz; davranış değişen sözleşmelerde testler önce güncellenir.
Uygulama yalnızca yeni bir "uygula" talimatıyla başlar.

## 1. İstek ve kod eşlemesi

| Kod | İstek | Mevcut durum (doğrulandı) | Paket |
| :--- | :--- | :--- | :--- |
| G1 | Silah alınca eldeki silah yere atılsın, kaybolmasın | `fps_weapon_pickups_interact` yalnız slotu açar/mermi ekler; pickup kapasitesi `FPS_WEAPON_PICKUP_CAPACITY = 3U`; eldeki silah için bırakma yolu yok | W02 |
| G2 | Düşmana silah fırlatma | `FpsThrowableWorld` yalnız `GRENADE` ve `FLASH` (`FPS_THROWABLE_KIND_COUNT = 2U`); fırlatılanın canavara çarpma testi yok, yalnız patlama yarıçapı hasarı | W03 |
| G3 | Yerden taş alıp fırlatma | Taş varlığı, pickup türü ve odak hedefi yok | W03 |
| G4 | free3d.com'dan yeni model | İndirme hesap gerektirir; lisans model başına değişir; indirme yolu henüz yok | W05 |
| G5 | `kayaadam` modelini ekle | Masaüstünde `Stone.obj` (1425 köşe, 2264 yüz, `STONE` + `EYES` malzemesi), `diffuso.tif`, `normal.png`, `rough.tif`, `ICE.blend`, `Stonefbx.fbx`; model yüksekliği yaklaşık 8.8 birim, oyuna alınmamış | W05 |
| G6 | NPC sayısını artır | `FPS_MONSTER_MAX_COUNT = 32U`; `fps_level.cfg` oda üçüncü değeri `monster_spawn_count` (0+2+3+3+4+2+3+5 = 22) ve toplam `FPS_MONSTER_MAX_COUNT` aşılırsa yükleme reddedilir; 3 tür | W06 |
| G7 | Yatağa uzanınca çıkılmıyor | `fps_gurney_check_exit_clear` `ignore_prop = UINT32_MAX` ile çağırıyor; sedyenin kendi çarpışma kutusu iki çıkış soketini de engelliyor olabilir (hipotez H1, W01 doğrular) | W01 |
| G8 | Kırılabilir saz duvarlar | Duvarlar sabit AABB/OBB; yıkılabilir yüzey türü yok | W04 |
| G9 | Renkli, güzel görünüm | Oda başına renk/sis/ton yok; yalnız malzeme dokusu ve sabit ışık | W07 |
| G10 | Zorlaştır, uzat | Tek zorluk; 8 oda, 8 kapı; dalga/hedef yok | W08, W09 |

## 2. Kesin iş sırası ve bağımlılıklar

| Sıra | Paket | Kapatır | Ön koşul | Somut sonuç |
| :--- | :--- | :--- | :--- | :--- |
| 1 | W00 | Hepsi | Yok | Kırmızı regresyon testleri, taban ölçüm, tuş çakışma raporu |
| 2 | W01 | G7 | W00 | Sedyeden her durumda çıkış; sertleştirilmiş çıkış arama |
| 3 | W02 | G1 | W00 | Dinamik pickup havuzu, takas/bırakma, mermi korunumu |
| 4 | W03 | G2, G3 | W02 | Projektil çekirdeği, silah/taş fırlatma, gürültü, canavar çarpması |
| 5 | W04 | G8 | W03 | Segmentli saz duvar, hasar kaynakları, kırılma, navigasyon güncelleme |
| 6 | W05 | G4, G5 | W00 | Lisans kayıtlı, pişirilmiş yeni modeller ve `kayaadam` varlığı |
| 7 | W06 | G6 | W05, W03 | Yeni NPC türleri, 96 kapasite, LOD ve süre bütçesi |
| 8 | W07 | G9 | W05 | Oda paleti, ışık/sis/ton, HUD vurgu renkleri |
| 9 | W08 | G10 | W06, W07 | Zorluk profilleri, kıtlık, dalga, ölümcül düşman davranışı |
| 10 | W09 | G10 | W08 | 16 odalı ikinci kanat, hedefler, final patron |
| 11 | W10 | Hepsi | W01–W09 | 30/60/144 FPS determinizmi, Debug/Release/ASan, paket, GPU snapshot |

Bir paketin kodu bittiğinde test/kanıt eksikse paket kısmi sayılır; sonraki paket onu sessizce kapatamaz.
W01 bilinçli olarak ilk uygulanır: kullanıcıyı oyunda kilitleyen hata, geri kalan işlerden bağımsızdır.

## 3. W00 Taban ve başarısız testler

- Debug CTest sayıları, compliance çıktısı, `HospitalFPS.exe` SHA256 ve 1080p performans tabanı (`143.99` ort. FPS, p99 `7.67–7.90 ms`) kaydedilir.
- Sedye: başsız senaryo oyuncuyu `(-3.0, 4.0)` sedyesine yatırır, `E` ile kalkma ister; bugün kalkamadığı kırmızı test olarak kanıtlanır, `fps_gurney_check_exit_clear` her soket için neden `false` döndüğü tek tek kaydedilir (oda sınırı, `surface_blocks_point`, canavar yarıçapı).
- Pickup: eldeki silahın pickup sonrası kaybolduğunu gösteren test (`fps_weapon_pickups_interact` sonrası toplam silah/mermi korunmuyor).
- Fırlatma: taş/silah türü olmadığından derleme-dışı sözleşme testi; fırlatılanın canavara çarpmadığı karakterizasyon testi.
- Kapasite: `FPS_MONSTER_MAX_COUNT` aşımında `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED` testi, sonra yeni sınırla güncellenecek.
- Tuş çakışması: `input_bindings.cfg` içinde `R` hem `reload` hem `fps_restart`; yeni tuşlar `T` (silah fırlat) ve `V` (taş fırlat) seçilir, boşta oldukları testle doğrulanır, çakışırsa değiştirilir.

## 4. Genel mimari kararlar

- Tüm yeni sayılar `*_defs.h` ve harici cfg'den gelir (RULE-02); yeni cfg: `fps_projectiles.cfg`, `fps_reed_walls.cfg`, `fps_palette.cfg`, `fps_difficulty.cfg`, `fps_npc_kinds.cfg`.
- Tüm metinler `en-US.loc` ve `tr-TR.loc` içine girer: `TAKE WEAPON/SWAP WEAPON`, `PICK UP ROCK`, `THROW WEAPON`, `THROW ROCK`, `BREAKABLE WALL`, zorluk adları, hedef metinleri, yardım kartı satırları (18 → 22 eylem).
- Her yeni modülün `tests/game/test_<modül>.c` eşi vardır; OOM taraması `TrackingAllocator active_allocated_bytes == 0` ispatlar; tüm dosyalar ≤300 satır.
- Oyun durumunda yeni diziler sabit kapasitelidir ve `FpsRenderSnapshot` POD olarak taşır; çerçeve başına OS heap ayırımı sıfırdır.
- SDL3 türleri `game` içine girmez; yeni görsel varlıklar `AssetRegistry` ve `fps_assets.manifest` ile yüklenir.
- Hızlı yol: tüm hasar kaynakları (kurşun, bıçak, bomba, taş, silah, patlama) tek `fps_damage_event` girişinden geçer; ayrı hasar kodu yazılmaz (DRY).

## 5. Riskler ve açık kararlar

| Risk | Etki | Önlem |
| :--- | :--- | :--- |
| free3d.com indirmesi oturum açma gerektirir ve model başına lisans değişir | Yasal ve teknik engel | İndirme kullanıcı oturumuyla yapılır; erişim kısıtı aşılmaz; lisans kaydı olmayan model eklenmez (16b §3) |
| `kayaadam` lisansı bilinmiyor | Dağıtım hakkı | `data/licenses/` kaydı "kullanıcı sağlamış, lisans doğrulanmadı"; paket notunda belirtilir |
| `kayaadam` iskeletsiz statik model olabilir | Animasyon eksikliği | W05 `ICE.blend` armatürünü inceler; yoksa prosedürel katı gövde animasyonu (16b §5) |
| 96 canavar ve 16 oda çerçeve süresini artırır | Performans | Mesafe LOD, 15 Hz uzak güncelleme, çizim kırpma; p99 ≤ 16.6 ms kapısı W06/W10'da |
| `FPS_HOSPITAL_ROOM_COUNT = 8U` ve kapı sayısı birçok dizide sabit | Kırılma | W09 sayıyı cfg'den okunan kapasiteye çevirir, mevcut 8 odalı senaryolar korunur |
| Zorluk ayarı denge hatası | Oynanamazlık | Başsız senaryo ile hayatta kalma süresi/mermi tüketimi ölçülür (16c §3) |

Karar gereken noktalar (varsayılanlar plana işlendi, onayda değiştirilir):

1. "Yatak" sedye (gurney) olarak yorumlandı; başka yatak varlığı kastediliyorsa W01 aynı çıkış sözleşmesini ona uygular.
2. Eldeki silah takasında bıçak istisnadır: bıçak sürekli taşınır, bırakılamaz, ama fırlatılabilir ve geri alınabilir.
3. Zorluk varsayılanı "Normal" olarak bugünkü oyundan belirgin zordur; "Kolay" mevcut dengeye yakındır.
