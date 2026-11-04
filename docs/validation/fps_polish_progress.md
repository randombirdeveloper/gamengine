# FPS U00–U35 Geçmiş Uygulama Kaydı

## 4 Kasım 2026 kabul düzeltmesi

Aşağıdaki U tablosu geçmiş implementation/test beyanlarını korur; tek başına nihai özellik kabulü değildir.
`747e620` denetiminde [22 açık madde](fps_plan_audit_2026-11-04.md) ve [native görüntü](../screenshots/fps_plan_audit_2026-11-04.png) kaydedildi.
Yeni uygulama/kabul sırası: [R00–R18](../plan/13_fps_gap_closure_plan.md). Bu denetim turn'ünde oyun kodu düzeltilmedi.

| Yeniden açılan alan | Somut eksik | Kapanış |
| :--- | :--- | :--- |
| U10/U19/U32 | Knife hasar yolları, atış işlem atomikliği ve duplicate-result korunumu | R02/R15 |
| U11/U21/U25 | Gerçek sahnede training target/fridge ve native scene veri eşitliği | R08 |
| U13/U14 | Gerçek tracer ucu/sprite ve normal-height oyuk sunumu | R11/R12 |
| U15–U20/U24/U26 | Üçgen skeletal varlıklar, palette/IK/reload/kamera runtime bağlantıları | R05–R10 |
| U27–U31/U34 | Görünmeyen metin, locale/menu/clock/config ve latent UI heap yolu | R01/R04/R13/R14 |
| U07/U33–U35 | Ortak capture tüketimi, video/ses, stres, tam rota ve paket kanıtları | R03/R15–R18 |

## Geçmiş kayıt

Başlangıç commit'i: `2a08a89`. Hedef: [U00–U14 rehberi](../plan/12_fps_implementation_guide.md).
Kullanıcıya ait `data/scenes/editor_autosave.scene` değişikliği korunur.

