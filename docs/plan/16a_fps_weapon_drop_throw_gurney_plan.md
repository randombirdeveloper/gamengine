# 16a Sedye Çıkışı, Silah Takası ve Fırlatma Planı (W01–W03)

Ana belge: [16](16_fps_arsenal_world_expansion_plan.md). Başlangıç: `6cc4e3e`.

## 1. W01 Sedyeden çıkılamama

### 1.1 Doğrulanan zincir

- `E` tuşu `fps_interaction_state` içinde `FPS_INTERACT_ACTION_GURNEY_STAND` odağını üretir (`fps_interaction_focus.c`, yatarken odak sabit sedyeye kilitlidir).
- `execute_focused_action` `fps_gurney_interaction_request_stand` çağırır. Fonksiyon iki soketi (`exit_offsets[0]`, `exit_offsets[1]`) sırayla `fps_gurney_check_exit_clear` ile dener; ikisi de reddedilirse `exit_blocked = true` ve `FPS_INTERACT_ACTION_GURNEY_BLOCKED` kalır; oyuncu `RISING` fazına hiç geçmez.
- `fps_gurney_check_exit_clear` `surface_blocks_point(..., ignore_prop = UINT32_MAX)` çağırır; yani sedyenin kendi hareket-engelleyici kutusu yok sayılmaz.

### 1.2 Kök neden hipotezleri (W00 sırayla çürütür/doğrular)

| Kod | Hipotez | Kanıt yöntemi |
| :--- | :--- | :--- |
| H1 | Sedyenin kendi OBB'si (ölçekli) çıkış soketinin daire yarıçapıyla çakışıyor; soketler `±1.15` yerel X, yarı genişlik yaklaşık `0.555` ama OBB şişirilmişse (hareket payı) çakışır | `surface_blocks_point` her soket için çakışan yüzey türü/indeksi loglanır |
| H2 | Soket oda sınırı dışında: `room->extents - radius` kontrolü duvara yakın `(-3, 4)` sedyesi için başarısız | Oda içi mesafe ve sınır payı ölçülür |
| H3 | Soket başka prop/kapı kutusu içinde (komşu mobilya) | Çakışan `receiver.index` kaydedilir |
| H4 | Canavar yarıçapı `0.28 + 0.45` yakındaki hareketsiz hedefi (eğitim hedefi) engelliyor | Canavar listesi ayrı kontrol edilir |
| H5 | `E` rising-edge yatarken `interact_held` yüzünden bir kare kaybolup tekrar yakalanmıyor | Başsız senaryo `E` basışını sayar |

### 1.3 Düzeltme sözleşmesi

- Sedyeden çıkış hiçbir koşulda kalıcı olarak reddedilmez; "engellendi" yalnız geçici bir canavar yakınlığı olabilir ve en geç `blocked_release_seconds` sonra güvenli yedek çıkış uygulanır.
- Çıkış adayları tek bir tablo ile üretilir: soket 0, soket 1, baş ucu, ayak ucu, ardından `saved_standing_position`, ardından sedye merkezinden 8 yönlü × 2 yarıçaplı halka araması. Aday sırası oyuncuya yakınlığa göre sıralanır; ilk temiz aday kazanır.
- Sedyenin kendi kutusu `ignore_prop = gurney_index` ile yok sayılır; oyuncu sedyenin içine değil dışına konur.
- Hiçbir aday temiz değilse `FpsGurneyExitPolicy` kullanılır: en az engelli aday seçilir, canavar çakışması varsa canavar `knockback` ile itilir (oyuncu asla sıkışmaz), duvar çakışması varsa en yakın temiz zemin noktasına projekte edilir.
- Yatarken `Esc` (duraklat) ve ölüm mevcut `release` yolunu korur; ek olarak hareket tuşlarından birine (`W/A/S/D`) basış çıkış isteği olarak da sayılır (`stand_on_move`, cfg ile kapatılabilir).
- Tooltip: yatarken `STAND UP` / `KALK`; engelli durumda `EXIT BLOCKED` ve kalan saniye gösterilir.
- Ayarlar `fps_interactions.cfg`: `exit_probe_radius`, `blocked_release_seconds`, `stand_on_move`, `exit_ring_radii`.

### 1.4 Testler

- Kırmızı-yeşil: bugünkü `(-3.0, 4.0, 90°)` yerleşimi için başsız yat-kalk testi; H1–H5 her biri için ayrı gerileme vakası.
- Her sedye yönü (0/90/180/270°), ölçek `0.8–1.3`, oda köşesi, yanında canavar, yanında mobilya, tüm adaylar engelli senaryoları.
- `E` basılı tutma, çok kare tekrar, 30/60/144 FPS: tek basış tam bir kalkış üretir.
- OOM taraması; `fps_gurney_interaction.c` 300 satır sınırını aştığı için `fps_gurney_exit.c/.h` (aday üretimi ve politika) ayrı modüle çıkarılır ve `test_fps_gurney_exit` eklenir.

