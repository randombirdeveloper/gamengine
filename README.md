<div align="center">
  <h1>Aether Engine</h1>
  <p>
    <strong>High-performance, memory-safe 2D/3D game engine &amp; Studio Editor built in strict ISO C17 and C# .NET 8 WPF.</strong><br />
    <sub>100% decoupled core, custom memory arenas, SDL_GPU hardware backend, sparse-set ECS, and zero game bloat.</sub>
  </p>

  <br />

  <p align="center">
    <a href="#system-architecture"><img src="https://img.shields.io/badge/ISO_C17-0F172A?style=for-the-badge&logo=c&logoColor=60A5FA" alt="Pure ISO C17" height="24" /></a>&nbsp;<a href="#system-architecture"><img src="https://img.shields.io/badge/SDL3_GPU-0F172A?style=for-the-badge&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCIgZmlsbD0ibm9uZSIgc3Ryb2tlPSIjMzhCREY4IiBzdHJva2Utd2lkdGg9IjIuMiIgc3Ryb2tlLWxpbmVjYXA9InJvdW5kIiBzdHJva2UtbGluZWpvaW49InJvdW5kIj48cmVjdCB4PSI0IiB5PSI0IiB3aWR0aD0iMTYiIGhlaWdodD0iMTYiIHJ4PSIyIi8%2BPHJlY3QgeD0iOSIgeT0iOSIgd2lkdGg9IjYiIGhlaWdodD0iNiIvPjxwYXRoIGQ9Ik05IDF2M00xNSAxdjNNOSAyMHYzTTE1IDIwdjNNMjAgOWgzTTIwIDE0aDNNMSA5aDNNMSAxNGgzIi8%2BPC9zdmc%2B" alt="SDL3 GPU" height="24" /></a>&nbsp;<a href="#key-platform-features"><img src="https://img.shields.io/badge/.NET_8_WPF-0F172A?style=for-the-badge&logo=dotnet&logoColor=818CF8" alt=".NET 8 WPF Studio" height="24" /></a>&nbsp;<a href="#quick-start"><img src="https://img.shields.io/badge/CMake_%2B_Ninja-0F172A?style=for-the-badge&logo=cmake&logoColor=F97316" alt="CMake and Ninja" height="24" /></a>&nbsp;<a href="#test-verification-and-quality-gates"><img src="https://img.shields.io/badge/711_Tests_0_Leaks-0F172A?style=for-the-badge&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCIgZmlsbD0ibm9uZSIgc3Ryb2tlPSIjMzREMzk5IiBzdHJva2Utd2lkdGg9IjIuMiIgc3Ryb2tlLWxpbmVjYXA9InJvdW5kIiBzdHJva2UtbGluZWpvaW49InJvdW5kIj48cGF0aCBkPSJNMTIgMjJzOC00IDgtMTBWNWwtOC0zLTggM3Y3YzAgNiA4IDEwIDggMTB6Ii8%2BPHBhdGggZD0ibTkgMTIgMiAyIDQtNCIvPjwvc3ZnPg%3D%3D" alt="711 Tests 0 Leaks" height="24" /></a>&nbsp;<a href="#license"><img src="https://img.shields.io/badge/MIT_License-0F172A?style=for-the-badge&logo=data%3Aimage%2Fsvg%2Bxml%3Bbase64%2CPHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCIgZmlsbD0ibm9uZSIgc3Ryb2tlPSIjQTc4QkZBIiBzdHJva2Utd2lkdGg9IjIuMiIgc3Ryb2tlLWxpbmVjYXA9InJvdW5kIiBzdHJva2UtbGluZWpvaW49InJvdW5kIj48cGF0aCBkPSJNMjEgOGEyIDIgMCAwIDAtMS0xLjczbC03LTRhMiAyIDAgMCAwLTIgMGwtNyA0QTIgMiAwIDAgMCAzIDh2OGEyIDIgMCAwIDAgMSAxLjczbDcgNGEyIDIgMCAwIDAgMiAwbDctNEEyIDIgMCAwIDAgMjEgMTZaIi8%2BPHBhdGggZD0ibTMuMyA3IDguNyA1IDguNy01TTEyIDIyVjEyIi8%2BPC9zdmc%2B" alt="MIT License" height="24" /></a>
  </p>

  <br />

  <p>
    <sub>
      <a href="#overview">Overview</a> &nbsp;·&nbsp;
      <a href="#visual-showcase">Showcase</a> &nbsp;·&nbsp;
      <a href="#system-architecture">Architecture</a> &nbsp;·&nbsp;
      <a href="#key-platform-features">Features</a> &nbsp;·&nbsp;
      <a href="#quick-start">Quick Start</a> &nbsp;·&nbsp;
      <a href="#studio-controls-and-shortcuts">Shortcuts</a> &nbsp;·&nbsp;
      <a href="#test-verification-and-quality-gates">Quality Gates</a> &nbsp;·&nbsp;
      <a href="#license">License</a>
    </sub>
  </p>
