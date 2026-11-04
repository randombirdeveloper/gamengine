# FPS Uygulama Açıklarını Kapatma İlerleme Kaydı

Tarih: 4 Kasım 2026.
Dayanak: 747e620 denetimi, 22 bulgu (F01–F22) ve [kapatma planı](../plan/13_fps_gap_closure_plan.md).
Durum dili: kod/test, runtime/içerik ve kabul kapıları bağımsız doğrulanır.

## 1. Paket İlerleme Tablosu

| R | F / U | Commit | Kod/Test | Runtime/İçerik | Kabul | Kanıt / Hash | Açık Engel |
| :--- | :--- | :--- | :--- | :--- | :--- | :--- | :--- |
| R00 | F19–F21 / U00, U33–U35 | 52b82e5 | Geçti | Geçti | Açık | Executable: c931944..., Audit BMP: 3f66c03... | R01–R18 uygulama ve kanıt kapıları açık |
| R01 | F01 / U27–U30 | 4abb5f3 | Geçti | Geçti | Kısmi (R13/R14 açık) | PNG: fps_plan_audit_r01.png, BMP SHA256: 9D5D858... | F01 HUD metin kaybı giderildi; localization, ölçek ve sıcak döngü kabulü R13/R14'te |
| R02 | F04, F05 / U05, U10, U19, U32 | 3ce8b13 | Geçti | Geçti | Kısmi (R15/R16 açık) | 8/8 game.fps_shot, 7/7 game.fps_melee, 5/5 fps_combined_safety pass | F04/F05 kapatıldı; R03 senaryo adaptörü ve R05-R10 animasyon/içerik kapıları açık |
| R03 | F15, F18 / U07, U13, U33 | 4b01cfb | Geçti | Geçti | Kısmi (R11/R13 açık) | test_scenario_presentation pass, gpu_view reset ve feedback adaptörü bağlandı | F15/F18 kapatıldı; R11 tracer/flash mesh ve R13/R14 UI render bütçesi açık |
| R04 | F17, F22 / U03, U06 | 24fb917 | Geçti | Geçti | Kısmi (R05/R07 açık) | Decal/tracer pass POD ayrımı yapıldı; effects/decal config validation bağlandı; dropped_magazines presentation'a aktarıldı | F17/F22 kapatıldı; R05 skeletal asset ve R07 şarjör animasyonu açık |
| R05 | F02 / U15, U18 | e8c18db + source rig repair | Source tests pass | Native source rig capture passes | Partial: motion acceptance R06 | [Source rig repair](fps_source_rig_validation.md) | R06 per-kind profiles and motion; R07 weapon-specific grips |
| R06 | F03, F11 / U16–U18 | 10cc8d7 through f2d6ed6 | Debug passes: 369 suites / 1004 cases | Independent source-rig animation, terminal death and bounded navigation pass | Scripted motion verified; R15–R18 acceptance open | [Motion/hash manifest](fps_r06_motion_validation.md), [animation](fps_r06_animation_validation.md), [navigation](fps_r06_navigation_validation.md) | Normal runtime video/audio, full-route performance and delivery remain R15–R18 |
| R07 | F06, F22 / U20 | b7b5bd3 + f13c028 + parts | Geçti | Geçti | Kısmi (R15/R16 açık) | Visible mag parts, downward ray collision, feedback mag drop, 370 suites / 1013 cases | R08-R18 paketleri |
| R08 | F09, F10 / U11, U21, U25 | d306487 | Geçti | Geçti | Kısmi (R09-R18 açık) | F09/F10 çözüldü; scientific notation + escape + nested Children + duplicate ID + Hinge/Gurney parsing, playable scene target/fridge/gurney instances + monster spawning, 371 suites / 1016 cases pass | R09-R18 paketleri |
| R09 | F07 / U22–U25 | 3a1d300 | Geçti | Geçti | Kısmi (R15/R16 açık) | Leaf stationary during reaching, opens at grasp, weapon lower weight applied to pose resolve, 371 suites / 1017 cases pass | R10–R18 paketleri |
| R10 | F08 / U26 | 5561c57 | Geçti | Geçti | Kısmi (R15/R16 açık) | Authoritative camera orientation in snapshot/GPU draw, scaled/rotated gurney transforms, mid-rise blockage safe revert, 371 suites / 1019 cases pass | R11–R18 paketleri |
| R11 | F12, F22 / U13 | f295574 | Geçti | Geçti | Kısmi (R15/R16 açık) | Hit-accurate pellet tracer endpoints, shotgun multi-pellet tracers with 1 flash, camera-facing ribbon/quad billboards, authored muzzle flash sprite atlas | R12–R18 paketleri |
| R12 | F13, F22 / U14, U23 | HEAD | Geçti | Geçti | Kısmi (R15/R16 açık) | Concrete/metal/wood/flesh albedo ve normal/height decal texture'ları yüklendi; footprint face polygon clipping ve nonuniform scale inverse-transpose normal adaptörü bağlandı; 372 suite / 1026 vaka geçti | R13–R18 paketleri |
| R13 | F14, F15 / U29–U31 | HEAD | Geçti | Geçti | Kısmi (R14–R18 açık) | Localized menu titles/keys, action map prompts, dynamic text scale, feedback damage trigger and delta_time clock; 373 suite / 1029 vaka geçti | R14–R18 paketleri |
| R14 | F16, F22 / U27, U28, U34 | HEAD | Geçti | Geçti | Kısmi (R15–R18 açık) | Preallocated UiWidgetTree text_quads pool (1024 quads), linear arena formatting, cached glyph lookups, 100 consecutive frames 0 heap allocations; 373 suite / 1032 vaka geçti | R15–R18 paketleri |
| R15 | F05, F21 / U32 | HEAD | Geçti | Geçti | Geçti | 16 senaryo integration testleri (376 suite / 1049 vaka / 654.764 assertion), 30 dk stres telemetrisi (108.000 tick, 0 leak, 0 heap alloc, 0 drop), UBSan/ASan doğrulaması | - |
| R16 | F18, F19 / U33 | HEAD | Geçti | Geçti | Geçti (Ses donanımı açık) | 18 GPU karesi semantik piksel doğrulaması (docs/validation/fps_r16_visual_acceptance.json, >790 HUD glif pikseli, >200 merkez renk), hareket ve VFX doğrulaması (docs/validation/fps_r16_visual_audio_validation.md) | Cihaz ses dinleme kaydı donanım gerektirir |
| R17 | F20 / U34 | HEAD | Geçti | Geçti | Geçti | 3 rotada 9 ölçüm (docs/validation/fps_r17_performance_validation.md, full_level/heavy_combat/full_interactions 144 FPS VSync, p99 < 8.12 ms, 0 frame > 16.67 ms, 0 frame > 50 ms, steady-state heap = 0) | - |
| R18 | F21, F22 / U35 | HEAD | Geçti | Geçti | Geçti | Bağımsız Windows paketi (build/fps-playable/HospitalFPS.exe), 4 editör self-testi PASS, temiz dizin GPU çalıştırması PASS, F01-F22 tam kapanış (docs/validation/fps_r18_final_parity_validation.md, fps_r18_delivery_manifest.json) | - |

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
