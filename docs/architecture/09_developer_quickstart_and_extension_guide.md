# Developer Quickstart and Subsystem Extension Guide

## 1. Quickstart: Building and Running in 60 Seconds

The engine and stüdyo editor are configured for rapid onboarding with zero friction.

### Prerequisites
- GCC 15.2 (MinGW-w64)
- CMake 3.26+ and Ninja 1.13+
- .NET 8.0 SDK (Windows Desktop workload for WPF Editor)

### Core Build and Test Commands

```powershell
ninja -C build/ninja-debug
ctest --test-dir build/ninja-debug --output-on-failure
powershell -NoProfile -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1
dotnet build editor/GameEngine.Editor.csproj
dotnet run --project editor/GameEngine.Editor.csproj
```

---

## 2. Editor Architecture and Synchronization Model

The editor follows a reactive, bidirectional synchronization model across four primary subsystems:

1. **Hierarchy Panel (`HierarchyView`)**:
   - Reflects the active scene entity tree in real time.
   - Binds `TreeViewItem.IsSelected` two-way with `Entity.IsSelected`.
   - Selecting any entity in the hierarchy instantly updates the Viewport gizmo and the Inspector.

2. **Viewport Canvas (`ViewportView`)**:
   - Dual-stage hit testing (`VisualTreeHelper` element hit test plus collider-aware geometric AABB bounds).
   - Moving or scaling entities via gizmos immediately updates `TransformComponent` properties.
   - Live updates propagate to the Inspector text fields via `INotifyPropertyChanged` in real time.

3. **Inspector Panel (`InspectorView`)**:
   - Reflects all attached entity components.
   - Two-way binding on Position, Rotation, and Scale: changes typed into inputs commit on `Enter` or focus loss, immediately redrawing the viewport and dispatching IPC packets.
   - Removing a component instantly refreshes the visual card list and marks the scene dirty.

4. **Play Mode Snapshot & Restore**:
   - When entering the Game View / in-editor simulation, the scene is snapshotted via `Scene.Clone()`.
   - Play mode modifies entities dynamically (enemy AI, damage, loot collection).
   - Exiting Game View restores the active scene to the exact pre-simulation snapshot.

---

## 3. How to Add a New ECS Component

Adding a new component to both the engine and editor requires three simple steps:

### Step A: Define C17 Engine Struct (`src/ecs/` or `src/game/`)
Declare constants and properties in dedicated headers:

```c
typedef struct CustomComponent {
    float custom_value;
    uint32_t flags;
} CustomComponent;
```

### Step B: Create Editor Model (`editor/Models/`)
Derive from `Component` and implement `INotifyPropertyChanged`:

```csharp
public sealed class CustomComponent : Component
{
    private float _customValue = 1.0f;
    public override string TypeName => "CustomComponent";
    public float CustomValue
    {
        get => _customValue;
        set { if (_customValue != value) { _customValue = value; OnPropertyChanged(); } }
    }
}
```

### Step C: Register in ComponentEditorBuilder (`editor/Views/ComponentEditorBuilder.cs`)
Add an inspection card row:

```csharp
else if (comp is CustomComponent custom)
{
    panel.Children.Add(CreateFloatRow("Custom Value", custom.CustomValue, v => { custom.CustomValue = v; onModified?.Invoke(); }));
}
```

The component is immediately inspectable, editable, and synchronized!

---

## 4. How to Create an Isolated Game with `engine.dll`

The engine exports a clean C ABI (`ENGINE_API`) and decouples game logic via `GameModuleVTable`:

```c
static EngineResult game_init(void *state, Allocator *allocator) { return ENGINE_RESULT_OK; }
static EngineResult game_update(void *state, float delta_time) { return ENGINE_RESULT_OK; }
static EngineResult game_render(void *state, void *render_context) { return ENGINE_RESULT_OK; }
static void game_shutdown(void *state) {}

ENGINE_API GameModuleVTable game_module_get_vtable(void) {
    GameModuleVTable vt = {0};
    vt.init = game_init;
    vt.update = game_update;
    vt.render = game_render;
    vt.shutdown = game_shutdown;
    return vt;
}
```

New games compile into standalone game DLLs and link dynamically against `engine.dll` with zero engine recompilation required.

---

## 5. Persistence and Scene Serialization Pipeline

All components are persisted through `SceneSerializer.cs`:
- Saving (`Ctrl+S` or `editor_autosave.scene`) maps every component into `EntityDto`.
- Loading reads JSON, constructs typed components, and attaches them to entities.
- Deep cloning is performed via `Scene.Clone()` and `SceneOperationService.CloneEntity()`.
