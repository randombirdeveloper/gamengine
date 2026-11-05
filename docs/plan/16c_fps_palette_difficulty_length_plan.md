# 16c Renk Paleti, Zorluk ve Oyun Uzunluğu Planı (W07–W10)

Ana belge: [16](16_fps_arsenal_world_expansion_plan.md). Başlangıç: `6cc4e3e`.

## 1. W07 Renk ve atmosfer

### 1.1 Önce ölçüm

- W00 sonrası ilk iş: `mesh_forward`/`fps_mesh` shader'ının ve `rhi_uniforms` push alanlarının hangi renk girdilerini desteklediği okunur (ortam, ışık rengi, sis, ton çarpanı, emissive). Eksik alanlar ek uniform olarak eklenir ve `MockRHI` ile test edilir; destekleniyorsa yalnız cfg eklenir.
- Mevcut referans görüntü: 8 oda × 3 çözünürlük GPU snapshot'ı "önce" olarak saklanır; "sonra" ile aynı kamera açısından karşılaştırılır.

### 1.2 Tasarım

Her oda bir tema paleti alır (`fps_palette.cfg`, oda başına satır):

| Oda | Tema | Ortam rengi | Ana ışık | Sis | Vurgu |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 0 | Resepsiyon | Sıcak sarı | Tungsten | Hafif krem | Yeşil çıkış tabelası |
| 1 | Koridor | Soğuk mavi-gri | Floresan, hafif titreşim | Mavi | Beyaz |
| 2 | Hasta koğuşu | Soluk yeşil | Yeşilimsi floresan | Yeşil | Turuncu uyarı |
| 3 | Laboratuvar | Camgöbeği | Parlak beyaz-mavi | Hafif | Mor/cyan ekran ışığı |
| 4 | Ameliyathane | Steril beyaz-mavi | Güçlü spot | Yok | Kırmızı kan lekesi |
| 5 | Morg | Koyu mavi | Soluk mavi | Yoğun | Buz mavisi |
| 6 | Bodrum/kazan | Kırmızı-turuncu | Yanıp sönen acil ışık | Kırmızı-kahve | Sarı uyarı |
| 7 | Final | Koyu mor-kızıl | Nabız gibi atan kırmızı | Kırmızı | Beyaz parlak |

