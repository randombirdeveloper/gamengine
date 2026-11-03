# FPS U00–U14 Uygulama Kaydı

Başlangıç commit'i: `2a08a89`. Hedef: [U00–U14 rehberi](../plan/12_fps_implementation_guide.md).
Kullanıcıya ait `data/scenes/editor_autosave.scene` değişikliği korunur.

| Paket | Durum | Kanıt / açık kabul |
| :--- | :--- | :--- |
| U00 | Devam ediyor | Debug/Release 310 suite, 777 vaka, 593377 assertion; native GPU başlangıç görüntüsü ve hash envanteri alındı; performans ölçümü sürüyor. |
| U01–U14 | Başlamadı | Önceki paketin doğrulama kapısından sonra uygulanacak. |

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

Performans baseline: [?? native GPU ko?usu](fps_polish_baseline_performance.json). Bu yaln?z spawn-rotation ?l??m?d?r.

U03: B?y?k game lifecycle/bootstrap ve platform CMake kay?tlar? odakl? dosyalara ayr?ld?. Oynan?? input POD kontrat?, uzun API imzas?n? b?y?tmemek i?in bu yap?sal ad?mda haz?rland?; action/rebind ba?lamas? U04'te yap?lacak.
