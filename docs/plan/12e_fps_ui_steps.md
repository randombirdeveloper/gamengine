# U27–U31: Font ve UI Uygulama Rehberi

Üst rehber: [12_fps_implementation_guide.md](12_fps_implementation_guide.md).
Ön koşul: U26; health, damage, reload ve interaction presenter verileri hazır.
Görsel ölçüler, font kararı ve ekran matrisi: [11c](11c_fps_ui_typography.md).

## U27 — Font cook ve metin ölçümünü tamamla

**Dosyalar:** yeni offline font cook script'i, font import manifesti/lisansı; `loader_font_atlas`, `ui_text_shaper`, yeni font cache/text layout modülleri.

1. 11c'deki Noto Sans Regular/SemiBold dosyalarını sürüm/hash ile sabitle; dağıtım lisansını asset ağacına dahil et.
2. EN/TR katalogları, sayılar ve binding etiketlerinden glyph kümesi çıkar; Türkçe kod noktalarını cook başarısının şartı yap.
3. Alpha atlası, glyph metric ve ascent/descent/kerning kayıtlarını üret; boyut/DPI sınıflarını dış manifestte tanımla.
4. Mevcut font loader'ın boyut/UV/NaN/taşma kontrollerini tamamla; yeni metrik için gerekiyorsa sürümlü format ekle.
5. `ui_text_shaper` ölçüm ve çizim yollarını aynı metriklere bağla; kelime sınırı, uzun token ve UTF-8 güvenli bölme uygula.
6. FrameArena veya caller-owned çıktı buffer'ı destekle; mevcut per-shape kalıcı allocator tahsisini render sıcak yolundan çıkar.
7. Glyph lookup/cache anahtarlarına font/locale generation'ı koy; font reload sonrasında stale atlas metric kullanma.

**Test:** bütün Türkçe harfler, boş/çok uzun metin, eksik glif, bozuk UTF-8/font, kerning ve OOM.
**Çıkış:** ölçülen bounds ile çizilen glyph bounds eşleşiyor; atlas üretimi iki çalıştırmada aynı hash'i veriyor.
**Commit:** `feat(ui): cook localized fonts and reusable text layouts`.

## U28 — Native FPS HUD'ı GPU glyph batch'ine taşı

**Bağımlılık:** U27. **Dosyalar:** `ui_render_pass`, yeni `fps_ui_renderer`; `fps_gpu_frame`, `fps_gpu_assets`, `fps_hud_model`, UI shader'ları.

1. Önce tek label ve paneli gerçek GPU'da çiz; font texture/sampler/layout bağlantısını MockRHI kaydıyla karşılaştır.
2. Mevcut `UiCanvasPass` staging/index buffer ve batch yolunu kullan; UI koordinatlarını ortografik Mat4 ile projekte et.
3. U11/U22 presenter verilerinden health/tooltip ve mevcut HUD ekranlarını yeni backend'e bağla.
4. GPU HUD çalışınca native yoldaki tam CPU pixel clear/upload/composite zorunluluğunu kaldır; iki HUD üst üste çizilmesin.
5. Dungeon/software test yolu kendi ihtiyacını korusun; oyun anlamını/layout'u presenter'da paylaş, ikinci health/tooltip hesabı yazma.
6. UI vertex kapasitesi, 16-bit index sınırı ve batch bölmeyi test et; alpha sözleşmesini font/shader/blend'de aynı tut.
7. Resize/minimize/DPI/restore kaynak ömrünü denetle; atlas/pipeline her kare yaratılmasın.

**Çıkış:** gerçek native snapshot yeni fontu keskin gösteriyor; 1080p HUD için eski 540p bitmap büyütmesi kullanılmıyor.
**Commit:** `feat(ui): render native FPS HUD with GPU font and panel batches`.

## U29 — Responsive yerleşim ve tipografi rollerini uygula

**Bağımlılık:** U28. **Dosyalar:** yeni `fps_hud_layout`, `fps_ui_theme`; `fps_ui.cfg`, HUD presenter ve layout testleri.