## 2. W02 Silah takası ve bırakma

### 2.1 Bugünkü sınırlar

- `FpsWeaponInventory` tür başına bir slot tutar (`FPS_WEAPON_COUNT`), `is_unlocked` ile açılır.
- `FpsWeaponPickupWorld.items[FPS_WEAPON_PICKUP_CAPACITY = 3U]`, ammo yalnız `ammo_amount`.
- Bırakma, dünyaya geri koyma ve elden çıkan silahın modeli yoktur; yerdeki model yalnız başlangıçtaki üç pickup için çizilir.

### 2.2 Davranış sözleşmesi

- Elde silah `A` varken yerdeki silah `B` alınırsa: `A` dünyaya bırakılır, `B` açılır ve kuşanılır, `A` slotu kilitlenir.
- Mermi korunumu: `A`'nın şarjördeki mermisi ve yedeği pickup'a birebir yazılır (`magazine_ammo`, `reserve_ammo`); `B` aldığı pickup'ın kendi mermisini taşır. Hiçbir adımda toplam mermi sayısı değişmez (test: toplamın değişmezliği).
- Aynı tür zaten kuşanılmışsa yalnız mermi ekleme (mevcut `AMMO` davranışı) ve `AMMO FULL` korunur; takas olmaz.
- Bıçak kalıcıdır, bırakılmaz (açık karar 2); bıçak slotuna geçişte takas tetiklenmez.
- Bırakılan silah oyuncunun önünde `drop_forward` uzaklığında, zemin yüksekliğinde, hafif yana ofsetli olarak oluşur; yeni silahı alma ile bırakılan silahın üst üste binmemesi için `drop_lateral` ofseti kullanılır. Aynı kare içinde alma-bırakma tek atomik işlemdir; havuz doluysa işlem hiçbir şey değiştirmeden `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED` döner (silah kaybolmaz).
- Pickup havuzu `FPS_WEAPON_PICKUP_CAPACITY = 32U` olur; en eski bırakılan pickup, havuz dolunca yalnız "boş mermili ve oyuncudan uzak" ise geri dönüştürülür, aksi halde yeni bırakma reddedilir (hiçbir zaman dolu silah silinmez).
- Havuz POD olarak `FpsRenderSnapshot` ile taşınır; `generation` bırakma/alma sırasında artar (eski odak geçersiz kalır).
- Yeni bırakılan silah kısa süre `pickup_grace_seconds` boyunca aynı kare içinde yeniden alınamaz (E çifti kopyası önlenir).
- Çizim: pickup, silahın kendi `mesh3d` modeliyle yere yatık duruş rotasyonuyla çizilir (`drop_pitch/roll`), küçük düşme animasyonu (yerçekimi, 1–2 sekme, `fps_magazine_props` fiziği yeniden kullanılır, DRY).

### 2.3 Etkilenen modüller

| Modül | Değişiklik |
| :--- | :--- |
| `fps_weapon_pickups.c/.h` | Havuz 32, takas işlemi, `fps_weapon_pickups_drop_current` |
| `fps_weapon.c/.h` | `fps_weapon_inventory_take_slot` (slotu mermiyle birlikte çıkarır), `give_slot` |
| `fps_interaction_state.c` | Pickup dispatch'inde bırakma sonucu geri bildirimi (`FPS_PICKUP_RESULT_SWAPPED`) |
| `fps_interaction_focus.c` | Tooltip: `SWAP WEAPON` / `SİLAHI DEĞİŞTİR` |
| `fps_game_events` / `fps_audio_playback` | Bırakma sesi (`FPS_AUDIO_EVENT_EQUIP` + düşme sesi) |
| `fps_gpu_draw` | Bırakılan modellerin çizimi |

### 2.4 Testler

- Takas: A→B→A döngüsü mermi toplamını korur; her silah çiftinin 4×4 matrisi.
- Havuz dolu, sıfır mermili, aynı tür, kilitli bıçak, ölüm/duraklat/sedye sırasında alma reddi.
- Kare hızı bağımsız tek takas; `E` basılı tutma birden fazla takas yapmaz.
- OOM + snapshot izolasyonu; pickup generation eski odağı geçersiz kılar.

## 3. W03 Fırlatma çekirdeği: silah, taş ve gürültü

### 3.1 Tür ve eylem modeli

