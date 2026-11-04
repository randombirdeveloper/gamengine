# FPS Q10 UI Layout Flow, Readability, Menu Actions, and Real Frame Clock Validation

Date: 5 November 2026. Implementation milestone Q10 (D03, D04, D05 / R13).

## Implemented and verified

- Glyph-aware HUD and menu layout flow (`src/game/fps_hud_layout.c`, `src/game/fps_ui_renderer.c`, `src/game/fps_ui_hud_widgets.c`, `src/ui/ui_text_shaper.c`, `src/ui/ui_widget_text_layout.c`):
  - Fixed `fps_hud_layout_compute` padding subtraction (`pad * FPS_HUD_LAYOUT_F32_TWO`) and scaled `pad` and `gap` consistently by layout scale across all resolution profiles (`360p`, `720p`, `1080p`, `1440p`) and text scales (`1.0`, `1.25`, `1.5`).
  - Added single-line UTF-8 codepoint-boundary truncation (`ui_text_shaper_fit_single_line`) and normalized font scale `(target_fs / font->font_size) * layout_scale` in `fps_ui_renderer_add_text_box` so text measurement, wrapping (`max_width = rect.width / scale`), and rendering apply scale exactly once without breaking multi-byte Turkish UTF-8 sequences (`Ş`, `Ğ`, `Ü`, `Ö`, `Ç`, `İ`, `ı`).
  - Clamped initial negative left/top glyph overhang in `ui_text_shaper_shape_cached` and added `fps_ui_renderer_validate_ink_bounds` verifying screen-space shaped vertex ink bounds (`computed_rect.x + vertex.x * text_scale`), container box containment, canvas boundary containment, and pairwise non-overlap of primary HUD text, menu text, and interactive button hit-test rects across the full `2 locales (en-US, tr-TR) × 4 resolutions (640x360, 1280x720, 1920x1080, 2560x1440) × 3 text scales (100%, 125%, 150%)` matrix.
- Simultaneous magazine-absence warning and reload progress bar (`src/game/fps_ui_hud_widgets.c`):
  - Removed the early `return` on `!slot->reload.has_magazine` in `fps_ui_hud_widgets_build_weapon` so `NO MAG` (`FPS_HUD_NO_MAG`), `RELOADING` (`FPS_HUD_RELOADING`), and the reload progress bar render simultaneously without overlapping when reloading with an absent magazine.
  - Computed total multi-shell tube reload duration `stages[LOWER] + shells_to_insert * stages[INSERT] + stages[READY]` for `FPS_RELOAD_TYPE_SHOTGUN_TUBE` so reload bar width advances monotonically (`0..1`) across all inserted shells.
- Menu action state transitions, Help screen persistence, DPI mouse scaling, and atomic preference persistence (`src/game/fps_ui_menu.c`, `src/game/fps_ui_renderer.c`, `src/game/fps_game_events.c`, `src/game/fps_input.c`):
  - `fps_ui_menu_activate` and `fps_ui_menu_mouse_click` apply `FPS_MENU_ACTION_OPEN_HELP` (`active_screen = FPS_MENU_SCREEN_HELP`), `FPS_MENU_ACTION_BACK` (`active_screen = FPS_MENU_SCREEN_PAUSE`), `FPS_MENU_ACTION_CYCLE_TEXT_SCALE` (`1.0 -> 1.25 -> 1.5 -> 1.0`), and `FPS_MENU_ACTION_TOGGLE_LANGUAGE` (`en-US <-> tr-TR`) directly to menu state.
  - `fps_ui_renderer_prepare` preserves `FPS_MENU_SCREEN_HELP` while gameplay remains paused instead of resetting `active_screen` to `FPS_MENU_SCREEN_PAUSE` every frame.
  - `post_menu_action` synchronizes `i18n_set_locale`, `fps_hud_texts_refresh`, `theme.text_scale`, `feedback.reduced_motion`, layout recomputation, and atomic persistence to `@user://ui_preferences.cfg` via `fps_ui_menu_prefs_save`.
  - Connected `InputActionMap` to `FpsUiRenderer` for live binding prompt formatting on the Help screen, scaled mouse cursor coordinates by `(view->width / window->width, view->height / window->height)` for DPI alignment, and routed `ESC` (`FPS_ACTION_PAUSE`) while on `FPS_MENU_SCREEN_HELP` back to `FPS_MENU_SCREEN_PAUSE` without unpausing gameplay.
- Real engine render frame clock (`src/core/engine_app.c`, `src/game/game_registry.c`, `src/game/fps_game_module_bootstrap.c`, `src/game/fps_gpu_view.c`, `src/game/fps_gpu_frame.c`, `src/game/fps_ui_renderer.c`):
  - Propagated monotonic `(uint64_t frame_id, float frame_delta_time)` from `EngineApp` through `GameRegistry` and `FpsGameModule` to `FpsGpuView` and `FpsUiRenderer`.
  - Enforced single-consumption per `frame_id` (`last_consumed_frame_id == current_frame_id -> eff_dt = 0.0f`) so UI feedback and HUD timers advance once per rendered frame at `30`, `60`, `144`, and `240` FPS independently of `0`, `1`, or multiple fixed simulation ticks.

## Commands and results

- Compliance verifier: passed with 0 violations.
- Ninja Debug build: passed with 0 warnings and 0 errors (`-Werror`).
- Focused `game.fps_hud_layout`: 8 cases, 206 assertions, all passed.
- Focused `fps_ui_menu`: 11 cases, 116 assertions, all passed.
- Focused `FpsUiHudWidgets`: 4 cases, 1033 assertions, all passed.
- Focused `game.fps_ui_renderer`: 6 cases, 617 assertions, all passed.
- Focused `fps_ui_feedback`: 6 cases, 59 assertions, all passed.
- Full CTest suite: 382 suites, 1096 cases, 660475 assertions, 100% passed, 0 failures, 0 leaked bytes.

## Q10 result

Q10 layout flow, shaped ink-bounds matrix (`EN/TR × 360p/720p/1080p/1440p × 100%/125%/150%`), simultaneous `NO MAG` + reload progress, menu action transitions, preference persistence, and real render frame clock verification gates pass. Proceed to Q11.

