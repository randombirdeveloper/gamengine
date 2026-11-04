# FPS Uygulama Açıklarını Kapatma Planı

Tarih: 4 Kasım 2026. Durum: R00–R18 uygulama commit'leri mevcut; `1a87b2c` yeniden denetiminde 20 açık/örtüşmeyen madde bulundu.
Güncel kalan iş sırası: [14 numaralı doğrulanmış tamamlama planı](14_fps_verified_completion_plan.md).
Dayanak ve yeniden açılan kabul: [D01–D20 denetimi](../validation/fps_gap_reaudit_2026-11-04.md). Aşağıdaki başlangıç tespitleri ilk `747e620` denetiminin tarihsel durumudur.
Dayanak: [kaynak ve görüntü denetimi](../validation/fps_plan_audit_2026-11-04.md), incelenen commit `747e620`.
Özgün talep/kararlar: [11](11_fps_feedback_interaction_polish.md), [12](12_fps_implementation_guide.md).
Bu belge, mevcut altyapıyı kullanarak eski plan ile gerçek oynanış arasındaki boşlukları kapatır.
Bu turn'ün teslimi denetim ve yeni plandır; oyun davranışı değiştirilmez.

## 1. Denetim sonucu ve kabul dili

İlk denetimde Debug derlemesi, compliance ve 362 suite/973 vaka geçiyordu. Bu sonuçlar korunacak.
İlk native GPU görüntüsünde NPC üçgen ve HUD yazısızdı: [tarihsel kanıt](../screenshots/fps_plan_audit_2026-11-04.png).
O tarihte üretim skeletal dosyaları üçer vertex içeriyordu; UI metin çağrıları zorunlu çıktı parametresini vermiyordu.
Animasyon, IK, reload, menü ve VFX için alt modül varlığı ile gerçek runtime bağlantısı ayrılacak.

Her U/R işi için üç durum ayrı kaydedilecek:

1. **Kod/test:** sözleşme, hata yolları, regresyon ve kaynak ömrü testleri geçti.
2. **Runtime/içerik:** gerçek scene + üretim asset + native çizim/ses yolu çalıştı.
3. **Kabul:** talep satırının gerekli görüntü/video/ses/ölçüm kanıtı aynı build'e bağlandı.

Üçünden biri açıkken “tamamlandı” yazılmaz. Sahte içerik, BMP hash farkı veya unit test sayısı kabul yerine geçmez.
Geçmiş U commit'leri silinmez; yeniden açılan kabul maddesi U numarası ve F bulgusuyla ilişkilendirilir.
F01–F22'nin açıklaması, etkisi ve kaynak dosyaları [denetim raporunda](../validation/fps_plan_audit_2026-11-04.md).

Eski rehberdeki davranış hedeflerinin çoğu yeterince açıktı; sorun yalnız yeni özellik başlığı eksikliği değil.
Yeni planda özellikle şu birleşim sözleşmeleri bağlayıcı hale getiriliyor:

- Helper testinden sonra gerçek module girişinden aynı davranışı sınama; negatif kanıtı başarı tablosuna yazmama.
- Gameplay marker/result ile görünen mesh/socket parçasının aynı kimlik ve zamanda eşleşmesi.
- Sorgu/kapasite hatasında ammo/health/score'u değiştirmeyen commit noktası ve duplicate-result politikası.
- Scene serialization ile native runtime kaydının alan bazında eşitliği; farklı default'ların sessizce birbirini ezmemesi.
- Simülasyon saati, render interpolasyonu ve UI saati arasındaki veri akışı; her tüketicinin belirli sahibi ve reset anı.
- Kabul raporunun kod varlığına değil gerçek asset, feature görünürlüğü ve ölçülen rota kapsamına dayanması.

## 2. Kesin uygulama sırası

R paketleri aşağıdaki sırayla uygulanır. Aynı turda birden çok paket yapılabilir; her biri ayrı doğrulanmış commit olur.
Sonraki paketin çalışması öncekinin kabulünü gerektiriyorsa eksik kapı atlanmaz.
İçerik/görsel düzeltmeler bu sırada alınır; sistemlerin ikinci bir uygulaması yazılmaz.

