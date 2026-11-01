# Data Schema 01: VFS Mount Bootstrap & External Configuration Format

## 1. Purpose

To guarantee that **zero numbers, capacities, window sizes, physics constants, or OS paths** are ever hardcoded in C17 source code, every engine subsystem reads structured `.cfg` files parsed by `src/config/config_parser.c` and validated by `src/config/config_schema.c`.

---

## 2. Formal `.cfg` Grammar (EBNF)

Note that `.cfg` files obey the repository-wide **Zero-Comment Law**: configuration files contain strictly declarative sections and typed key-value assignments.

```ebnf
config_document = { section_block } ;
section_block   = "[" identifier_path "]" newline { assignment } ;
assignment      = identifier "=" value newline ;
identifier_path = identifier { "." identifier } ;
value           = boolean_lit
                | integer_lit
                | float_lit
                | quoted_utf8_string
                | vector_tuple
                | array_list ;
boolean_lit     = "true" | "false" ;
vector_tuple    = "(" float_lit "," float_lit [ "," float_lit [ "," float_lit ] ] ")" ;
array_list      = "[" [ value { "," value } ] "]" ;
```

---

## 3. Bootstrap Mount Configuration (`data/bootstrap/mounts.cfg`)

The sole CLI parameter passed to `engine_runtime` is `--bootstrap-mounts <path_to_mounts.cfg>` (or discovered relative to SDL3 `SDL_GetBasePath` inside `platform/backend_sdl3` using a single named bootstrap filename constant in `vfs_defs.h`).

```ini
[vfs.mounts]
config_root = "configs"
locales_root = "locales"
assets_root = "assets"
shaders_root = "shaders"
scenes_root = "scenes"
prefer_packed_archives = false
archive_extension = ".pak"

[vfs.user_sandbox]
organization_id = "aether_engine"
application_id = "modular_2d_3d_runtime"
```

---

## 4. Reference Core Engine Configurations (`data/configs/`)

### `data/configs/memory.cfg`

```ini
[memory.arenas]
permanent_arena_megabytes = 32
scene_arena_megabytes = 128
frame_arena_megabytes = 16
asset_stream_heap_megabytes = 256
default_alignment_bytes = 16
simd_alignment_bytes = 32
```

### `data/configs/engine.cfg`

```ini
[engine.loop]
fixed_simulation_hz = 60.0
max_frame_delta_clamp_seconds = 0.25
max_fixed_substeps_per_frame = 8
initial_scene_uri = "@scenes://vertical_slice_2d.scene"

[engine.ecs]
initial_entity_capacity = 16384
max_registered_components = 128
command_buffer_kilobytes = 512

[engine.localization]
startup_locale = "tr-TR"
fallback_locale = "en-US"
locale_manifest_uri = "@locales://locale_manifest.cfg"

[engine.logging]
minimum_severity = "info"
log_output_uri = "@user://logs/engine_session.log"
ring_buffer_entry_capacity = 1024
```

### `data/configs/renderer.cfg`

```ini
[renderer.window]
title_locale_key = "app.window.title"
initial_width_pixels = 1600
initial_height_pixels = 900
min_width_pixels = 640
min_height_pixels = 360
window_mode = "windowed"
resizable = true
high_dpi_enabled = true

[renderer.rhi]
present_mode = "vsync"
msaa_sample_count = 1
enable_depth_stencil = true
depth_format = "d32_float"
clear_color_linear_rgba = (0.06, 0.07, 0.10, 1.0)
clear_depth_value = 1.0

[renderer.passes_2d]
max_sprites_per_batch = 16384
tilemap_chunk_width_tiles = 32
tilemap_chunk_height_tiles = 32
default_sprite_sampler = "nearest_clamp"
default_2d_layer_z_thickness = 0.01

[renderer.camera_defaults]
default_projection = "orthographic"
ortho_vertical_world_units = 18.0
ortho_default_zoom = 1.0
perspective_vertical_fov_degrees = 60.0
near_clip_plane = 0.1
far_clip_plane = 1000.0
```

### `data/configs/physics.cfg` & `data/configs/audio.cfg`

```ini
[physics.world_2d]
gravity_vec3 = (0.0, -24.5, 0.0)
velocity_solver_iterations = 8
position_solver_iterations = 3
spatial_grid_cell_size_units = 2.0
broadphase_initial_proxy_capacity = 8192

[physics.world_3d]
gravity_vec3 = (0.0, -9.81, 0.0)
velocity_solver_iterations = 10
position_solver_iterations = 4
bvh_fat_aabb_margin_units = 0.15

[physics.layers]
layer_names = ["environment", "player", "enemy", "projectile", "trigger", "interactable"]

[audio.device]
sample_rate_hz = 48000
output_channels = 2
mix_chunk_frames = 1024
max_active_voices = 64

[audio.buses]
master_gain = 1.0
music_gain = 0.75
sfx_gain = 0.90
voice_gain = 1.0
ui_gain = 0.85

[audio.spatial_3d]
min_attenuation_distance = 1.5
max_attenuation_distance = 45.0
rolloff_factor = 1.0
default_2d_listener_z_offset = 5.0
```