</div>

<br />

<p align="center">
  <img src="docs/screenshots/editor-workspace-preview.png" alt="Aether Studio Editor Workspace" width="96%" />
</p>

---

## Overview

**Aether Engine** is engineered for real-time fidelity, deterministic simulation, and developer productivity:

- **Zero Game Bloat in Engine Core:** The engine (`engine.dll`, `engine_app.exe`) contains zero hardcoded game logic. Games run as dynamic `GameModule` plugins or data-driven `.scene` manifests.
- **Custom Memory Arenas &amp; Zero-Alloc Loops:** Hot game loops make zero OS heap allocations (`malloc`/`free` banned outside `src/memory/`). Every subsystem uses injected tracking, freelist, pool, and linear frame arenas.
- **Native In-Process C-ABI Gateway:** The C# Studio Editor links directly to `engine.dll` through 72 high-performance C entrypoints (`src/host/`), delivering live viewport rendering and undo/redo history with zero IPC latency.
- **2D-First Launch, 3D-Ready Core:** Subsystem boundaries use unified spatial mathematics (`Vec3`, `Quat`, `Mat4`, `Ray3`, `AABB3`, `Frustum`, `Transform3D`) so 3D workflows integrate with zero breaking changes.
- **Hardware Abstraction via SDL3:** Modern graphics pipeline built on `SDL_GPU` (Vulkan, Direct3D12, Metal) alongside a deterministic software rasterizer (`sw3d`) with inverse-Z depth buffering.

---

## Visual Showcase

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/scene-viewport-preview.png"><img src="docs/screenshots/scene-viewport-preview.png" alt="Scene Viewport and Multi-Tool Gizmos" width="100%" /></a><br />
      <strong>Free-Look Viewport &amp; Transform Gizmos</strong><br />
      <sub>2D/3D grid switching and Move, Rotate &amp; Scale handles</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/game-runtime-preview.png"><img src="docs/screenshots/game-runtime-preview.png" alt="In-Editor Game Runtime" width="100%" /></a><br />
      <strong>Real-Time 60 FPS In-Editor Runtime</strong><br />
      <sub>Live simulation rendered directly through the C-ABI host</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/visual-script-animator-preview.png"><img src="docs/screenshots/visual-script-animator-preview.png" alt="Visual Scripting Node Graph and Animator State Machine" width="100%" /></a><br />
      <strong>Visual Scripting &amp; Animator State Machine</strong><br />
      <sub>DAG node graph compiler, bytecode VM &amp; state transitions</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/audio-mixer-profiler-preview.png"><img src="docs/screenshots/audio-mixer-profiler-preview.png" alt="Audio Mixer Console and Real-Time Telemetry Profiler" width="100%" /></a><br />
      <strong>5-Bus Audio Mixer &amp; Live Telemetry Profiler</strong><br />
      <sub>Spatial 3D attenuation and real-time frame/memory graphs</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/project-hub-preview.png"><img src="docs/screenshots/project-hub-preview.png" alt="Multi-Template Project Hub" width="100%" /></a><br />
      <strong>Multi-Template Project Hub</strong><br />
      <sub>Starter templates, recent projects &amp; workspace management</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/build-export-preview.png"><img src="docs/screenshots/build-export-preview.png" alt="Multi-Platform Build and Package Studio" width="100%" /></a><br />
      <strong>Multi-Platform Build &amp; Package Studio</strong><br />
      <sub>Export to Windows x64 EXE, WebAssembly/WebGL2, and Linux ELF</sub>
    </td>
  </tr>
</table>

---

## System Architecture

The codebase enforces strict 1:1 `.h`/`.c` pairing where every source file stays under 300 physical lines.

