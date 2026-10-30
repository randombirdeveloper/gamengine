# Editor-Engine Host ABI Architecture

## 1. Overview and Core Invariants

The `src/host` subsystem provides the canonical, in-process C17 Application Binary Interface (ABI) connecting the game engine (`engine.dll`) to the WPF Editor (`GameEngine.Editor`).

The architecture satisfies four non-negotiable invariants:
1. **Single Source of Truth**: The engine owns the authoritative scene state (`EcsWorld`), scene lifecycle (`SceneManager`), and runtime simulation. The editor acts as an unmanaged host front-end.
2. **Zero Leaks Across Boundary**: Every native allocation is handled by injected engine `Allocator` implementations. All unmanaged resources have symmetric destroy calls.
3. **Dimension-Agnostic Offscreen Viewports**: Viewport buffers are rasterized natively in 32-bit BGRA format and blitted directly to WPF `WriteableBitmap` via `Buffer.MemoryCopy`.
4. **ABI Version Lock**: `host_abi_version()` guarantees strict compatibility between `engine.dll` and `GameEngine.Editor`. Any version mismatch halts startup immediately.

## 2. Host Subsystem Module Map

| Module | Source Header / Implementation | Enforced Responsibility |
| :--- | :--- | :--- |
| `host_defs` | `src/host/host_defs.h` | ABI constants, version numbers, viewport colors, play states. |
| `host_log` | `src/host/host_log.h` / `.c` | Native log sink forwarding engine log events to unmanaged host callback. |
| `engine_host` | `src/host/engine_host.h` / `.c` | EngineHost lifecycle, fixed-step ticking, subsystem container. |
| `host_scene` | `src/host/host_scene.h` / `.c` | Scene creation, loading from VFS, saving to VFS, active scene queries. |
| `host_entity` | `src/host/host_entity.h` / `.c` | Entity creation, destruction, transform getters and setters, entity enumeration. |
| `host_history` | `src/host/host_history.h` / `.c` | Native undo/redo execution over `EditorHistory`. |
| `host_reflect` | `src/host/host_reflect.h` / `.c` | Component catalog discovery, field reflection, component attachment. |
| `host_viewport`| `src/host/host_viewport.h` / `.c` | Offscreen software rasterization for Scene and Game views. |
| `host_play` | `src/host/host_play.h` / `.c` | Play, Pause, Step, Stop runtime state machine. |

## 3. Memory and Data Flow

```
[WPF Editor (C#)]
       |
       | P/Invoke (NativeMethods / EngineHost.cs)
       v
[src/host C ABI (engine.dll)]
       |
       +---> [EcsWorld + SceneManager] (Entity and Scene State)
       +---> [EditorHistory]            (Command Undo / Redo)
       +---> [HostViewport]             (Offscreen 32-bit Rasterizer)
       |            |
       |            v
       |     [HostFrame Pixel Buffer] ---> [WPF WriteableBitmap]
       |
       +---> [HostPlay]                 (Fixed-Step Game Loop)
```

## 4. C# Interop Contract

- `EngineHost`: Managed container wrapping `IntPtr _handle`, implementing `IDisposable`.
- `HostSyncService`: Synchronizes editor scenes, created entities, and transform changes to native ECS.
- `EngineViewportControl`: WPF `Image` control bound to `WriteableBitmap`, rendering at native monitor refresh rate.
- `NativeMethods`: Strict `[DllImport("engine.dll", CallingConvention = CallingConvention.Cdecl)]` definitions.