- Yeni 8 oda (W09) için ek temalar: dış avlu (altın/yeşil gün batımı, saz ve taş), yer altı mağara (mavi-yeşil kristal, golem alanı), çatı ve jeneratör (mavi-beyaz kıvılcım), arşiv (sepya), mutfak (turuncu), karantina (sarı-siyah), kule (mor), patron arenası (kızıl-siyah).
- Doku tonlaması: zemin/duvar/tavan yüzey tinti oda paletine göre çarpılır; yüksek kontrast için ışık ve gölge renkleri farklı (sıcak ışık, soğuk gölge).
- Işık titreşimi: `flicker_hz`, `flicker_depth` oda başına; durum bağlı (canavar yakın = hızlı titreşim, oda temiz = sabit).
- Vurgu ışıkları: acil durum kırmızı ışığı ve tabelalar emissive malzeme (yeni `emissive_scale` uniform).
- Postişleme (tek geçiş, UI'den önce): vinyet rengi, sağlık düşünce kırmızı doygunluk, flaş sonrası beyaz solma (mevcut flash overlay yeniden kullanılır), `reduced_motion` açıkken titreşim ve vinyet nabzı kapalı.
- HUD vurgu renkleri: sağlık yeşil→sarı→kırmızı, zırh mavi, mermi beyaz→turuncu→kırmızı (düşük mermi), tehlike göstergesi canavar yakınlığına göre renk değiştirir; renk körlüğü modu için şekil/yüzdelik ikincil gösterge.
- Canavar renkleri: tür başına ton (golem gri-mavi taş, zombi soluk yeşil, tank koyu kırmızı, ranged canavar mor); göz/emissive durum rengi.
- Saz duvar rengi: altın-sarı sağlam, kahverengi hasarlı; patlamada turuncu kor parçacıkları.

### 1.3 Modüller ve testler

| Modül | Sorumluluk |
| :--- | :--- |
| `fps_palette_defs.h` | Anahtar adları ve sınırlar |
| `fps_palette_settings.c/.h` | cfg ayrıştırma, aralık/NaN doğrulama |
| `fps_palette.c/.h` | Konuma göre oda paleti, iki oda arası kapı geçişinde yumuşak blend (`blend_seconds`) |
| `fps_palette_flicker.c/.h` | Deterministik titreşim eğrisi (fixed-step tabanlı, kare hızı bağımsız) |
| `fps_post_grade.c/.h` | Vinyet/flaş/sağlık rengi uniform üretimi |
| `fps_hud_colors.c/.h` | HUD durum renkleri |

- Testler: her oda paleti aralıkta; oda geçişinde sıçrama yok (blend sürekliliği); 30/60/144 FPS aynı titreşim değeri; eksik/kötü cfg reddi; MockRHI uniform doğrulaması; `reduced_motion` kapalı titreşim.
- Kanıt: 24 oda/çözünürlük GPU snapshot'ı incelenir; renk dağılımı betiği (`validate_fps_palette.ps1`) her oda ortalama parlaklığı ve doygunluğunun eşiklerin içinde ve odalar arası farklı olduğunu doğrular (aşırı karanlık/patlak beyaz yok; okunabilirlik kapısı).

## 2. W08 Zorluk sistemi

### 2.1 Profiller

`fps_difficulty.cfg` dört profil: `EASY`, `NORMAL`, `HARD`, `NIGHTMARE` (başlangıç menüsü ve `--difficulty` CLI seçeneği).

| Anahtar | EASY | NORMAL | HARD | NIGHTMARE |
| :--- | :--- | :--- | :--- | :--- |
| `monster_hp_scale` | 1.0 | 1.3 | 1.7 | 2.2 |
| `monster_damage_scale` | 0.8 | 1.2 | 1.6 | 2.2 |
| `monster_speed_scale` | 1.0 | 1.1 | 1.2 | 1.35 |
| `detect_scale` | 1.0 | 1.2 | 1.4 | 1.7 |
| `spawn_count_scale` | 1.0 | 1.8 | 2.4 | 3.0 |
| `ammo_scale` | 1.2 | 0.8 | 0.6 | 0.4 |
| `health_pickup_scale` | 1.2 | 0.8 | 0.5 | 0.25 |
| `friendly_fire_self_scale` | 0.5 | 1.0 | 1.2 | 1.5 |
| `reinforcement_interval_s` | 0 (kapalı) | 90 | 60 | 40 |

Değerler başlangıç noktasıdır; W08 dengeleme testleri sonrası cfg değişir, kod değişmez.

- Zorluk çarpanları spawn anında canavar yapısına uygulanır, çalışma zamanında global durum yoktur; seçilen profil `FpsGameConfig` içinde taşınır ve snapshot/yeniden başlatma ile korunur.
- Yeni oyun mekanikleri:
  - Pusu ve dalga: işaretli odalar (cfg) oyuncu içeri girince kapıyı kilitler, dalga bitince açar; tüm dalga temizlenince ödül (mermi/sağlık).
  - Takviye: `reinforcement_interval_s` aralığıyla uzak odalardan yeni canavar gelir; üst sınır `reinforcement_cap`.
  - Alarm: ateş/bomba gürültüsü komşu odaların canavarlarını uyandırır (W03 gürültü sistemi).
  - Sağlık yenilenmesi yok; sınırlı `medkit` pickup'ı (Free3D modeli) ve elle yerleşim.
  - Kaynak kıtlığı: mermi pickup'ları ve ranza/dolap içi mermi `ammo_scale` ile ölçeklenir.
  - Dayanıklı düşman davranışı: yaralı canavar gerilemez, kapıdan geçip oyuncuyu kuşatma (yan odalardan dolaşma) yeni `FLANK` durumu.
  - Ölümcül zayıf nokta: golem/patron için kafa/gövde çarpanları; bomba ve taş gürültü taktikleri.
- Oyuncu güçlenmesi sınırı: silah hasarı sabit; zorluk oyuncuyu güçlendirmez, düşmanı ve kaynak baskısını artırır.

### 2.2 Modüller ve testler

| Modül | Sorumluluk |
| :--- | :--- |
| `fps_difficulty_defs.h` / `fps_difficulty_settings.c/.h` | Profil tablosu ve doğrulama |
| `fps_difficulty_apply.c/.h` | Canavar/spawn/ödül çarpanlarının tek uygulama noktası (DRY) |
| `fps_wave_director.c/.h` | Dalga, pusu, takviye ve alarm durum makinesi |
| `fps_monster_flank.c/.h` | Kuşatma yönlendirmesi |
| `fps_menu_difficulty` (ui) | Menü satırı, kalıcı tercih |

- Testler: her profilde çarpan sayısal doğruluğu; sıfır/negatif çarpan reddi; dalga kilidi hiçbir koşulda oyuncuyu kalıcı kapalı bırakmaz (ölüm/restart serbest bırakır, `max_lock_seconds` sonrası otomatik açılır); takviye üst sınırı; kare hızı bağımsızlık; deterministik tohum.
- Denge ölçümü (başsız bot): `scripts/measure_fps_balance.ps1` yarı akıllı bot (yürüyen, ateş eden, bomba atan) ile her profilde hayatta kalma süresi, mermi tüketimi, ölüm odası; hedef: EASY'de ≥ %80 bitirme, NORMAL'de %40–60, HARD'da %15–30, NIGHTMARE'de ≤ %10. Sonuç `docs/validation/fps_w08_balance.json`.

## 3. W09 Oyunu uzatma

### 3.1 Hedef süre ve yapı

- Hedef: ilk bitiriş süresi NORMAL'de 25–35 dakika (bugün 8 oda ve ~22 canavar için belirgin daha kısa).
- 8 oda → 16 oda: mevcut hastane birinci kanat; ikinci kanat (avlu, mağara, çatı, arşiv, mutfak, karantina, kule, patron arenası). Yerleşim `fps_level.cfg` içinde; oda/kapı kapasitesi cfg'den okunan sabit üst sınıra çıkar (`FPS_HOSPITAL_ROOM_COUNT 8U` → `FPS_HOSPITAL_ROOM_CAPACITY 16U` ve gerçek sayı cfg).
- Mevcut 8 odalı senaryolar ve testler korunur; yeni sayı yalnız yeni cfg ile açılır (geriye uyum bayrağı `legacy_layout`).
- Bölüm ilerlemesi (hedefler):
  1. Birinci kanat: 3 anahtar kartı (oda 3, 4, 6) topla → kanat kapısını aç.
  2. Avlu: jeneratörü çalıştır (saz duvar arkası yakıt kutusu) → asansör gücü.
  3. Mağara: golem koruyucusunu yen veya atlat → kristal anahtarı.
  4. Çatı/kule: radyo kurulumu, dalgaya dayan.
  5. Patron arenası: çok fazlı patron; ölürse kapı açılır ve oyun biter.
- Güvenli odalar ve kayıt noktaları: ölümde son kontrol noktasından yeniden doğma (`fps_checkpoint`), sınırlı canlanma sayısı zorluğa bağlı (`respawn_limit`), tamamen ölünce menüye.
- Gizli yollar: saz duvar arkası kısa yollar, taş/silah fırlatma ile dikkat dağıtma bölgeleri.

### 3.2 Modüller ve testler

| Modül | Sorumluluk |
| :--- | :--- |
| `fps_objective_defs.h` / `fps_objectives.c/.h` | Hedef zinciri durum makinesi |
| `fps_checkpoint.c/.h` | Kontrol noktası kaydı/yükleme |
| `fps_level_layout.c/.h` | 16 oda yerleşim doğrulaması (çakışma, bağlılık) |
| `fps_boss.c/.h` | Faz makinesi |

- Testler: oda grafı bağlı (her oda erişilebilir, kilit sırası ulaşılabilir); hedef zinciri sırayı atlatmaz; kontrol noktası geri yüklemede mermi/sağlık/silah/pickup/saz/kapı durumu tutarlı; patron fazları; geriye uyum (8 oda senaryoları).
- Bot ile uçtan uca tam geçiş testi (başsız) süre ve hedef sırası raporlanır.

## 4. W10 Doğrulama ve teslimat

- Compliance `0` ihlal; Debug, Release ve ASan/UBSan tam CTest; yeni modüller için 4 katmanlı test (nominal, sınır, OOM, sıfır sızıntı).
- 30/60/144 FPS determinizmi: aynı girdi dizisi aynı snapshot özetini üretir (sedye çıkışı, takas, fırlatma, saz kırılması, dalga, zorluk).
- Performans: 1080p, 96 canavar, kırılan saz duvar ve parçacık yoğun sahne; `p99 ≤ 16.6 ms`, çerçeve başına heap ayırımı sıfır.
- Görsel: 16 oda × 3 çözünürlük, EN/TR, her zorluk için HUD; en az 24 yerel çözünürlük GPU görüntüsü gözle incelenir.
- Paket: `build/fps-playable/HospitalFPS.exe` yeniden üretilir, tüm yeni model/doku/ses/cfg/lisans dosyaları pakette; paketten GPU snapshot ve SHA256 kaydı; lisans kaydı olmayan model paket kapısında reddedilir.
- Kullanıcıya ait `docs/validation/*`, `data/scenes/editor_autosave.scene` ve `test_sanitizer_probe*` diff'leri bu işin commit'lerine alınmaz.
- Her paket ayrı atomik Conventional Commit (`feat(fps): ...`) ile kapanır; `PROJECT_MEMORY.md` her pakette güncellenir.
