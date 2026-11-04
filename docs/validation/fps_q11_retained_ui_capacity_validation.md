# FPS Q11 Retained UI Layout, Capacity, and Resource Lifetime Validation

Date: 5 November 2026. Implementation milestone Q11 (D06 / R14).

## Implemented and verified

- Retained layout reconciliation and zero steady-state reshapes (`src/ui/ui_defs.h`, `src/ui/ui_widget_tree.h`, `src/ui/ui_widget_tree.c`, `src/ui/ui_widget_text_layout.h`, `src/ui/ui_widget_text_layout.c`):
  - Added `UiDirtyReason` bitfield flags (`UI_DIRTY_NONE = 0`, `UI_DIRTY_CONTENT = 1 << 0`, `UI_DIRTY_FONT = 1 << 1`, `UI_DIRTY_SCALE = 1 << 2`, `UI_DIRTY_LOCALE = 1 << 3`, `UI_DIRTY_BINDING = 1 << 4`, `UI_DIRTY_LAYOUT = 1 << 5`) to `UiWidget`.
  - Implemented `ui_widget_tree_begin_frame`, backing up prior widgets to `retained_widgets` and ping-ponging the preallocated quad storage between `text_quads` and `retained_quads`.
  - Implemented `ui_widget_text_layout_reconcile_retained` to reconcile new widgets with retained entries by index and content/font/scale/align/wrap signatures. Only modified attributes set dirty flags; unchanged widgets preserve shaped quads without re-measuring or reshaping.
  - Implemented `ui_widget_text_layout_retain_or_reshape` to copy cached quads into the active frame quad slice, incrementing `last_frame_reshape_count` only on genuinely dirty widgets.
  - Verified across 100 consecutive frames in `game.fps_ui_renderer` (`test_fps_ui_zero_heap`) that steady-state rendering results in `reshape_count == 0`, zero OS heap calls (`alloc_calls_after == alloc_calls_before`), and zero active leaked bytes.
- Quad and widget capacity limits without silent glyph loss (`src/ui/ui_defs.h`, `src/ui/ui_widget_tree.h`, `src/ui/ui_render_pass.h`, `src/ui/ui_render_pass.c`, `src/game/fps_ui_renderer.c`):
  - Sized `UI_MAX_TEXT_QUADS` to `2048U`, `UI_MAX_BATCH_QUADS` to `2048U`, and `UI_MAX_WIDGETS` to `128U` to accommodate full Turkish Help menus, all HUD cards with drop shadows, and maximum concurrent enemy bars.
  - Sized `UiWidgetTree` internal quad buffer to `UI_MAX_TEXT_QUADS * 2` (`quad_alloc_base`) for double-buffered retained frame preservation.
  - Enforced strict `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED` error propagation across `ui_widget_text_layout_reshape`, `ui_widget_text_layout_retain_or_reshape`, `ui_widget_tree_update_layout`, `ui_canvas_pass_execute`, and `fps_ui_renderer_prepare` when quad bounds are exceeded, preserving dirty state without silent text drop or corrupt vertex indices.
  - Added `ui_canvas_pass_get_uploaded_bytes` and `fps_ui_renderer_get_uploaded_bytes` to measure exact byte uploads per frame.

## Commands and results

- Compliance verifier: passed with 0 violations.
- Ninja Debug build: passed with 0 warnings and 0 errors (`-Werror`).
- Focused `ui.widget_tree`: 5 cases, 77 assertions, all passed.
- Focused `ui.widget_text_layout`: 3 cases, 8 assertions, all passed.
- Focused `ui.render_pass`: 4 cases, 75 assertions, all passed.
- Focused `game.fps_ui_renderer`: 6 cases, 503 assertions, all passed.
- Focused `FpsUiHudWidgets`: 4 cases, 1033 assertions, all passed.
- Focused `fps_ui_menu`: 11 cases, 116 assertions, all passed.
- Full CTest suite: 382 suites, 1097 cases, 660613 assertions, 100% passed, 0 failures, 0 leaked bytes.

## Q11 result

Q11 retained layout caching, dirty reason classification, zero steady-state reshapes, and quad capacity overflow enforcement gates pass. Proceed to Q12.

