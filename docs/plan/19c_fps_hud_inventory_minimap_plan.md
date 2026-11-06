# FPS HUD Inventory, Loadout Strip and Minimap Plan

## 1. Overview and Scope

This document details the architectural plan for Work Packages L02, M00, and M01:
- Package L02: Top HUD weapon loadout strip displaying Slot 1 and Slot 2 firearms with thumbnail icons, active highlights, and keycap badges.
- Package M00: Dimension-agnostic Minimap core subsystem (`fps_minimap.h` and `fps_minimap.c`) providing horizontal projection, room/door geometries, entity markers, and viewport clipping.
- Package M01: Minimap HUD rendering integration in `fps_ui_hud_widgets.c` and layout verification in `fps_hud_layout.c`.

All modules adhere strictly to ISO C17, 300-line ceilings, zero comments, zero magic literals, and 1:1 `.h`/`.c` and test pairing.

## 2. Package L02: Top HUD Loadout Strip and Weapon Thumbnails

### 2.1 Layout Geometry and Spatial Allocation
The loadout strip resides at top-center of the screen, safely positioned between the `header_rect` (top-left) and the new `minimap_rect` (top-right):

```c
#define FPS_HUD_LOADOUT_BASE_W 200.0f
#define FPS_HUD_LOADOUT_BASE_H 44.0f
#define FPS_HUD_SLOT_BOX_BASE_W 90.0f
#define FPS_HUD_SLOT_BOX_BASE_H 38.0f
#define FPS_HUD_THUMBNAIL_BASE_DIM 32.0f
```

In `FpsHudLayout`:
```c
typedef struct FpsHudLayout {
    UiRect status_rect;
    UiRect weapon_rect;
    UiRect header_rect;
    UiRect loadout_rect;
    UiRect minimap_rect;
    UiRect tooltip_rect;
    UiRect crosshair_rect;
    UiRect slot_box_rects[FPS_LOADOUT_FIREARM_CAPACITY];
    UiRect slot_thumb_rects[FPS_LOADOUT_FIREARM_CAPACITY];
    UiRect slot_keycap_rects[FPS_LOADOUT_FIREARM_CAPACITY];
    ...
```

Layout computation in `fps_hud_layout.c`:
- `loadout_rect.x = (screen_w - loadout_w) * 0.5f`
- `loadout_rect.y = margin`
- Contains two evenly spaced slot boxes for Slot 1 (key 1) and Slot 2 (key 2).

### 2.2 Thumbnail Icon Pipeline
Icons are authored as compact, pre-baked RGBA textures in `data/assets/textures/`:
- `fps_icon_ak47.tex`
- `fps_icon_p90.tex`
- `fps_icon_glock.tex`
- `fps_icon_shotgun.tex`
- `fps_icon_sniper.tex`
- `fps_icon_knife.tex`
- `fps_icon_empty.tex`

Registered in `data/manifests/fps_assets.json` and loaded into `FpsGpuView.albedos` during GPU asset initialization.

### 2.3 Widget Builder Contract
In `fps_ui_hud_widgets.c`:
`EngineResult fps_ui_hud_widgets_build_loadout(const FpsUiHudWidgetsContext *ctx)`:
1. Evaluates `snapshot->weapons.loadout[0]` and `loadout[1]`.
2. Draws slot background panels with subtle alpha.
3. If slot is active (`active_loadout_slot == index`), draws bright accent border (`FPS_UI_COLOR_HEALTH_FILL`).
4. If slot is inactive but occupied, draws dimmed neutral border (`FPS_UI_COLOR_TEXT_DIM`).
5. If slot is empty, draws faint dashed border and displays empty placeholder.
6. Renders weapon thumbnail texture quad inside thumbnail rect.
7. Draws "[1]" and "[2]" keycap indicator badges.

## 3. Package M00: Dimension-Agnostic Minimap Subsystem

### 3.1 Architectural Principles
The Minimap module (`examples/fps/src/game/fps_minimap.h` and `.c`) is strictly decoupled from SDL3, GPU hardware, and 2D-only assumptions:
- Projects 3D spatial points $(X_w, Y_w, Z_w)$ onto horizontal ground coordinates $(u, v) = (X_w, Z_w)$.
- Evaluates static hospital room AABBs and door hinge segments.
- Queries dynamic entities: player position/yaw, active monsters, and ground pickups.
- Clips all primitives against a rectangular or circular AABB viewport.
- Produces a deterministic, flat draw-command buffer consumable by any rendering frontend.

### 3.2 Data Structures and Definitions
In `examples/fps/src/game/fps_minimap_defs.h`:
```c
#define FPS_MINIMAP_MAX_ROOMS 8U
#define FPS_MINIMAP_MAX_DOORS 8U
#define FPS_MINIMAP_MAX_MARKERS 64U
#define FPS_MINIMAP_MARKER_PLAYER 0U
#define FPS_MINIMAP_MARKER_MONSTER 1U
#define FPS_MINIMAP_MARKER_PICKUP 2U
#define FPS_MINIMAP_DEFAULT_ZOOM 2.2f
#define FPS_MINIMAP_ARROW_LEN 6.0f
```

