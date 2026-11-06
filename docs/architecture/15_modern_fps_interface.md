# Modern FPS Interface

The game frontend uses one tactical visual language: dark navy surfaces, off-white text, coral primary actions, teal state indicators, and blue armor. Runtime RGBA values live in `data/configs/fps_ui.cfg`; the validated palette accepts either a complete section or legacy configuration without a palette. Partial or invalid palettes fail without overwriting the current palette.

`fps_ui_frontend` owns responsive landing, pause, save-slot, defeat, and victory layouts. Rendering and hit testing share the same button rectangles. The landing screen combines the hospital artwork, two-line title, operation brief, and left-aligned actions. Pause exposes save slots; slot metadata is queried before showing load/save cards. Escape returns from slots without unpausing or bypassing the originating screen.

Settings share the palette and use responsive columns, selected-tab indicators, translated field labels, a save footer, binding capture, page count, and draggable audio/FOV controls. The FPS preference is connected to the HUD performance overlay and persisted preferences load at interactive startup without overriding diagnostic window dimensions.

`fps_ui_hud_pass` assembles the HUD and performance display. Health is shown as a large number; owned loadout weapons can use the product artwork. Market cards and the selected-equipment preview use the same palette and existing product images.

Font assets are rasterized at 64px into 2048px atlases. The frontend has a dedicated linear RHI sampler; scene sampling stays independent. GPU view destruction releases the UI sampler on normal and failed initialization paths.

Optional `supplemental_catalog_uri` fields in the locale manifest merge frontend translations into the same i18n catalogs and fallback chain. Both language files remain below the per-file line limit. Missing supplemental files propagate errors with complete context cleanup; allocation sweeps cover supplemental loading.

Snapshot variants: default landing, 10 market, 11 pause, 12 general settings, 13 controls, 14 save slots, 15 audio, and 16 graphics. Gameplay variants remain available. Snapshot capture restores the prior menu state.

Validation includes screen geometry and focus at several sizes, live locale switching, slider drag/clamping/release, complete compact prices, save navigation, palette schema rollback, resource cleanup, allocation failure sweeps, and zero-heap HUD frames.
