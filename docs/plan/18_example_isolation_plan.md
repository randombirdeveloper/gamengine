# Master Plan 18: Engine Core and Example Game Decoupling

## 1. Context and Objective
The codebase previously housed both the Dungeon Crawler (2D/sw3d) and FPS Outbreak (3D) games directly inside the engine source tree. Initial steps moved source files to examples/dungeon and examples/fps, but the engine shared library (engine.dll) still statically links both games via engine_game.

The objective is complete decoupling:
1. Engine core must compile cleanly without any game dependencies.
2. Example games become dynamic modules (example_fps.dll, example_dungeon.dll) loaded via GameModuleLoader ABI v2.
3. Standalone executables and engine_app load dynamic game modules at runtime.
4. C# editor game-specific simulation handlers move to example editor extensions/plugins.
5. All tests, configurations, assets, and shaders separate cleanly.

## 2. Target Architecture
- Engine Core: Exposes generic C17 API and EngineGameModuleApi host services.
- Dynamic Game Modules: Export engine_game_module_query symbol conforming to EngineGameModuleApi.
- EngineApp: Takes --game or reads project.manifest / engine.cfg to dynamically load the target game module.
- Examples: Self-contained under examples/<game> with dedicated CMake targets, tests, configs, and assets.

## 3. Execution Roadmap
- Package P0: Baseline measurement, strict isolation audit script update with allowlist.
- Package P1: Engine contract neutralization (SkinnedMeshUniforms, startup scene, generic host queries, neutral editor palette).
- Package P2: GameModuleLoader runtime integration into EngineApp and scene flow, removing game_registry coupling.
- Package P3: Build separation (examples built as standalone SHARED libraries, ENGINE_BUILD_EXAMPLES option).
- Package P4: Test suite partition (standalone test runners for engine and each example).
- Package P5: Data and asset partition (game configs, manifests, scenes, shaders, assets).
- Package P6: C# editor decoupling (generic simulation pipeline, game simulation handlers to plugin).
- Package P7: Scripts, packaging, documentation, allowlist removal and final zero-warning verification.
