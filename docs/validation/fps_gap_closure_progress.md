# FPS Uygulama Açıklarını Kapatma İlerleme Kaydı

Tarih: 4 Kasım 2026.
Dayanak: 747e620 denetimi, 22 bulgu (F01–F22) ve [kapatma planı](../plan/13_fps_gap_closure_plan.md).
Durum dili: kod/test, runtime/içerik ve kabul kapıları bağımsız doğrulanır.
Güncel kaynak denetimi: [`1a87b2c`, D01–D20](fps_gap_reaudit_2026-11-04.md). Önceki koşulsuz R/F kapanışları bu denetimle sınırlandırılmıştır.
Kalan uygulama sırası: [Q00–Q16](../plan/14_fps_verified_completion_plan.md). Q00 kanıt otoritesi uygulandı; Q01–Q16 henüz uygulanmadı.

## Q Paket Durumu

| Q | D | Kod/Test | Runtime/İçerik | Kabul | Kanıt | Açık Engel |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| Q00 | D01 | Geçti | Uygulanamaz | Geçti | [Makinece doğrulanan kanıt manifesti](fps_completion_evidence.json) ve negatif tarihsel kapanış fixture'ı | Yok |
| Q01 | D02,D06 | Geçti | Geçti | Geçti | [Font cache ve native GPU doğrulaması](fps_q01_font_cache_validation.md) | Yok |
| Q02 | D15 | Geçti | Geçti | Geçti | [Config/bootstrap doğrulaması](fps_q02_config_bootstrap_validation.md) | Yok |
| Q03 | D10 | Geçti | Geçti | Geçti | [Typed scene parity doğrulaması](fps_q03_scene_parity_validation.md) | Yok; global gameplay parity Q16'da açık |
| Q04 | D10,D11 | Geçti | Geçti | Geçti | [Training target ve 5 silah hasar doğrulaması](fps_q04_training_target_validation.md) | Yok |
| Q05 | D07,D08 | Geçti | Geçti | Geçti | [Gerçek reload parçaları ve marker doğrulaması](fps_q05_reload_parts_validation.md) | Yok |
| Q06 | D07,D09 | Geçti | Geçti | Geçti | [Görünür el ve bıçak rig doğrulaması](fps_q06_hand_knife_rig_validation.md) | Yok |
| Q07 | D12 | Geçti | Geçti | Geçti | [Kamera ve sedye socket doğrulaması](fps_q07_camera_gurney_validation.md) | Yok |
| Q08 | D13 | Geçti | Geçti | Geçti | [Gerçek VFX geometri ve batch doğrulaması](fps_q08_vfx_batch_validation.md) | Yok |
| Q09 | D14 | Geçti | Geçti | Geçti | [Gerçek oyuk shader'ı ve kırpılmış footprint doğrulaması](fps_q09_decal_shader_footprint_validation.md) | Yok |
| Q10 | D03,D04,D05 | Geçti | Geçti | Geçti | [UI akışı, okunabilirlik ve gerçek frame clock doğrulaması](fps_q10_ui_flow_clock_validation.md) | Yok |
| Q11 | D06 | Geçti | Geçti | Geçti | [Retained layout ve quad kapasite doğrulaması](fps_q11_retained_ui_capacity_validation.md) | Yok |
| Q12 | D16,D17 | Geçti | Geçti | Geçti | [Entegrasyon matrisi ve sanitizer doğrulaması](fps_q12_integration_sanitizer_validation.md) | Yok |
| Q13 | D18 | Geçti | Geçti | Geçti | [Görsel ve işitsel kabul doğrulaması](fps_q13_visual_audio_validation.md) | Cihaz ses kaydı açık |
| Q14 | D16,D19 | Geçti | Geçti | Geçti | [Rota runner ve telemetri sayaçları doğrulaması](fps_q14_route_stress_validation.md) | Yok |
| Q15–Q16 | D19–D20 | Açık | Açık | Açık | Yok | Plan sırası bekleniyor |

## 1. Paket İlerleme Tablosu

| R | F / U | Commit | Kod/Test | Runtime/İçerik | Kabul | Kanıt / Hash | Açık Engel |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| R00 | F19–F21 / U00, U33–U35 | 52b82e5 | Geçti (başlangıç envanteri) | Geçti (başlangıç kanıtı) | Kısmi; D01 | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D01; Q00–Q16 kabulü bekleniyor |
| R01 | F01 / U27–U30 | 4abb5f3 | Geçti (metin out-index onarımı) | Yazı var; glyph/layout açık | Açık; D02/D03 | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D02/D03; Q00–Q16 kabulü bekleniyor |
| R02 | F04, F05 / U05, U10, U19, U32 | 3ce8b13 | Geçti (atomiklik/melee alt testleri) | Mevcut entegrasyon geçti | Kısmi; D16/D18 son kabulü | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D16/D18; Q00–Q16 kabulü bekleniyor |
| R03 | F15, F18 / U07, U13, U33 | 4b01cfb | Geçti (ortak feedback yolu) | UI saati D05 açık | Kısmi; D05/D18 | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D05/D18; Q00–Q16 kabulü bekleniyor |
| R04 | F17, F22 / U03, U06 | 24fb917 | Geçti (effects/decal POD) | Config/hata D15 açık | Kısmi; D15 | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D15; Q00–Q16 kabulü bekleniyor |
| R05 | F02 / U15, U18 | e8c18db + f1f557f | Geçti (kaynak rig cook) | Rig görünür; parça/grip açık | Kısmi; D07/D09 | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D07/D09; Q00–Q16 kabulü bekleniyor |
| R06 | F03, F11 / U16–U18 | 10cc8d7..f2d6ed6 | Geçti (palet/A*/generation) | Scripted motion doğrulandı | Kısmi; D18/D19 son kabulü | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D18/D19; Q00–Q16 kabulü bekleniyor |
| R07 | F06, F22 / U20 | b7b5bd3 + f13c028 | Mevcut testler geçti; kapsam denetimde | Kısmi; yeniden denetim | Açık (D07/D08/D15) | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D07/D08/D15; Q00–Q16 kabulü bekleniyor |
| R08 | F09, F10 / U11, U21, U25 | d306487 | Mevcut testler geçti; kapsam denetimde | Kısmi; yeniden denetim | Açık (D10/D11) | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D10/D11; Q00–Q16 kabulü bekleniyor |
| R09 | F07 / U22–U25 | 3a1d300 | Mevcut testler geçti; kapsam denetimde | Kısmi; yeniden denetim | Açık (D09) | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D09; Q00–Q16 kabulü bekleniyor |
| R10 | F08 / U26 | 5fcc2fd | Mevcut testler geçti; kapsam denetimde | Kısmi; yeniden denetim | Açık (D12) | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D12; Q00–Q16 kabulü bekleniyor |
| R11 | F12, F22 / U13 | 9354f6c | Geçti (Q08) | Geçti (Q08) | Geçti (Q08) | [Gerçek VFX geometri ve batch doğrulaması](fps_q08_vfx_batch_validation.md) | Yok |
| R12 | F13, F22 / U14, U23 | 8c32fb7 | Geçti (Q09) | Geçti (Q09) | Geçti (Q09) | [Gerçek oyuk shader'ı ve kırpılmış footprint doğrulaması](fps_q09_decal_shader_footprint_validation.md) | Yok |
| R13 | F14, F15 / U29–U31 | bcb00cb | Geçti (Q10) | Geçti (Q10) | Geçti (Q10) | [UI akışı, okunabilirlik ve gerçek frame clock doğrulaması](fps_q10_ui_flow_clock_validation.md) | Yok |
| R14 | F16, F22 / U27, U28, U34 | 1fdd9d6 | Geçti (Q11) | Geçti (Q11) | Geçti (Q11) | [Retained layout ve quad kapasite doğrulaması](fps_q11_retained_ui_capacity_validation.md) | Yok |
| R15 | F05, F21 / U32 | bc03766 | Mevcut testler geçti; kapsam denetimde | Kısmi; yeniden denetim | Açık (D16/D17) | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D16/D17; Q00–Q16 kabulü bekleniyor |
| R16 | F18, F19 / U33 | 455773a | Mevcut testler geçti; kapsam denetimde | Kısmi; yeniden denetim | Açık (D18) | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D18; Q00–Q16 kabulü bekleniyor |
| R17 | F20 / U34 | 9dfc866 | Mevcut testler geçti; kapsam denetimde | Kısmi; yeniden denetim | Açık (D19) | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D19; Q00–Q16 kabulü bekleniyor |
| R18 | F21, F22 / U35 | f2c83ce | Mevcut testler geçti; kapsam denetimde | Kısmi; yeniden denetim | Açık (D01/D20) | [Güncel kaynak/kanıt denetimi](fps_gap_reaudit_2026-11-04.md); eski raporlar tarihsel | D01/D20; Q00–Q16 kabulü bekleniyor |

## 2. R00 Başlangıç Envanteri ve Doğrulama Matrisi

- Referans Denetim Commit: `747e620efd52ca70b2d2f4077eb9e52e66a564be`
- Denetim Teslim Commit: `fa3da46da74f5045f827525926e289ebc0d44dfb`
- Test Binary (engine_test_runner.exe SHA256): `47B0FFC4763DEFB5B8454BBFFF978B47E97C34CA3A5E3BBD142859BFD2D46FAD`
- App Binary (engine_app.exe SHA256): `C93194415398D8CDC4E181C2E849D65BE2366FE15415F1BE1419409C95B5A377`
- Sahne (fps_shooter_polygon.scene SHA256): `9C9A290DB0DC9A6AE3233DA45A8307EB10E100D45D670415DD1B32947E64674B`
- Denetim Yeniden Üretim Snapshot (audit_reproduce_variant6.bmp SHA256): `3F66C03D1C6DF77CBB6E0DBBA32D99615B7D64AD3C752FA6BD1FC9CE6FA998B0`
- Görüntü PNG Kanıtı (docs/screenshots/fps_plan_audit_2026-11-04.png SHA256): `DD603D7E7196A87720BD8EAD7D714A1F92DAFE7D12C36D6D18BECB071F8558F6`
- Config SHA256 Envanteri:
  - fps_effects.cfg: `9E9AC49AC9B13D72790474074D1E17E48D52A2D57C7932022039297F2A001450`
  - fps_input_actions.cfg: `7E2AD4C4109C03584339BD2474A54949596E32694DE748C941E45FC1AEBB5383`
  - fps_level.cfg: `97322E745B9390D25E9D900B013355982C48E30FD5B2F46A18347565348AAA52`
  - fps_renderer.cfg: `0616D3607D9AB949420D96FB4DAB5ECEBF7F6E321804533E98BAF20739E33938`
  - fps_scenario_cover.cfg: `D7CBDA110EFC16EDA35CF4F198C25004A59FD6A1651D629B117E48C968916A4A`
  - fps_scenario_reload.cfg: `BBBF6D75D4EB96D4B4F20D206067F1E77E06F3F3A784CE44589F6051E3D699A5`
  - fps_scenario_shot.cfg: `9597F16A3768C6FB600DF466295F981A3C87ECC4B026798B58CCB9E6B95A3124`
  - fps_ui.cfg: `AC500634E837E93EDF8C156261C2E20D5CA403CE4B3042850C55B4C09896D9F0`
  - fps_weapons.cfg: `93792ABEA6AE95D2B8AC49B72F878E0C09B110DF87E3177C26AD016A2836B6F9`
- Skeletal Varlık Envanteri:
  - fps_arms.smesh: 3 vertex, 3 index, 1 submesh (`0fa60df4aff644871f83769bbfc38cdfdcf836b9ac83dd2f59bba8f119f86d35`)
  - fps_zombie.smesh: 3 vertex, 3 index, 1 submesh (`350f27d867ce51031d9d679b80abf0aad0591a4050e51af604b195332744a43a`)

## 3. Yeniden Açılan Kabul Maddeleri

1. F01: HUD Metin Çizimi — `fps_ui_renderer_prepare` metin çıktılarının yutulması nedeniyle paneller var, metinler yok.
2. F02: Skeletal Mesh Üretimi — `cook_fps_skeletal.py` kollar ve zombi için 3'er vertex'li örnek geometri üretiyor.
3. F03: Skeletal Palette Güncellemesi — `fps_gpu_view` animasyon sampler yerine identity paletleri çizime bağlıyor.
4. F04: Melee/Ray Çift Hasar — `fps_shot` bıçakta ray hasarı işletirken `fps_game` ayrıca temas hasarı uyguluyor.
5. F05: İşlem Atomikliği — Çözüldü (R02, R15). Ray/melee hasar çakışması kaldırıldı; 16 entegrasyon senaryosunda sorgu hataları, reload/knife/gurney iptal matrisleri ve mükerrer ShotId korumaları doğrulandı.
6. F06: Şarjör Parça Sunumu — Düşen şarjör `(0, 1, 0)` koordinatına bırakılıyor, gövde içi şarjör submesh'i gizlenmiyor.
7. F07: Kapı El Teması — `fps_hand_interaction` IK sonucu çizime aktarılmıyor, kapı kanadı temas karesinden önce dönüyor.
8. F08: Sedye Yatış Sunumu — Yatış kamera quaternion'u ve silah indirme ağırlığı görünür çizime yansımıyor.
9. F09: Sahne Veri Aktarımı — `fps_scene_json` elle token arıyor, persistent id ve özel profil alanları aktarılmıyor.
10. F10: Antrenman Hedefi ve Buzdolabı — `fps_shooter_polygon.scene` hedef ve buzdolabı entity'leri içermiyor.
11. F11: NPC Oda Gezinimi — Kapalı yolda A* bağlantı zinciri yerine sabit hedef veya door0 seçilebiliyor.
12. F12: Muzzle/Tracer Gerçek Bitiş — Tracer tam menzile yöneliyor, namlu alevi için billboard sprite yok.
13. F13: Normal/Height Decal Oyukları — Çözüldü (R12). Malzeme bazlı albedo-alpha ve normal-height texture'ları, face boundary footprint clipping, nonuniform inverse-transpose dönüşümü tamamlandı.
14. F14: UI Menü ve i18n Bağlantısı — Çözüldü (R13). EN/TR 17 yeni locale anahtarı eklendi, InputActionMap dinamik prompt'ları bağlandı, text_scale ayarı bağlandı.
15. F15: UI Saati ve Damage Tüketimi — Çözüldü (R13). Delta_time UI renderer ve feedback state'e aktarıldı, hit/kill ve damage flash animasyonları saat ile ilerliyor.
16. F16: UI Sıcak Döngü Tahsisleri — Çözüldü (R14). UiWidgetTree text_quads pool'u başlatmada tek sefer tahsis edildi (1024 quad), ui_widget_tree_clear heap temizlemesi yapmadan imleçleri sıfırlıyor, text formatlama stack LinearArena kullanıyor, 100 ardışık karede 0 heap tahsisi doğrulandı.
17. F17: Yapılandırma Enjeksiyonu — Çözüldü (R04). fps_effects.cfg ve fps_weapons.cfg şemaları zorunlu doğrulandı, NULL config fallback'leri kaldırıldı.
18. F18: Senaryo ve Presentation Birleşimi — Çözüldü (R03, R16). Senaryo capture olayları simülasyondan boşaltılıp çizim ve feedback adaptörüne aktarıldı, GPU reset ve senaryo tekrarında temiz durum doğrulandı.
19. F19: Görsel/İşitsel Kabul Kapsamı — Çözüldü (R16). 18 adet GPU snapshot karesi semantik glif yoğunluğu ve geometri renk varyansı testlerinden geçirildi; BMP hash tekilliği yerine piksel içerik analizi bağlandı.
20. F20: Performans Ölçüm Süresi — Çözüldü (R17). 3 gerçek rota (full_level, heavy_combat, full_interactions) üzerinde 9 adet ölçüm tamamlandı; ortalama 144 FPS, p99 <= 8.12 ms, 0 frame > 16.67 ms, 0 frame > 50 ms ve steady-state heap = 0 kanıtlandı.
21. F21: Paket ve Stres Kanıtı — Çözüldü (R15, R18). 30 dakika native runtime stres telemetrisi (0 leak, 0 steady-state heap alloc, 0 critical event drop); build/fps-playable/HospitalFPS.exe bağımsız Windows paketi, 4 editör öz-testi ve temiz dizin GPU çalıştırması doğrulandı.
22. F22: Mimari Sınırlar — Çözüldü (R04, R07, R11..R18). Decal/tracer pass POD ayrımı yapıldı, dropped_magazines presentation'a aktarıldı, billboard quad'lar ve texture atlas'ları generic renderer arkasına alındı, text quad pool preallocated yapıldı, paket bağımlılıkları VFS ile izole edildi.
