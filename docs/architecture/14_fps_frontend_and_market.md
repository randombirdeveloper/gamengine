# FPS Frontend and Market

Interactive focusable GPU windows start paused on the landing screen. Non-focusable benchmark windows retain direct gameplay startup. Headless modules retain their existing behavior.

The landing background and eleven shop product textures are manifest assets. `FpsGpuView` owns their GPU handles and releases them during normal teardown and partial initialization rollback. The UI renderer borrows these handles.

The shop groups weapons, ammunition, armor, and medical supplies into four columns on wide windows and two columns on narrow windows. Rendering and mouse hit testing share the same card rectangles. Left/right selects the nearest card in the adjacent direction; up/down traverses the catalog. Purchases retain the current selection.

The source atlas `data/assets/textures/fps_shop_atlas.png` was generated with OpenAI image generation for this project. It depicts the game catalog rather than copying the reference game's artwork. `scripts/cook_fps_shop_art.py` imports its four-column, three-row cells into alpha-preserving RGBA texture assets with a consistent 2:1 canvas.

Cook assets with `python scripts/cook_fps_shop_art.py data/assets/textures/fps_shop_atlas.png data/assets/textures`.

Export a landing preview with `engine_app.exe --project . --snapshot @user://landing-preview.bmp --width 1280 --height 720`. Add `--variant 10` for a shop preview. Snapshot export restores the prior menu state.

Tests exercise responsive geometry, non-overlap, per-card clicks, image submission, directional navigation, interactive landing startup, GPU resource rollback, localization, and snapshot lifetime. The larger asset manifest requires expanded allocation failure sweep budgets for weapon settings and reload timeline loading.
