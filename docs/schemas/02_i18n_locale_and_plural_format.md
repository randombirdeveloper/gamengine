# Data Schema 02: Multi-Language `i18n` Catalogs, Pluralization & UTF-8 Font Ranges

## 1. Purpose

Every character displayed to a player, tester, or developer resolves dynamically through `I18nContext`. This specification locks the exact format of `@locales://locale_manifest.cfg` and `@locales://<tag>.loc` files so all AI agents maintain 100% locale parity and grammar independence.

---

## 2. Locale Manifest Schema (`data/locales/locale_manifest.cfg`)

Declares available locales, plural-rule families, fallback links, font assets, and required Unicode codepoint ranges (ensuring Turkish `ĞğÜüŞşİıÖöÇç` and punctuation glyphs are baked/loaded without hardcoded ASCII assumptions):

```ini
[locales.registry]
supported_tags = ["en-US", "tr-TR"]
primary_fallback_tag = "en-US"

[locale.en_US]
tag = "en-US"
display_name_native = "English (US)"
catalog_uri = "@locales://en-US.loc"
plural_rule = "one_other"
text_direction = "ltr"
primary_font_asset = "ui.font.noto_sans_sdf"
unicode_ranges = [32, 126, 160, 255]

[locale.tr_TR]
tag = "tr-TR"
display_name_native = "Türkçe (Türkiye)"
catalog_uri = "@locales://tr-TR.loc"
plural_rule = "turkish_one_other"
text_direction = "ltr"
uppercase_dotted_i_mode = true
primary_font_asset = "ui.font.noto_sans_sdf"
unicode_ranges = [32, 126, 160, 255, 286, 287, 304, 305, 350, 351]
```

### Turkish Case-Conversion Guardrail (`uppercase_dotted_i_mode`)

Standard ASCII `toupper('i') -> 'I'` and `tolower('I') -> 'i'` corrupt Turkish text (`'i' -> 'İ'` `U+0130`, `'ı'` `U+0131` `<-> 'I'`). `i18n_utf8.c` **MUST** inspect `uppercase_dotted_i_mode` from the active locale descriptor whenever performing case transforms!

---

## 3. Translation Catalog Format (`.loc`) & Side-by-Side Parity Example

Catalog files map hierarchical dot-separated semantic IDs (matching `*_locale_defs.h` macros) to UTF-8 strings containing named `{token}` placeholders and `.zero` / `.one` / `.other` plural suffixes.

### `data/locales/en-US.loc`

```ini
[app.window]
title = "Modular 2D/3D Engine Runtime"

[ui.menu]
start_game = "Start Game"
settings = "Settings"
language_label = "Language: {locale_name}"
quit_to_desktop = "Quit"

[ui.hud]
score_banner = "{player_name} scored {score_value} points"
interact_prompt = "Press [{binding_label}] to interact with {target_name}"
coins_collected.zero = "No coins collected"
coins_collected.one = "{count} coin collected"
coins_collected.other = "{count} coins collected"

[input.bindings]
key_space = "Space"
key_e = "E"
key_escape = "Esc"
gamepad_south = "A Button"

[debug.overlay]
frame_stats = "Frame: {frame_ms} ms | Draw Calls: {draw_calls} | Entities: {entity_count}"
arena_stats = "Frame Arena: {used_kb} / {cap_kb} KB"

[diag.errors]
config_missing_key = "Required configuration key [{key_path}] is missing."
vfs_mount_missing = "Virtual mount [{mount_scheme}] is not registered."
```

### `data/locales/tr-TR.loc`

Notice how `{target_name}` and `{binding_label}` reorder naturally for Turkish SOV grammar without changing a single line of C17 code:

```ini
[app.window]
title = "Modüler 2B/3B Oyun Motoru Çalışma Zamanı"

[ui.menu]
start_game = "Oyunu Başlat"
settings = "Ayarlar"
language_label = "Dil: {locale_name}"
quit_to_desktop = "Çıkış"

[ui.hud]
score_banner = "{player_name}, {score_value} puan kazandı"
interact_prompt = "{target_name} ile etkileşime geçmek için [{binding_label}] tuşuna basın"
coins_collected.zero = "Hiç altın toplanmadı"
coins_collected.one = "{count} altın toplandı"
coins_collected.other = "{count} altın toplandı"

[input.bindings]
key_space = "Boşluk"
key_e = "E"
key_escape = "Esc"
gamepad_south = "A Düğmesi"

[debug.overlay]
frame_stats = "Kare: {frame_ms} ms | Çizim Çağrısı: {draw_calls} | Varlık: {entity_count}"
arena_stats = "Kare Arenası: {used_kb} / {cap_kb} KB"

[diag.errors]
config_missing_key = "Zorunlu yapılandırma anahtarı [{key_path}] bulunamadı."
vfs_mount_missing = "Sanal bağlama noktası [{mount_scheme}] kayıtlı değil."
```

---

## 4. Mandatory Automated Catalog Parity Invariants

Every integration test build runs `test_vertical_slice_data_validation.c` enforcing:

1. **Exact Key Set Equality**: Every key defined in `en-US.loc` exists in `tr-TR.loc` and vice versa (`missing_keys == COUNT_ZERO`).
2. **Placeholder Set Equality**: For every key `K`, the set of `{token}` names in `tr-TR.loc[K]` equals the exact set of `{token}` names in `en-US.loc[K]` (regardless of token order).
3. **Valid RFC-3629 UTF-8**: `100%` of bytes across all `.loc` files pass `i18n_utf8_validate()`.