| Subsystem | Folder | Key Capabilities &amp; Contracts |
| :--- | :--- | :--- |
| **`core`** | `src/core/` | Bootstrap orchestration, fixed-step 60 Hz pacer, time accumulator, and dynamic `GameModule` registry |
| **`math`** | `src/math/` | Dimension-agnostic `Vec2/3/4`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum`, and `Transform3D` |
| **`ecs`** | `src/ecs/` | Archetype-free sparse-set Entity Component System validated at 100k+ active entities |
| **`renderer`** | `src/renderer/` | Hardware RHI (`SDL_GPU`), 2D sprite batching, forward lit 3D, shadow depth passes, and `sw3d` rasterizer |
| **`physics`** | `src/physics/` | 2D impulse solver, broadphase spatial grid, 3D BVH solver, continuous collision, and raycasting |
| **`scene`** | `src/scene/` | Data-driven JSON parser (`scene_json_loader`), hierarchy graph, property reflection, and prefab instancing |
| **`host`** | `src/host/` | In-process C-ABI native gateway (72 entrypoints) bridging simulation directly into WPF `WriteableBitmap` |
| **`editor`** | `editor/` | Dark-slate WPF IDE with Move/Rotate/Scale gizmos, 9-tab bottom drawer, and live inspector reflection |
| **`blueprint`** | `src/blueprint/` | Visual scripting DAG nodes, register allocator, linear bytecode compiler, and virtual machine |
| **`assets`** | `src/assets/` | Asset cooker archive (`.pak`), hot-reload watcher, and texture/WAV/font/OBJ mesh loaders |
| **`vfs`** | `src/vfs/` | Virtual File System routing logical mounts (`@config://`, `@scenes://`, `@assets://`, `@scripts://`) |
| **`audio`** | `src/audio/` | 5-channel audio mixer console (Master, BGM, SFX, UI, Voice) with 3D spatial distance rolloff |
| **`config & i18n`** | `src/config/`, `src/i18n/` | Zero magic literals; external CFG store and bilingual dictionary engine (English / Turkish) |
| **`debug & test`** | `src/debug/`, `tests/` | 4-tier test runner (unit, boundary, OOM sweep, zero-leak audit) — 273 suites / 711 test cases |

<details>
  <summary><strong>Directory Topology</strong></summary>

```text
gamengine/
├── CMakeLists.txt & CMakePresets.json   # Ninja generator presets
├── src/
│   ├── core/                            # Bootstrap, 60Hz pacer, time accumulator, game modules
│   ├── math/                            # Vec2/3/4, Quat, Mat4, AABB3, Ray3, Frustum, Transform3D
│   ├── ecs/                             # Archetype-free sparse set ECS, entity pool, command buffers
│   ├── memory/                          # Custom allocators, tracking, linear arena, frame arena, pools
│   ├── renderer/                        # RHI device, SDL_GPU backend, forward lit 3D, sprite batching, sw3d
│   ├── physics/                         # 2D impulse & broadphase grid, 3D BVH solver, raycast hits
│   ├── scene/                           # Generic scene_json_loader, hierarchy, serializer, reflection
│   ├── host/                            # 72 C-ABI functions bridging engine.dll directly to C# WPF
│   ├── audio/                           # 5-bus mixer, 3D spatial distance rolloff, SDL3 audio stream
│   ├── assets/                          # Asset cooker .pak, hot-reload watcher, texture/mesh loaders
│   ├── vfs/                             # Virtual File System with logical @config, @scenes, @assets mounts
│   └── blueprint/                       # Visual scripting DAG nodes, compiler, and bytecode VM
├── editor/                              # C# .NET 8 WPF Studio Editor, DarkTheme, SVG vector icons
├── tests/                               # 273 headless unit, boundary, OOM, and zero-leak test suites
└── data/                                # External configs, bilingual i18n locales, declarative scenes
```

</details>

---

## Key Platform Features

