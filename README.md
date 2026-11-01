# 🎮 Aether Engine — Next-Generation 2D/3D Game Engine & Studio Editor

[![Language](https://img.shields.io/badge/Language-Pure%20ISO%20C17%20(-std=c17)-00599C?logo=c&logoColor=white)](src/)
[![Platform Layer](https://img.shields.io/badge/Platform-SDL3%20(SDL__GPU%20%2F%20Audio%20%2F%20Events)-blue?logo=sdl&logoColor=white)](src/platform/)
[![Editor Framework](https://img.shields.io/badge/Editor-.NET%208%20%7C%20C%23%2012%20WPF%20Studio-512BD4?logo=dotnet&logoColor=white)](editor/)
[![Build System](https://img.shields.io/badge/Build-Ninja%20%7C%20CMake%20Presets-orange?logo=ninja&logoColor=white)](CMakePresets.json)
[![Architecture](https://img.shields.io/badge/Architecture-Decoupled%20Core%20%2F%20Data--Oriented%20ECS-brightgreen)](docs/architecture/)
[![Quality Gate](https://img.shields.io/badge/Quality-Zero%20Warnings%20(-Werror)%20%7C%200%20Comments%20%7C%20%3C=300%20Lines-success)](docs/rules/)
[![Test Suite](https://img.shields.io/badge/Tests-273%20Suites%20%7C%20711%20Passed%20(0%20Leaks)-success)](tests/)
[![Dimension](https://img.shields.io/badge/Dimensionality-2D--First%20%7C%203D--Ready%20Unified%20Math-blueviolet)](src/math/)
[![i18n](https://img.shields.io/badge/i18n-EN%20%7C%20TR%20Multi--Language-orange)](data/locales/)
[![License](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

High-performance, memory-safe 2D/3D game engine and Visual Studio-grade studio editor engineered in strict ISO C17 and C# .NET 8 WPF. Designed with a 100% decoupled core, custom memory arenas, an SDL_GPU hardware backend, and zero game bloat.

---

## 🌟 Executive Overview

**Aether Engine** is an architectural tour-de-force built for real-time fidelity, determinism, and developer productivity:
- **Zero Game Bloat in Engine Core**: The engine (`engine.dll`, `engine_app.exe`) contains zero hardcoded game logic. Games run as dynamic `GameModule` plugins or data-driven `.scene` manifests.
- **Custom Memory Arenas & Zero-Alloc Loops**: Hot game loops make zero OS heap allocations (`malloc`/`free` banned outside `src/memory/`). All systems use injected tracking, freelist, pool, and linear frame arenas.
- **Native In-Process C-ABI Gateway**: The C# Studio Editor links directly to `engine.dll` through 72 high-performance C entrypoints (`src/host/`), delivering live viewport rendering and undo/redo history with zero IPC latency.
- **2D-First Launch, 3D-Ready Core**: Subsystem boundaries use unified spatial mathematics (`Vec3`, `Quat`, `Mat4`, `Ray3`, `AABB3`, `Frustum`, `Transform3D`), ensuring 3D features integrate with zero breaking changes.
- **Hardware Abstraction via SDL3**: Modern graphics pipeline built on `SDL_GPU` supporting Vulkan, Direct3D12, and Metal alongside a deterministic software rasterizer (`sw3d`) with inverse-Z depth buffering.

---

## 📸 Visual Showcase

### Studio Editor Workspace & Multi-Panel Environment
![Aether Studio Editor Workspace](docs/screenshots/editor-workspace-preview.png)

### Free-Look Viewport, 2D/3D Grid & Gizmo Selection
![Scene Viewport & Multi-Tool Gizmos](docs/screenshots/scene-viewport-preview.png)

### Real-Time In-Editor Simulation & 60 FPS Game Runtime
![Game Runtime Viewport](docs/screenshots/game-runtime-preview.png)

### Visual Scripting Node Graph & Animator State Machine
![Visual Scripting & Animator State Machine](docs/screenshots/visual-script-animator-preview.png)

### Multi-Bus Audio Mixer Console & Real-Time Telemetry Profiler
![Audio Mixer Console & Profiler Graphs](docs/screenshots/audio-mixer-profiler-preview.png)

### Project Hub & Multi-Platform Executable Builder
| Multi-Template Project Hub | Multi-Platform Build & Package Studio |
| :---: | :---: |
| ![Project Hub](docs/screenshots/project-hub-preview.png) | ![Build Studio](docs/screenshots/build-export-preview.png) |

---

## 🏛️ System Architecture & Directory Topology

The codebase enforces a 1:1 `.h`/`.c` pairing where every file strictly stays under 300 physical lines:

```text
gamengine/
├── CMakeLists.txt & CMakePresets.json (Ninja generator presets)
├── src/
│   ├── core/           (Bootstrap, 60Hz pacer, time accumulator, game modules)
│   ├── math/           (Vec2/3/4, Quat, Mat4, AABB3, Ray3, Frustum, Transform3D)
│   ├── ecs/            (Archetype-free sparse set ECS, entity pool, command buffers)
│   ├── memory/         (Custom allocators, tracking, linear arena, frame arena, pools)
│   ├── renderer/       (RHI device, SDL_GPU backend, forward lit 3D, sprite batching, sw3d)
│   ├── physics/        (2D impulse & broadphase grid, 3D BVH solver, raycast hits)
│   ├── scene/          (Generic scene_json_loader, hierarchy, serializer, reflection)
│   ├── host/           (72 C-ABI functions bridging engine.dll directly to C# WPF)
│   ├── audio/          (5-bus mixer, 3D spatial distance rolloff, SDL3 audio stream)
│   ├── assets/         (Asset cooker .pak, hot-reload watcher, texture/mesh loaders)
│   ├── vfs/            (Virtual File System with logical @config, @scenes, @assets mounts)
│   └── blueprint/      (Visual scripting DAG nodes, compiler, and bytecode VM)
├── editor/             (C# .NET 8 WPF Studio Editor, DarkTheme, SVG vector icons)
├── tests/              (273 headless unit, boundary, OOM, and zero-leak test suites)
└── data/               (External configs, bilingual i18n locales, declarative scenes)
```

| Subsystem | Folder | Key Capabilities & Architectural Contracts |
| :--- | :--- | :--- |
| **`core`** | `src/core/` | Bootstrap orchestration, fixed-step pacer (60 Hz), time accumulator, and dynamic `GameModule` registry. |
| **`math`** | `src/math/` | Dimension-agnostic `Vec2/3/4`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum`, and `Transform3D`. |
| **`ecs`** | `src/ecs/` | High-throughput sparse-set Entity Component System handling 100k+ active entities with cache-friendly queries. |
| **`renderer`** | `src/renderer/` | Hardware RHI (`SDL_GPU`), 2D sprite batching, forward lit 3D, shadow depth passes, and software 3D rasterizer. |
| **`physics`** | `src/physics/` | 2D impulse solver, broadphase spatial grid, 3D BVH solver, continuous collision, and raycasting. |
| **`scene`** | `src/scene/` | Data-driven JSON parser (`scene_json_loader`), hierarchy graph, property reflection, and prefab instancing. |
| **`host`** | `src/host/` | In-process C-ABI native gateway (72 functions) bridging engine simulation directly into WPF `WriteableBitmap`. |
| **`editor`** | `editor/` | Professional dark-theme WPF IDE with Move/Rotate/Scale gizmos, 9-tab bottom drawer, and inspector reflection. |
| **`blueprint`** | `src/blueprint/` | Visual scripting DAG nodes, register allocator, linear bytecode compiler, and virtual machine. |
| **`assets`** | `src/assets/` | Asset cooker archive (.pak), hot-reload watcher, and loaders for textures, audio WAVs, fonts, and 3D OBJ meshes. |
| **`vfs`** | `src/vfs/` | Virtual File System routing logical mounts (`@config://`, `@scenes://`, `@assets://`, `@scripts://`). |
| **`audio`** | `src/audio/` | 5-channel audio mixer console (Master, BGM, SFX, UI, Voice) with 3D spatial distance attenuation. |
| **`config & i18n`** | `src/config/`, `src/i18n/` | Zero magic literals; external CFG store and bilingual dictionary engine (English / Turkish). |
| **`debug & test`** | `src/debug/`, `tests/` | 4-tier test runner (unit, boundary, OOM sweep, zero-leak audit) with 273 suites and 711 test cases. |

---

## ✨ Key Platform Features

### 🖥️ Professional Dark-Slate Studio Editor
- **Multi-Tool Transform Gizmos**: Precision Move (W), Rotate (E), and Scale (R) handles with numeric coordinate inputs.
- **9-Tab Bottom Drawer**: Project Browser, Console, Tile Palette, Visual Scripting, Animator, Mixer, Timeline, Profiler, and AI Brain.
- **Dynamic Property Inspector**: Automatic reflection mapping for all 22 components with instant two-way synchronization.
- **Visual Asset Explorer**: Two-pane tree navigation and tile grid with drag-and-drop scene placement.

### ⚡ Pure C17 ECS Simulation Core
- **Cache-Optimized Storage**: Archetype-free sparse sets guarantee linear array cache hits during transform and render passes.
- **Scale Tested**: Validated under continuous integration with 100,000 active entities and 50,000 sprites at 60 FPS.
- **Command Buffers**: Deferred structural mutation queues eliminate iterator invalidation during multi-system updates.

### 🎯 Dimension-Agnostic Physics & Spatial Audio
- **2D & 3D Unified Physics**: Seamlessly handles box/circle colliders, swept AABB raycasts, and 3D BVH tree intersections.
- **Multi-Bus 3D Sound**: Distance attenuation, stereo panning, gain fading, and individual channel solo/mute toggles.

### 📁 Virtual File System (VFS) Logical Mounts
- File paths route through URI schemes: `@config://`, `@scenes://`, `@assets://`, `@scripts://`, `@locales://`, `@shaders://`.
- Prevents hardcoded OS paths and allows transparent redirection between physical directories, archives (.pak), and memory mocks.

### 🤖 Model Context Protocol (MCP) AI Suite
- Integrated JSON-RPC 2.0 MCP server over stdio and named pipe (`\\.\pipe\AetherGameEngineMcp`).
- Exposes 36+ tools for AI-driven procedural level generation, component inspection, telemetry tracking, and asset manipulation.

### 📦 Multi-Platform Export Pipeline
- One-click build packaging targeting Windows x64 Native EXE, WebAssembly / WebGL2 HTML5, and Linux ELF.

---

## 📋 Technology Stack & Prerequisites

- **Native Toolchain**: MinGW-w64 GCC 15.2.0 (`-std=c17`, `-Wall -Wextra -Wpedantic -Werror`), POSIX threads, UCRT.
- **Build System**: Ninja 1.13+ configured exclusively through `CMakePresets.json` (CMake 3.26+).
- **Media & Hardware**: SDL3 (v3.2.0+ prebuilt binary distribution with `SDL_GPU`, `SDL_Audio`, and `SDL_Window`).
- **Studio Editor**: [.NET 8 SDK](https://dotnet.microsoft.com/) & C# 12 (WPF Desktop Runtime).
- **Target OS**: Windows 10/11 x64, with cross-platform ready headless execution.

---

## 🚀 Quick Start & Installation

### 1. Clone & Configure Build Presets

```bash
git clone https://github.com/randombirdeveloper/gamengine.git
cd gamengine

# Configure Ninja Debug preset via CMake
cmake --preset ninja-debug
```

### 2. Compile Engine & Run Test Suite

```bash
# Build engine libraries, DLL, and standalone executables
ninja -C build/ninja-debug

# Execute full 273-suite test battery (100% pass required)
ctest --test-dir build/ninja-debug --output-on-failure
```

### 3. Launch Studio Editor or Standalone Runtime

```bash
# Launch the C# .NET 8 WPF Studio Editor
dotnet run --project editor/GameEngine.Editor.csproj

# Run the native C17 engine directly with a scene
.\build\ninja-debug\engine_app.exe --scene @scenes://main.scene
```

---

## 🎮 Studio Controls & Shortcuts

| Context | Action | Shortcut / Keybind |
| :--- | :--- | :--- |
| **Editor Tools** | Hand / Viewport Pan | `Q` |
| **Editor Tools** | Move Gizmo | `W` |
| **Editor Tools** | Rotate Gizmo | `E` |
| **Editor Tools** | Scale Gizmo | `R` |
| **Viewport** | Focus on Selected Entity | `F` |
| **Viewport** | Reset Camera View | `H` |
| **Viewport** | 2D / 3D Mode Toggle | `F2` |
| **Simulation** | Play / Stop In-Editor | `Ctrl + P` (or Play Toolbar button) |
| **Simulation** | Run Standalone Game EXE | `F6` |
| **Operations** | Command Palette | `Ctrl + K` / `Ctrl + P` |
| **Operations** | Undo / Redo | `Ctrl + Z` / `Ctrl + Y` |
| **Operations** | Save Scene / Project | `Ctrl + S` / `Ctrl + Alt + S` |
| **Gameplay** | Move Hero | `W` `A` `S` `D` / Arrow Keys |
| **Gameplay** | Jump / Action / Attack | `Space` / `E` / Left Click |

---

## 🧪 Test Verification & Quality Gates

Every code modification passes three mechanical gatekeepers before acceptance:
1. **Constitutional Verifier** (`verify_compliance.ps1`): Confirms 0 code comments, <= 300 physical lines per file, 1:1 `.h`/`.c` pairings, zero magic literals, and SDL3 backend isolation.
2. **Ninja Strict Compilation**: Compiles under `-Werror` treating all warnings as fatal errors across both GCC and MSVC.
3. **Automated Memory Audit**: Proves 0 active allocated bytes on teardown, verifying clean partial-init rollback and 100% leak-free allocators across 590,267 assertions.