In `examples/fps/src/game/fps_minimap.h`:
```c
typedef struct FpsMinimapRoomGeom {
    UiRect rect;
    bool is_active_room;
    bool is_cleared;
} FpsMinimapRoomGeom;

typedef struct FpsMinimapDoorGeom {
    Vec2 p0;
    Vec2 p1;
    uint32_t state_color;
} FpsMinimapDoorGeom;

typedef struct FpsMinimapMarker {
    Vec2 position;
    Vec2 direction;
    uint32_t kind;
    uint32_t color;
    float radius;
} FpsMinimapMarker;

typedef struct FpsMinimapView {
    UiRect viewport;
    Vec3 focus_world_pos;
    float zoom_scale;
    float player_yaw_degrees;
    FpsMinimapRoomGeom rooms[FPS_MINIMAP_MAX_ROOMS];
    uint32_t room_count;
    FpsMinimapDoorGeom doors[FPS_MINIMAP_MAX_DOORS];
    uint32_t door_count;
    FpsMinimapMarker markers[FPS_MINIMAP_MAX_MARKERS];
    uint32_t marker_count;
} FpsMinimapView;
```

### 3.3 Core Function Signatures
```c
ENGINE_NODISCARD EngineResult fps_minimap_compute(
    const FpsHospital *hospital,
    const FpsPlayer *player,
    const FpsMonster *monsters,
    uint32_t monster_count,
    const FpsWeaponPickupWorld *pickups,
    UiRect viewport_rect,
    FpsMinimapView *out_view);
```

Projection math:
- World center offset: `dx = world_x - focus_x`, `dz = world_z - focus_z`.
- Viewport center: `cx = viewport.x + viewport.width * 0.5f`, `cy = viewport.y + viewport.height * 0.5f`.
- Screen coordinates: `sx = cx + dx * zoom`, `sy = cy + dz * zoom`.
- Boundary guard: clamp or cull coordinates outside `viewport`.

## 4. Package M01: Minimap HUD Rendering Pipeline

### 4.1 Layout Placement and Validation
In `fps_hud_layout.c`:
- `minimap_rect` is anchored at top-right corner:
  - `minimap_rect.x = screen_w - margin - minimap_dim`
  - `minimap_rect.y = margin`
  - `minimap_rect.width = FPS_HUD_MINIMAP_BASE_DIM * scale`
  - `minimap_rect.height = FPS_HUD_MINIMAP_BASE_DIM * scale`
- `fps_hud_layout_validate_no_overlap` guarantees:
  - `minimap_rect` does not overlap `header_rect` (top-left).
  - `minimap_rect` does not overlap `loadout_rect` (top-center).
  - `minimap_rect` does not overlap `crosshair_rect` or `weapon_rect`.

### 4.2 HUD Batch Drawing Execution
In `fps_ui_hud_widgets.c`:
`EngineResult fps_ui_hud_widgets_build_minimap(const FpsUiHudWidgetsContext *ctx)`:
1. Calls `fps_minimap_compute` to extract geometry and markers.
2. Renders minimap background panel (`FPS_UI_COLOR_PANEL_BG`) with border outline.
3. Renders room rectangles:
   - Dim gray fill for uncleared rooms.
   - Faint blue/slate fill for the player's current active room.
   - Neutral outline for walls.
4. Renders doors:
   - Green line segment for open doors.
   - Yellow line segment for closed doors.
   - Red line segment for locked doors.
5. Renders ground pickups:
   - Gold/cyan dots for floor weapons and cubes.
6. Renders active monsters:
   - Red dots for living monsters; blinking/bright red for monsters actively chasing the player.
7. Renders player avatar:
   - Centered white dot with directional arrow/chevron oriented toward `player_yaw_degrees`.

## 5. Verification and Test Fixtures

### 5.1 Unit Tests
New paired tests in `examples/fps/tests/game/test_fps_minimap.c`:
1. `test_fps_minimap_projection`:
   Validates world $(X, Z)$ correctly translates to screen $(u, v)$ under varying zoom factors.
2. `test_fps_minimap_room_and_door_extraction`:
   Asserts all 8 hospital rooms and doors populate corresponding geometry entries with matching states.
3. `test_fps_minimap_marker_culling`:
   Asserts markers outside the viewport are culled or clamped cleanly without array overflow.
4. `test_fps_minimap_oom_sweep`:
   Exercises full OOM injection against minimap builder, confirming 100% zero-leak teardown.
5. `test_fps_hud_layout_minimap_no_overlap`:
   Asserts `fps_hud_layout_validate_no_overlap` passes with both loadout strip and minimap integrated.