<table>
  <tr>
    <td width="50%" valign="top">
      <h3>Dark-Slate Studio Editor</h3>
      <ul>
        <li>Precision Move (<code>W</code>), Rotate (<code>E</code>), and Scale (<code>R</code>) gizmos with numeric inputs</li>
        <li>9-tab bottom drawer: Project Browser, Console, Tile Palette, Visual Scripting, Animator, Mixer, Timeline, Profiler, and AI Brain</li>
        <li>Automatic reflection inspector across 22 component types and drag-and-drop asset placement</li>
      </ul>
    </td>
    <td width="50%" valign="top">
      <h3>Pure C17 ECS &amp; Physics Core</h3>
      <ul>
        <li>Cache-friendly sparse sets validated at <strong>100,000 active entities</strong> and <strong>50,000 sprites at 60 FPS</strong></li>
        <li>Deferred command buffers eliminate iterator invalidation during multi-system ticks</li>
        <li>Unified 2D/3D collision, swept AABB raycasts, 3D BVH intersections, and 5-bus 3D spatial audio</li>
      </ul>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <h3>VFS Logical Mounts &amp; Export</h3>
      <ul>
        <li>URI-routed paths (<code>@config://</code>, <code>@scenes://</code>, <code>@assets://</code>, <code>@scripts://</code>, <code>@locales://</code>, <code>@shaders://</code>)</li>
        <li>Transparent redirection across physical folders, cooked <code>.pak</code> archives, and memory mocks</li>
        <li>One-click export targeting Windows x64 EXE, WebAssembly/WebGL2 HTML5, and Linux ELF</li>
      </ul>
    </td>
    <td width="50%" valign="top">
      <h3>Model Context Protocol (MCP) AI Suite</h3>
      <ul>
        <li>Integrated JSON-RPC 2.0 MCP server over stdio and named pipe (<code>\\.\pipe\AetherGameEngineMcp</code>)</li>
        <li>Exposes 36+ tools for procedural level generation, component inspection, telemetry tracking, and asset edits</li>
        <li>Bilingual EN / TR dictionary engine with zero hardcoded UI strings</li>
      </ul>
    </td>
  </tr>
</table>

---

## Quick Start

### Prerequisites
- **Native Toolchain:** MinGW-w64 GCC 15.2+ (`-std=c17 -Wall -Wextra -Wpedantic -Werror`), POSIX threads, UCRT
- **Build System:** CMake 3.26+ &amp; Ninja 1.13+ (`CMakePresets.json`)
- **Media &amp; Hardware:** SDL3 3.2.0+ (`SDL_GPU`, `SDL_Audio`, `SDL_Window`)
- **Studio Editor:** [.NET 8 SDK](https://dotnet.microsoft.com/) &amp; C# 12 WPF Desktop Runtime on Windows 10/11 x64

### Build, Test &amp; Launch

```bash
git clone https://github.com/randombirdeveloper/gamengine.git
cd gamengine

# Configure and compile with Ninja
cmake --preset ninja-debug
ninja -C build/ninja-debug

# Execute full 273-suite test battery (711 test cases, 0 leaks)
ctest --test-dir build/ninja-debug --output-on-failure

# Launch the C# .NET 8 WPF Studio Editor
dotnet run --project editor/GameEngine.Editor.csproj

# Or run the native C17 standalone runtime directly
.\build\ninja-debug\engine_app.exe --scene @scenes://main.scene
```

---

## Studio Controls and Shortcuts

| Context | Action | Shortcut |
| :--- | :--- | :--- |
| **Editor Tools** | Hand / Move / Rotate / Scale | `Q` / `W` / `E` / `R` |
| **Viewport** | Focus Entity / Reset Camera / 2D-3D Toggle | `F` / `H` / `F2` |
| **Simulation** | Play / Stop In-Editor · Run Standalone EXE | `Ctrl + P` · `F6` |
| **Operations** | Command Palette · Undo / Redo · Save Scene / Project | `Ctrl + K` · `Ctrl + Z/Y` · `Ctrl + S` / `Ctrl + Alt + S` |
| **Gameplay** | Move Hero · Jump / Action / Attack | `WASD` / Arrows · `Space` / `E` / Left Click |

---

## Test Verification and Quality Gates

Every modification passes three automated gates:
1. **Compliance Verifier (`verify_compliance.ps1`):** Enforces 0 code comments, `<= 300` physical lines per file, 1:1 `.h`/`.c` pairings, zero magic literals, and SDL3 backend isolation.
2. **Strict Compilation:** Zero warnings under `-Werror` across GCC and MSVC.
3. **Zero-Leak Memory Audit:** Verifies 0 active allocated bytes on teardown and clean partial-init rollback across 590,267 assertions.

---

## License

Released under the [MIT License](LICENSE).
