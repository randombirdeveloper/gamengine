# Rule Module 02: Zero Magic Values, External Config, VFS Paths & Multi-Language `i18n`

## 1. Scope and Binding Force

This module eliminates every form of magic literal and hardcoding across the codebase: numeric constants, byte masks, strings, configuration parameters, filesystem paths, and natural-language text.

---

## 2. Zero Magic Values & Mandatory `#define` Constants

### MUST DO

- **MUST DO [CFG-M01]**: Define every compile-time constant—integers, floating-point thresholds, byte values (`uint8_t`), bitmasks, shift widths, character delimiters, array capacities, sentinel indices, version tags, config lookup keys, and locale lookup keys—using `#define` macros (or typed `enum` constants for discrete state sets) inside dedicated `<domain>/<module>_defs.h` headers.
- **MUST DO [CFG-M02]**: Use named constants in **every comparison, loop bound, bit operation, initialization, and return statement**, including zero-checks, unit increments, byte masks, and status comparisons (e.g., `COUNT_ZERO`, `INDEX_FIRST`, `BYTE_MASK_ALL`, `ALPHA_FULLY_OPAQUE_F32`, `STRING_TERMINATOR_CHAR`).
- **MUST DO [CFG-M03]**: Wrap all `#define` numeric expressions in parentheses and append explicit C17 type suffixes (`U`, `UL`, `ULL`, `F`) to prevent implicit signedness or precision-conversion warnings under `-Wconversion`.

### PROHIBITED

- **PROHIBITED [CFG-P01]**: Writing raw numeric literals (`0`, `1`, `-1`, `2`, `16`, `255`, `0xFF`, `3.14159f`, `0.001f`, `60`, `1024`) directly inside `.c` files or function signatures. Standard `<stdbool.h>` literals `true` / `false` and `<stddef.h>` `NULL` are the **only** permitted language keywords in expressions.
- **PROHIBITED [CFG-P02]**: Writing inline string literals (`"..."`) or character literals (`'a'`, `'/'`, `'\0'`) inside `.c` logic, comparisons, formatting calls, or lookup arguments. Every string key or delimiter token must be referenced via a `#define` constant from a `*_defs.h` header.
- **PROHIBITED [CFG-P03]**: Scattering `#define` constants inside `.c` implementation files where they cannot be audited centrally or shared cleanly with unit tests. Keep domain constants in `*_defs.h` headers.

---

## 3. Zero Hardcoded Runtime Values (External Configuration Mandate)

### MUST DO

- **MUST DO [CFG-M04]**: Load all runtime-tunable engine and gameplay values from external structured configuration files mounted via VFS (`@config://engine.cfg`, `@config://renderer.cfg`, `@config://audio.cfg`, `@config://input_bindings.cfg`, `@config://physics.cfg`).
- **MUST DO [CFG-M05]**: Externalize at minimum:
  - Window width, height, fullscreen mode, VSync policy, target frame rate, and DPI scaling policy.
  - Memory arena capacities (`permanent_arena_bytes`, `scene_arena_bytes`, `frame_arena_bytes`), ECS initial entity/component pool sizes, and render batch buffer capacities.
  - Camera orthographic viewport height, perspective field-of-view, near/far clip planes, and render layer sort ranges.
  - Physics fixed timestep duration, maximum substeps, gravity vector (`Vec3`), solver iteration counts, and collision layer masks.
  - Audio sample rate, channel count, mixer bus default volumes, and spatial attenuation curves.
  - Input deadzones, double-tap thresholds, action-to-device bindings, and active startup locale code.
- **MUST DO [CFG-M06]**: Validate every loaded configuration field against explicit schema bounds defined in `*_schema_defs.h` and return a typed `EngineResult` error (`ENGINE_RESULT_ERR_CONFIG_MISSING_KEY` or `ENGINE_RESULT_ERR_CONFIG_OUT_OF_RANGE`) when configuration data is malformed.
- **MUST DO [CFG-M07]**: Support runtime configuration overrides via CLI arguments and environment variable mappings without recompiling C source code.

### PROHIBITED

- **PROHIBITED [CFG-P04]**: Hardcoding fallback gameplay or window dimensions (such as `1280` x `720` or `60.0f` FPS) inside C initialization functions. Bootstrap defaults belong exclusively in external config files (and test fixtures supply explicit test config structs).

---

## 4. Zero Hardcoded Paths (Virtual File System & Manifest Mandate)

### MUST DO

- **MUST DO [CFG-M08]**: Route 100% of file reads and writes through the Virtual File System (`VfsContext`) using logical mount protocols (`@config://`, `@assets://`, `@locales://`, `@shaders://`, `@scenes://`, `@user://`).
- **MUST DO [CFG-M09]**: Discover root mount directories dynamically at bootstrap from CLI bootstrap flags or host platform base-path queries (`PlatformPaths` wrapper around SDL3 base/pref path APIs), configured via a single bootstrap mount manifest.
- **MUST DO [CFG-M10]**: Reference game assets in subsystems and scenes by logical `AssetId` handles resolved through external asset manifest tables—never by file extension or relative folder path.

