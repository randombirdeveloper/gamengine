# FPS Q01 Font Cache Validation

Date: 4 November 2026. Base commit: `8a7d1a6` with the recorded Q01 working tree.

The UI renderer now owns independent regular and bold caches. Widget shaping selects a cache only when its exact font atlas pointer matches; a mismatched cache falls back to the requested atlas. Text shaping returns `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED` before writing beyond the caller buffer, and widget layout preserves dirty state while propagating shaping, formatting and layout failures.

Focused suites:

- `ui.text_shaper`: 4 cases, 37 assertions.
- `ui.widget_text_layout`: 3 cases, 8 assertions.

Native command: `engine_app.exe --snapshot @user://fps_q01_v4.bmp --width 1280 --height 720 --variant 4 --locale tr-TR`.

Executable SHA256: `C454F5087AEBA63AF1450878C18516486C9CC0A21A4A7C25AC311C39050E9C5E`.

Reviewed GPU frame: [1280×720 Turkish capture](../screenshots/fps_q01_font_cache_2026-11-04.png), SHA256 `0A4CCA33E3F2B98FA87DBD24F392F8629CF8C28BFD903B6F3877D0747626D923`. Turkish glyphs and regular/bold atlas sampling are readable. HUD box and ink overlap remains assigned to Q10 and is not accepted by Q01.