1. 11c rol tablosunu font size/weight/line-height token'larına taşı; metin X ofsetlerini ölçüye bağlı alanlarla değiştir.
2. Sol alt durum, sağ alt silah, üst görev/istatistik ve merkez alt tooltip için anchor/min/max/safe-area tanımla.
3. Ana sayılar, etiketler ve yardımcı metinleri ayrı blok yap; reserve ile mag sayısını sabit sayı kolonlarında hizala.
4. 640x360 kompakt, 720p, 1080p ve 1440p layout profillerini uygula; öncelikli metni okunmaz boyuta küçültme.
5. Gürültü çubuğunu gerçek veri anlamıyla etiketle; bıçakta firearm ammo barı yerine yakın dövüş durumunu göster.
6. Metin ölçeği/DPI/framebuffer dönüşümlerini tek yerde hesapla; uzun EN/TR silah/eylem metinlerini satır kırmayla sığdır.
7. Layout testinde metin clipping, safe-area dışına çıkma ve bağımsız widget overlap kontrolü üret.

**Çıkış:** bütün hedef çözünürlüklerde can/ammo/tooltip rahat okunuyor; Türkçe metinler birbirine girmiyor.
**Commit:** `feat(ui): apply readable responsive FPS HUD typography and spacing`.

## U30 — Dinamik göstergeler ve bütün oyun ekranlarını bitir

**Bağımlılık:** U29. **Dosyalar:** enemy bar, tooltip, reload ve menü presenter/layout alt modülleri; `fps_hud_texts`, EN/TR katalogları ve input action kayıtları.

1. NPC head anchor'ını interpolasyonlu pose'dan al; aynı camera matrix ile projekte et, LOS ve near-plane kurallarını koru.
2. Çok NPC'de bar istifle/önceliklendir; gerçek health oranı ve gecikmeli arka dolgu kullan, duvar arkasına bar çizme.
3. Keycap+eylem+sebep tooltip'ini U22 focus'tan çiz; rebind veya dil değişiminde ölçümü aynı karede yenile.
4. Reload progress'i U20 state/marker zamanından türet; iptal/slot değişimi ve magazine-absent durumunu doğru göster.
5. Pause, resume/restart, yardım/tuş, dil/metin ölçeği ve sonuç ekranlarını yeni font/layout'a geçir.
6. Gerçek klavye/fare focus/hover/pressed eylemlerini bağla; yalnız görsel buton çizip işlevsiz bırakma.
7. Kullanıcı UI tercihlerini gerekiyorsa sürümlü `@user://` override dosyasına yaz; bozuk dosyada doğrulanmış ana config'e dön.

**Test:** tüm ekran durumları, F10 pause dahil, tuş atama, canlı/ölü hedef, bütün silahlar ve eksik katalog fallback'i.
**Çıkış:** native oyunun hiçbir FPS ekranı eski sıkışık font/layout'ta kalmadı; menü eylemleri gerçekten çalışıyor.
**Commit:** `feat(ui): complete enemy health prompts reload and FPS menu screens`.

## U31 — UI efektleri, erişilebilirlik ve matris kabulünü kapat

**Bağımlılık:** U30. **Dosyalar:** UI transition/feedback modülleri, UI settings, snapshot senaryoları ve doğrulama raporu.

1. Tooltip fade, hit/kill marker, health dolgu, düşük ammo ve aktif slot geçişlerini olay/state kimliğiyle sür.
2. UI saatini dünya saatinden ayır; paused menü geçişleri ilerlerken reload/kapı/sedye marker'ları ilerlemesin.
3. Outline/drop shadow/panel alpha ile parlak ve karanlık arka planda kontrastı sağla; metin üzerine sürekli glitch/glow bindirme.
4. Reduced motion ve metin ölçeğini kullanıcı tercihine bağla; renk dışında ikon/metinle de kritik durumu anlat.
5. 11c çözünürlük/DPI/metin ölçeği matrisini locale ve ekran durumlarıyla temsilî kombinasyonlar halinde çalıştır.
6. Türkçe `İ/ı` dahil glif ve sayı ayrımını gerçek GPU görüntülerinde kontrol et; küçük pencerede gerekli bilgiyi koru.
7. U00 eski ekranıyla aynı kamera altında önce–sonra görüntüsü ve layout bounds raporu kaydet.

**Çıkış:** tüm UI kabul senaryoları kanıtlı; efektler bilginin görünürlüğünü ve okunabilirliğini azaltmıyor.
**Commit:** `feat(ui): polish FPS feedback transitions and accessibility`.