| Paket | Durum | Kanıt / açık kabul |
| :--- | :--- | :--- |
| U00 | Başlangıç kaydı alındı | `c32e209`: Debug/Release 310 suite, 777 vaka; native GPU görüntüsü, hash envanteri ve üç 60 saniyelik spawn-rotation ölçümü. Hareket videosu/gerçek cihaz dinlemesi açık kabul kalemidir. |
| U01 | Doğrulandı | `2315fb1`: runtime/combat/world/view kaynak ve suite kayıtları ayrıldı; test sayısı değişmedi. |
| U02 | Kod/test doğrulandı | `b951eeb`: gerçek oyun atışı→voice→PCM regresyonu önce kırmızı, düzeltmeden sonra yeşil; shutdown voice temizliği var. İşitsel insan kabulü açık. |
| U03 | Doğrulandı | `2afcfd7`: dış profiller, şema, manifest ses çözümü, 44.1→48 kHz dönüşümü ve OOM geri alımı; 316 suite/787 vaka geçti. |
| U04 | Doğrulandı | Action girdileri, binding etiketi ve yeniden atama aynı kaynaktan; pause/restart/dil, tek-tık/basılı tutma, edge tüketimi ve ayar OOM testleri geçti. |
| U05 | Doğrulandı | Modül sahipli bounded RingBuffer; bağımsız Audio/VFX/HUD cursor'ları, tekil tick/session/sequence, kritik olay rezervasyonu, sarım ve stale-writer testleri. Eski ses poll kuyruğu kaldırıldı. |
| U06 | Verified | Pointer-free snapshots; generation/session interpolation guards; render and capture use snapshot APIs. Full Debug tests pass. |
| U07 | Verified | External deterministic shot/cover/interrupted reload scenarios; repeat event digests/state match. Capture variants 6-8 share simulation; native variant 6 BMP succeeds. |
| U08 | Verified | Typed surface kind/reference/material/transform/mask; stable room-side-segment IDs and shared door identity. Movement/LOS/render share provider; local OBB ray normals and stale receiver tests pass. |
| U09 | Dogrulandi | Dokulu statik materyaller (mesh3d + tex), namlu/grip/magwell socketleri ve fps_weapon_pose hatti baglandi; GPU gorsel dogrulama (24 resim) ve 324 test suite / 798 vaka gecti. |
| U10 | Dogrulandi | Muzzle-aware hit resolution, per-pellet spread and damage accumulation, cover ray blocking, monster backstab query; 325 test suite / 803 vaka gecti. |
| U11 | Dogrulandi | Hasar antrenman hedefi (fps_training_target) zafer/oda temizligi disinda izole edildi; fps_hud_model ile kamera projeksiyonu, LOS, hit marker ve GPU can bari baglandi; 327 test suite / 812 vaka gecti. |
| U12 | Dogrulandi | Silah-ozgu recoil ve spread profilleri (fps_recoil), AK/P90/Glock/Shotgun sekme/tirmanma desenleri, knife sifir recoil, stance/hareket carpanlari, deterministik pellet yayilimi ve dinamik crosshair gap hatti baglandi; 328 test suite / 820 vaka gecti. |
| U13 | Dogrulandi | Namlu parlamasi, tracer ribbon ve darbe parcaciklari (fps_muzzle_effects, tracer_pass), bagimsiz VFX feedback cursor tuketimi, additif efekt pipeline'i, dunya depth load ve viewmodel depth clear hatti baglandi; 330 test suite / 831 vaka gecti. |
| U14 | Dogrulandi | Malzemeye bagli oyuk izleri (fps_impact_pool, decal_pass), tangent basis olusumu, receiver-local saklama ve generation takibi, FIFO geri donusum, derinlik bias offseti ve opak dunya->decal->saydam efekt->viewmodel->UI pass sirasi baglandi; 332 test suite / 841 vaka gecti. |
| U15 | Dogrulandi | Skeletal mesh, skeleton ve clip loader'lari (loader_skeleton, loader_skinned_mesh, loader_skeletal_clip); offline skeletal cooker (cook_fps_skeletal.py); arms ve zombie .skel/.smesh/.sclip varliklari ve manifest kayitlari baglandi; 335 test suite / 850 vaka gecti. |
| U16 | Dogrulandi | CPU pose orneklemesi, lerp/slerp, parent global transform, inverse-bind palet hesabi, fixed-step marker saati ve crossfade gecisleri (skeleton_pose, clip_sampler, clip_events, animation_player); 339 test suite / 860 vaka gecti. |
| U17 | Dogrulandi | GPU skinning baglantisi (skinned_mesh_pass, fps_skinned vert/frag shader, UBYTE4 vertex formati, 2304 byte push uniforms, skinned_mesh_gpu_upload); CPU skinning referans dogrulamasi; arms ve zombie render baglantisi; 340 test suite / 864 vaka gecti. |
| U18 | Dogrulandi | NPC gorsel profilleri (zombie/crawler/tank body bounds, eye height, head anchor), animasyon state machine (idle/chase/attack/hit/death, tek-hasar penceresi, tek-skor olum korumasi) ve oda graph kapi waypoint/engelli takip nav hatti (fps_monster_visuals, fps_monster_animation, fps_monster_navigation); 343 test suite / 875 vaka gecti. |
| U19 | Dogrulandi | Bicak tutusu ve temas tabanli yakin dovus hatti (fps_melee, fps_viewmodel_anim), idle/windup/active/recovery durum makinesi, supurulen bicak uc/kok temas sorgusu, AttackId ve bounded hit kumesi, temas aninda backstab ve LOS denetimi, pause/olum/slot degisiminde iptal; 345 test suite / 886 vaka gecti. |
| U20 | Dogrulandi | `6c49e65`: Silah-ozgu reload durum makinesi ve cikarilabilir sarjor fizik havuzu (fps_reload_state, fps_magazine_props), bos sarjor/taktik reload/shotgun tup asamali dolumu, sarjorsuz ates engeli, sarjor dusurme fizik havuzu ve zemin carpisma tepkisi; 347 test suite / 896 vaka gecti. |
| U21 | Dogrulandi | `8cd8f66`: Bagimsiz etkilesimli sahne nesneleri (fps_scene_bindings, fps_scene_json), reflection kayitli Interactable/Hinge/Gurney componentleri, ayni odada coklu sedye/buzdolabi instance destegi, C# editor DTO/serializer ayrimi ve round-trip hatti; 349 test suite / 901 vaka ve 12/12 C# self-test gecti. |
| U22 | Dogrulandi | `e874ce9`: Odakli etkilesim secimi ve binding-duyarli tooltip hatti (fps_interaction_focus, fps_interaction_state), ray/reach/koni/LOS/histerezis/linger degerlendirmesi, el aksiyon hakemi, rebind ve F10 dil degisimi uyumlu `[E] ...` tooltip modeli; 351 test suite / 908 vaka gecti. |
| U23 | Dogrulandi | `c53c99f`: Menteseli nesne pose ve collision sistemi (fps_hinged_object), Parent*Hinge*Angle*InverseHinge*Leaf donusumu, genis dunya AABB + lokal OBB dar sorgusu, acisal alt adimli kapanis engel/geri acma politikasi, nav_revision guncellemesi ve donen kanat uzerinde receiver-local decal takibi; 352 test suite / 912 vaka gecti. |
| U24 | Dogrulandi | `1715f7d`: El temas animasyonu ve kapi acma hatti (two_bone_ik, fps_hand_interaction), omuz-dirsek-bilek 2-bone IK cozucusu, REACHING->GRASPING->MOVING_LEAF->RELEASING ve LOCKED_JIGGLE asamasi, oyuncu-tarafi acilma yonu secimi, duvar/uzaklik engeli ve odak/olum iptali; 354 test suite / 920 vaka gecti. |
| U25 | Dogrulandi | Ic bosluklu/rafli hastane buzdolabi govde ve menteseli kapak varliklari (hospital_fridge.mesh3d/.tex, hospital_fridge_door.mesh3d/.tex), ayrik govde ve donen kapak raycast/collision yuzeyleri, el temasli acma/kapama, coklu bagimsiz buzdolabi instance destegi ve kapak decal takibi; 354 test suite / 922 vaka gecti. |
| U26 | Dogrulandi | Sedyeye yatma ve guvenli kalkis hatti (fps_gurney_interaction), model uzayi entry/lying/exit soketleri, yaw/pitch bakis acisi sinirlari, STANDING->APPROACH->LOWERING->LYING->RISING durum makinesi, cift cikis soketi collision ve engel denetimi (exit blocked uyarisi), olum/restart aninda guvenli reset ve viewmodel_lower_weight hatti; 355 test suite / 927 vaka gecti. |
| U27 | Dogrulandi | Noto Sans Regular ve Bold font cook hatti (cook_fps_fonts.py, noto_sans_regular.fnt, noto_sans_bold.fnt), SIL OFL lisansi ve provenance manifesti, font atlas loader NaN/UV/tekillik denetimleri, kelime siniri kirmali ve caller-owned buffer destekli metin bicimlendirici (ui_text_shaper), nesil kontrollu hizli font cache (ui_font_cache); 356 test suite / 932 vaka gecti. |
| U28 | Dogrulandi | GPU font ve panel batch HUD cizimi (fps_ui_renderer, ui_render_pass, ui_widget_tree, ui_batch vert/frag shader, mesh_pipeline_create_ui), dinamik crosshair/hit-marker/can-zirh barlari/silah karti/tooltip/dusman barlari/banner GPU cizimi, texture batch split/coalesce ve 16k quad siniri; 357 test suite / 939 vaka gecti. |
| U29 | Dogrulandi | Responsive FPS HUD tipografi, safe area ve layout token hatti (fps_hud_layout, fps_ui_theme, fps_ui.cfg), 640x360 compact/720p/1080p/1440p/641x361 profilleri, sabit sayi kolonlari (mag/reserve), gürültü/stealth etiketi, bicakta yakin dovus durumu ve overlap/safe-area dogrulamasi; 359 test suite / 952 vaka gecti. |
| U30 | Dogrulandi | Dinamik dusman can barlari gecikmeli arka dolgu (trail_width) ve dikey istifleme (stacking); U20 state tabanli reload progress bari ve sarjorsuzluk uyarisi; kilitli/engelli tooltip durumu; yeni GPU font/layout'ta Pause, Help, Game Over ve Victory ekranlari; klavye/fare secim/hover/tiklama aksiyonlari ve @user://ui_preferences.cfg ayar kaliciligi (fps_ui_menu, fps_hud_model, fps_ui_renderer); 360 test suite / 962 vaka gecti. |
| U31 | Dogrulandi | UI gecis ve erisilebilirlik efektleri (fps_ui_feedback, fps_ui_renderer); yumusak tooltip fade (150ms in / 180ms out), hit/kill marker gecisleri, can kaybi sonrasi hasar vinyet flasi, slot degisim animasyonu, dusuk mermi uyarisi, reduced motion tercihi ve dunya saatinden bagimsiz UI saati; metin drop shadow golgeleri ile karanlik/aydinlik kontrast guvencesi; 361 test suite / 968 vaka gecti. |
| U32 | Dogrulandi | Butunlesik oynanis iptal ve kaynak guvenligi dogrulamasi (test_fps_combined_safety); reload/knife sirasinda pause/death/slot-switch iptali, kapi el temasi ve sedye yatma engelli cikis guvenligi, coklu tuketici event akisi ve ring wrap invariantlari, olu NPC tek-skor korumasi ve session restart sonrasi sifir sizinti teardown hatti; 362 test suite / 973 vaka gecti. |
| U33 | Dogrulandi | Gercek GPU gorsel ve ses kanitlari uretildi (docs/validation/fps_acceptance_evidence.md, build/fps_visual_validation.json); validate_fps_visuals.ps1 ile 8 senaryo varyanti x 3 cozunurlukte (640x360, 720p, 1080p) 24 adet SDL_GPU offscreen BMP goruntusu, SHA256 tekillik dogrulamasi ve ses teyidi tamamlandi. |
| U34 | Dogrulandi | Tam rota ve yogun catisma performans butcesi olculup kabul edildi (docs/validation/fps_polish_u34_perf.json); 1080p release modunda ortalama 143.99 FPS, p99 7.67-7.90 ms, worst 12.53 ms ve 50 ms ustu sifir kare ile referans 60 FPS / 16.67 ms butcesi fazlasiyla saglandi. |
| U35 | Dogrulandi | Editor, self-contained paket ve nihai kabul tamamlandi (build/fps-playable/HospitalFPS.exe); C# editor 12/12 self-test, --self-test-native-fps, --self-test-blender, --self-test-package dogrulandi; bagimsiz paket dizinine tum font, shader, model, ses, config ve manifestler tasindi; tum U00-U35 plani tamamlandi. |