- `FpsThrowableWorld` türleri genişler: `GRENADE`, `FLASH`, `ROCK`, `WEAPON`, `KNIFE` (`FPS_THROWABLE_KIND_COUNT = 5U`). Patlayıcı olmayan türler için fitil yoktur, çarpışmayla etkisiz kalır.
- Yeni eylemler: `fps_throw_weapon` = `T`, `fps_throw_rock` = `V` (W00 çakışma testinden geçmezse değişir); `input_bindings.cfg`, yardım kartı ve `en-US/tr-TR` etiketleri eklenir.
- Taş: yerdeki taş pickup'ı `E` ile alınır (ortak odak + merkezî `E` dispatch'i); `rock_capacity` kadar taşınır; `V` bir taş fırlatır, sayaç düşer.
- Silah fırlatma: eldeki silah (bıçak dahil) `T` ile fırlatılır; kuşanılmış silah yoksa yok sayılır; silah slotu kilitlenir, mermisi ile birlikte projektile yazılır; çarpma/duruş sonrası bırakılmış pickup olarak yere iner (W02 bırakma yolu yeniden kullanılır, DRY) ve alınabilir. Fırlatılan silah hiçbir koşulda silinmez.
- Fırlatmada eylem, kuşanma/yeniden doldurma/trick animasyonu sırasında deterministik olarak engellenir; fırlatma anında fiziksel kol hareketi kısa bir `throw` klibi ile oynar (mevcut grenade klibi paylaşılır).

### 3.2 Fizik ve hasar

- Her tür için `[fps.projectile.<tür>]`: `speed`, `gravity_scale`, `radius`, `mass`, `bounce`, `damage_min`, `damage_max`, `min_impact_speed`, `spin`, `noise_radius`.
- Çarpışma: çubuk (sphere sweep) ile hastane yüzeyleri ve canavar kapsülleri; ilk temas kazanır; canavar çarpması `fps_damage_event` üretir (hasar = `lerp(min, max, hız/azami hız)`, kafa vuruşu `headshot_scale`).
- Her projektil bir canavara en fazla bir kez hasar verir (`AttackId` kümesi, `fps_melee` ile aynı yöntem); sekmeden sonra tekrar vurmaz.
- Zırhlı/golem türler `thrown_damage_scale` ile azaltılmış hasar alır (16b).
- Gürültü: çarpma sesi `FpsNoiseEvent { position, radius, loudness }` üretir; canavar `hearing` yarıçapına girerse `ALERT` olur ve konuma yönelir. Taş fırlatma "dikkat dağıtma" aracıdır: duvara çarpan taş uzak bir konuma canavar çeker.
- Taş saz duvara (W04) çarparsa küçük hasar uygular; silah ve bomba daha fazla.
- Ses: yeni klipler `fps_audio.manifest`'e eklenir (taş/metal çarpma); `fps_audio_playback` olay konumunda 3B çalar.
- VFX: çarpma kıvılcımı/toz, `fps_effects` yolundan; havuz sabit kapasitelidir.

### 3.3 Modül planı

| Yeni modül | Sorumluluk |
| :--- | :--- |
| `fps_projectile_defs.h` | Tür/kapasite sabitleri |
| `fps_projectile_tuning.c/.h` | cfg ayrıştırma ve doğrulama |
| `fps_projectile_sweep.c/.h` | Hastane yüzeyi ve canavar kapsülü süpürme |
| `fps_projectile_impact.c/.h` | Hasar/gürültü/VFX olayı, bırakma dönüşümü |
| `fps_noise.c/.h` | Gürültü olayı kuyruğu ve canavar algısına bağlama |
| `fps_rock_pickups.c/.h` | Taş pickup havuzu, dağıtım noktaları, alma |
| `fps_damage_event.c/.h` | Tüm hasar kaynakları için tek giriş (DRY) |

`fps_throwables.c` mevcut 300 satır sınırını koruyacak şekilde yalnız tür tablosu ve fizik adımını tutar; fazlası yeni modüllere taşınır.

### 3.4 Testler

- Menzil/hasar tablosu: her tür ve mesafe için sayısal beklenen hasar; kafa vuruşu; zırh ölçeği.
- Çarpma tek hasar; duvardan sekme sonrası ikinci hasar yok; kare hızı 30/60/144 aynı sonuç.
- Gürültü: yarıçap içi/dışı canavar tepkisi; duvarlar ses engellemez/engeller (cfg `occlusion`).
- Silah fırlat → bırakılmış pickup → tekrar alma: mermi toplamı korunur; havuz doluyken fırlatma reddedilir ve silah elde kalır.
- Taş sayısı sınırı, sıfır taşla `V` etkisizliği, ölü/duraklatılmış/sedyede fırlatma reddi.
- OOM sweep, snapshot izolasyonu ve ASan/UBSan.