| Sıra | Öncelik | İş ve bulgu | Yeniden açılan U | Rehber |
| :--- | :--- | :--- | :--- | :--- |
| R00 | P0 kabul | Kanıt tablosu ve tekrar üretim matrisi; F19–F21 | U00/U33–U35 | [13a](13a_fps_runtime_and_combat_repairs.md) |
| R01 | P0 | Gerçek GPU HUD metnini geri getir; F01 | U27–U30 | [13a](13a_fps_runtime_and_combat_repairs.md) |
| R02 | P0 | Tek hasar otoritesi, güvenli/atomik atış; F04/F05 | U05/U10/U19/U32 | [13a](13a_fps_runtime_and_combat_repairs.md) |
| R03 | P1 | Runtime ve capture için ortak senaryo/olay tüketimi; F15/F18 | U07/U13/U33 | [13a](13a_fps_runtime_and_combat_repairs.md) |
| R04 | P1/P2 | Gerekli config, hata ve sahiplik sözleşmesi; F17/F22 | U03/U06 | [13a](13a_fps_runtime_and_combat_repairs.md) |
| R05 | P0 içerik | Gerçek kaynak rig/mesh/clip cook'u; F02 | U15/U18 | [13b](13b_fps_assets_animation_interactions_repairs.md) |
| R06 | P1 | Animasyon sunumu ve NPC takip rotası; F03/F11 | U16–U18 | [13b](13b_fps_assets_animation_interactions_repairs.md) |
| R07 | P1 | Ayrılan şarjör, tek reload saati ve parça sesleri; F06/F22 | U20 | [13b](13b_fps_assets_animation_interactions_repairs.md) |
| R08 | P1 | Scene veri eşitliği; hedef/buzdolabı gerçek yerleşimi; F09/F10 | U11/U21/U25 | [13b](13b_fps_assets_animation_interactions_repairs.md) |
| R09 | P1 | El IK → rig ve temas → kanat hareketi; F07 | U22–U25 | [13b](13b_fps_assets_animation_interactions_repairs.md) |
| R10 | P1 | Yatış kamerası ve viewmodel geçişi; F08 | U26 | [13b](13b_fps_assets_animation_interactions_repairs.md) |
| R11 | P1 | Gerçek hit'e biten tracer ve flash sprite/batch; F12/F22 | U13 | [13c](13c_fps_feedback_and_ui_repairs.md) |
| R12 | P1 | Normal/height oyuk ve receiver kırpma; F13/F22 | U14/U23 | [13c](13c_fps_feedback_and_ui_repairs.md) |
| R13 | P1 | UI input/locale/theme/prefs/clock bağlantıları; F14/F15 | U29–U31 | [13c](13c_fps_feedback_and_ui_repairs.md) |
| R14 | P1 | UI frame tahsisi ve batch/shape ömrü; F16/F22 | U27/U28/U34 | [13c](13c_fps_feedback_and_ui_repairs.md) |
| R15 | P1 kabul | Bütünleşme, hata enjeksiyonu, sanitizer/stres; F05/F21 | U32 | [13d](13d_fps_acceptance_and_delivery_repairs.md) |
| R16 | P1 kabul | Gerçek görüntü/video/ses kabulü; F18/F19 | U33 | [13d](13d_fps_acceptance_and_delivery_repairs.md) |
| R17 | P1 kabul | Tam rotalar ve ölçülen frame/heap bütçesi; F20 | U34 | [13d](13d_fps_acceptance_and_delivery_repairs.md) |
| R18 | P1 kabul | Bağımlılık paketleme ve son editor/standalone eşitliği; F21 | U35 | [13d](13d_fps_acceptance_and_delivery_repairs.md) |

R01 kısa onarımından sonra UI'nin tamamı kabul edilmiş sayılmaz; R13 ve R14 kapıları kalır.
R02 bıçak hasarını düzeltir; doğal kol/kemik animasyonu R05/R06/R09 ile görünür hale gelir.
R03 senaryo temelini kurar; yeni feature senaryoları ilgili R07–R13 işinde eklenir ve R16'da topluca kabul edilir.
R04 ayar/ömür hattını kurar; yeni tüketilen alanlar kendi paketinde schema+fixture+config ile eklenir.