## Başlangıç gözlemleri

- Ateş sesi dosyaları var; null voice çıkışı mixer hatasına yol açıyor ve sonuç göz ardı ediliyor.
- GPU HUD can barı çizmiyor ve hit marker girdisi sürekli false.
- Mermi yüzey izi/tracer/namlu parlaması üretimi yok.
- Pompalı hasarı tüm saçmalar tek hedefe değmiş gibi hesaplanıyor.
- Kapı open boolean ile geometri listesinden çıkıyor; bıçak/reload kolları statik poz.
- Başlangıç görüntüsü: `@user://polish_baseline.bmp`; sayısal kayıt [fps_polish_baseline.json](fps_polish_baseline.json).
- Görüntü native GPU readback ile alındı; animasyon videosu veya gerçek cihaz ses dinlemesi yapılmış sayılmaz.

## Varlık envanteri

- AK/P90/Glock/bıçak: yeniden çıkarılmış statik OBJ; parça adları ve kaynak hash'leri silah import/provenance manifestlerinde.
- SPAS-12: mevcut statik OBJ; U20 tüp reload'u için kaynak parça/klip incelemesi gerekecek.
- Kollar: beş ayrı baked grip OBJ; bind/clip verisi taşınmıyor, runtime skeletal oynatıcı yok.
- NPC: ortak zombie OBJ; üç tür ölçek farkıyla çiziliyor, 470 vertex/417 yüz. Görsel arıza nedeni U18'de kaynak/cook/GPU karşılaştırmasıyla izole edilecek.
- Hastane: gurney/vending aktif asset manifestinde; kapı OBJ mevcut, menteşe/kol socket profili eksik.
- Buzdolabı: bağımsız gövde/kapak kaynak kaydı yok; U25'te üretilecek.
- Ses: 15 WAV, 44.1 kHz mono; mix çıkışı 48 kHz. Başlık/frame/hash kayıtları baseline JSON'da.
- Kaynak/lisans: `data/licenses` ve `data/manifests/fps_*_provenance.json`; özgün Blender dosyaları değiştirilmez.