### PROHIBITED

- **PROHIBITED [CFG-P05]**: Calling C standard `<stdio.h>` `fopen`, `freopen`, `remove`, or OS path APIs directly inside engine subsystems outside `src/vfs/vfs_backend_os.c`.
- **PROHIBITED [CFG-P06]**: Embedding OS-specific path separators (`'\\'`, `'/'`), drive letters (`"C:"`), relative parent traversals (`".."`), or literal asset filenames (`"sprites/player.png"`, `"fonts/arial.ttf"`) anywhere in C code.

---

## 5. Mandatory Multi-Language Localization (`i18n` / `l10n`)

### MUST DO

- **MUST DO [CFG-M11]**: Design every text-producing subsystem (`ui`, `input` binding prompts, accessibility labels, user-visible error dialogs, debug overlays, demo scenes) to be **100% locale-agnostic and UTF-8 native**.
- **MUST DO [CFG-M12]**: Resolve all human-readable text at runtime through `i18n_get_text(i18n_context, LOCALE_KEY_*)` or `i18n_format_text(i18n_context, LOCALE_KEY_*, params, param_count)` where `LOCALE_KEY_*` is a `#define` constant mapped to external locale catalogs (e.g., `@locales://en-US.loc`, `@locales://tr-TR.loc`).
- **MUST DO [CFG-M13]**: Support:
  - **Runtime Locale Hot-Swapping**: Switching active locale (e.g., `en-US` to `tr-TR`) updates all active UI labels immediately without restarting the engine or reloading scenes.
  - **Deterministic Fallback Chain**: If a key is absent in the active locale, fall back cleanly to the configured primary fallback locale and flag a diagnostic metric.
  - **Named Positional Interpolation**: External templates control word order across grammars (e.g., `"{player} scored {points}"` in English vs `"{player}, {points} puan kazandi"` in Turkish).
  - **Pluralization Categories**: Support zero/one/other plural rule resolution driven by locale metadata files.
  - **Locale-Driven Font & Glyph Ranges**: Load font assets and Unicode codepoint ranges (including Turkish `ĞğÜüŞşİıÖöÇç` and extended UTF-8 blocks) from locale descriptors rather than ASCII-only tables.

### PROHIBITED

- **PROHIBITED [CFG-P07]**: Hardcoding English, Turkish, or any natural-language words, menu titles, button labels, HUD strings, or error descriptions in `.c` or `.h` files.
- **PROHIBITED [CFG-P08]**: Concatenating localized fragments in C (`prefix + number + suffix`), assuming `1 byte == 1 character` (ASCII assumption), or truncating UTF-8 byte arrays mid-codepoint.

---

## 6. Compliant vs. Non-Compliant Reference

### Compliant Pattern

`src/ui/hud_locale_defs.h`:

```c
#ifndef UI_HUD_LOCALE_DEFS_H
#define UI_HUD_LOCALE_DEFS_H

#define HUD_LOCALE_KEY_SCORE_LABEL "ui.hud.score_label"
#define HUD_LOCALE_PARAM_PLAYER_NAME "player_name"
#define HUD_LOCALE_PARAM_SCORE_VALUE "score_value"
#define HUD_SCORE_FORMAT_PARAM_COUNT 2U
#define HUD_PARAM_INDEX_PLAYER 0U
#define HUD_PARAM_INDEX_SCORE 1U

#endif
```

`src/ui/hud_score_presenter.c`:

```c
#include "ui/hud_score_presenter.h"
#include "ui/hud_locale_defs.h"

EngineResult hud_score_presenter_build_text(
    const I18nContext *i18n_context,
    StringView player_name,
    StringView formatted_score,
    Utf8Buffer *out_buffer)
{
    I18nParam params[HUD_SCORE_FORMAT_PARAM_COUNT];

    if (i18n_context == NULL || out_buffer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    params[HUD_PARAM_INDEX_PLAYER].key = string_view_from_cstr(HUD_LOCALE_PARAM_PLAYER_NAME);
    params[HUD_PARAM_INDEX_PLAYER].value = player_name;
    params[HUD_PARAM_INDEX_SCORE].key = string_view_from_cstr(HUD_LOCALE_PARAM_SCORE_VALUE);
    params[HUD_PARAM_INDEX_SCORE].value = formatted_score;

    return i18n_format_text(
        i18n_context,
        HUD_LOCALE_KEY_SCORE_LABEL,
        params,
        HUD_SCORE_FORMAT_PARAM_COUNT,
        out_buffer);
}
```