## 3. Korunacak teknik kararlar

- Hasar hitscan; pompalıda her saçma ayrı ray. Tracer hasar kaynağı olmaz.
- Bıçak yalnız aktif temas penceresinde hasar verir; windup tetikleyicisi firearm ray hasarına girmez.
- Oyuk yüzey material/normal/height etkisidir; fiziksel penetrasyon/CSG eklenmez.
- Görev enemy ve training target ayrı role sahiptir; hedef reseti görev skorunu/zaferi etkilemez.
- Gameplay sabit adımda tek otorite; presentation kendi sınırlı pool'larını ve geçici GPU verisini sahiplenir.
- Pose/marker zamanı ortak; render seek veya ek render kareleri ammo/hasar/olay üretmez.
- Scene data → native runtime → editor native Game → paket aynı sözleşmeyi kullanır.
- Sedye dünyayı durdurmaz; iyileşme/ölümsüzlük eklenmez, çıkış tekrar doğrulanır.
- C17, SDL3 sınırı, Vec3/Mat4/Ray3/RHI, allocator, VFS ve i18n kuralları korunur.
- Format, JSON, container, text shaping ve animasyon için mevcut genel yordamlar tekrar kullanılır.

## 4. Her R paketi için zorunlu teslim

1. İlk kırmızı regresyon: gerçek runtime girişinden üretilecek; yalnız saf helper çıktısı sınanmayacak.
2. Mevcut modülü düzelt; yeni modül gerekirse `.h/.c`, `_defs.h`, eşleşen test ve açık CMake/suite kaydı ekle.
3. Eşik/ayarları config'e, asset'i manifest/VFS'ye, metni EN/TR kataloğuna bağla.
4. Sözleşme/failure/cancel/generation/overflow ve allocating modüllerde OOM/zero-leak testlerini tamamla.
5. 240 satır civarında sorumluluğa göre böl; 300 satır sınırını biçim sıkıştırarak aşma.
6. Gerekli gerçek GPU/işitsel kanıtı al; eksikse kabul sütununu açık bırak.
7. `PROJECT_MEMORY.md` ve yeni `docs/validation/fps_gap_closure_progress.md` kaydını güncelle.
8. Yalnız görev dosyalarını stage et; doğrulanan atomik Conventional Commit oluştur.

Progress tablosu: `R | F/U | commit | kod/test | runtime/içerik | kabul | kanıt/hash | açık engel`.
Kanıt manifestinde full commit, executable SHA256, source/config/asset hash'leri, scene/seed/tick, locale ve cihaz olmalı.
Çalışma ağacı değişmişse dirty diff hash'i de kayda girer; yalnız HEAD kimliği yeterli olmaz.

## 5. Ortak kapılar

Komutları sırayla çalıştır; başarısız kapıda dur, ilgili paketi düzelt. Test kapsamını azaltarak yeşile çevirme.

```powershell
powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1
ninja -C build/ninja-debug
ctest --test-dir build/ninja-debug --output-on-failure
git diff --check
```

Kayıt değiştiğinde önce `cmake --preset ninja-debug` ile configure et.
Release/sanitizer/editor/paket kapıları R15/R18'deki kapsamla çalışır; Debug başarısı bunların yerine yazılmaz.
Uygulama sırasında kullanıcı autosave veya başka kullanıcı diff'i ortaya çıkarsa restore/stage etme.

## 6. Son kapanış ölçütü

11d talep matrisindeki her satır üretim içerik + runtime test + gerçek kanıt ile geçmeli.
Görünür yazı, doğru NPC/kol, temaslı knife/door, gerçek reload, buzdolabı, sedye ve oyuk ayrı ayrı görülmeli.
Normal rota, yoğun çatışma ve etkileşim rotası aynı sürümde performans/sıfır-heap kapılarını geçmeli.
Paket temiz dizinde, kaynak repo ve Blender dosyaları olmadan bu rotayı çalıştırmalı.
R00–R18 kapanmadan “U00–U35 eksiksiz teslim edildi” sonucu yeniden kullanılmaz.
