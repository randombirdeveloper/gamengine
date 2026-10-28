# Data Schema 03: Asset Manifests & Dimension-Agnostic `.scene` Format

## 1. Asset Manifest Schema (`data/manifests/*.manifest`)

Subsystems never load files by path or extension. Every asset is registered under a logical `asset_id` inside external `.manifest` files parsed by `src/assets/asset_manifest.c`:

```ini
[asset.hero_atlas_texture]
type = "texture_2d"
uri = "@assets://textures/characters_atlas.tex"
srgb = true
mipmaps = false

[asset.hero_sprite_atlas]
type = "sprite_atlas"
uri = "@assets://atlases/characters.atlas"
dependencies = ["asset.hero_atlas_texture"]

[asset.ui_font_noto]
type = "font_sdf"
uri = "@assets://fonts/noto_sans_multilang.fnt"
dependencies = ["asset.ui_font_noto_tex"]

[asset.sfx_coin_pickup]
type = "audio_clip"
uri = "@assets://audio/coin_pickup.wav"

[asset.crate_mesh_3d]
type = "mesh_3d"
uri = "@assets://meshes/wooden_crate.bmesh"

[asset.crate_material_3d]
type = "material_3d"
uri = "@assets://materials/wooden_crate.mat"
dependencies = ["asset.crate_albedo_tex", "asset.crate_normal_tex"]
```

---

## 2. Dimension-Agnostic Declarative `.scene` Schema (`data/scenes/*.scene`)

`src/scene/scene_serializer.c` deserializes entities purely by matching section component names against registered `ComponentReflectionDesc` tables (`src/scene/property_reflection.h`).

Notice how **both 2D scenes (Phase 6–7) and 3D / Hybrid scenes (Phase 8)** use the **exact same serializer, `Transform3D` component, `Hierarchy` component, and `Camera` component** without changing a single line of serialization code!

### Example A: Phase 6–7 Pure 2D Scene (`data/scenes/vertical_slice_2d.scene`)

```ini
[scene.header]
schema_version = 1
scene_id = "scene.vertical_slice_2d"

[entity.main_camera_2d]
components = ["Transform3D", "Camera", "AudioListener"]
Transform3D.position = (0.0, 0.0, 10.0)
Transform3D.rotation_quat = (0.0, 0.0, 0.0, 1.0)
Transform3D.scale = (1.0, 1.0, 1.0)
Camera.projection_kind = 1
Camera.ortho_vertical_extent = 18.0
Camera.ortho_zoom = 1.0
Camera.near_clip = 0.1
Camera.far_clip = 100.0

[entity.player_hero]
components = ["Transform3D", "Sprite2D", "Collider2D", "RigidBody2D"]
Transform3D.position = (-4.0, 1.5, 0.20)
Transform3D.rotation_quat = (0.0, 0.0, 0.0, 1.0)
Transform3D.scale = (1.0, 1.0, 1.0)
Sprite2D.atlas_asset = "asset.hero_sprite_atlas"
Sprite2D.region_name = "hero_idle_0"
Sprite2D.tint_rgba = (1.0, 1.0, 1.0, 1.0)
Sprite2D.render_layer = 2
Collider2D.shape_kind = 1
Collider2D.half_extents = (0.45, 0.85)
Collider2D.collision_layer = "player"
RigidBody2D.body_kind = 2
RigidBody2D.mass_kg = 65.0
RigidBody2D.gravity_scale = 1.0

[entity.player_weapon_anchor]
components = ["Hierarchy", "Transform3D", "Sprite2D"]
Hierarchy.parent_entity = "entity.player_hero"
Transform3D.position = (0.5, 0.1, 0.02)
Transform3D.rotation_quat = (0.0, 0.0, 0.0, 1.0)
Transform3D.scale = (1.0, 1.0, 1.0)
Sprite2D.atlas_asset = "asset.hero_sprite_atlas"
Sprite2D.region_name = "sword_iron"
Sprite2D.tint_rgba = (1.0, 1.0, 1.0, 1.0)
Sprite2D.render_layer = 2
```

### Example B: Phase 8 Hybrid 3D Scene (`data/scenes/vertical_slice_3d.scene`)

```ini
[scene.header]
schema_version = 1
scene_id = "scene.vertical_slice_3d"

[entity.main_camera_3d]
components = ["Transform3D", "Camera", "AudioListener"]
Transform3D.position = (0.0, 6.0, 14.0)
Transform3D.rotation_quat = (-0.18, 0.0, 0.0, 0.9836)
Transform3D.scale = (1.0, 1.0, 1.0)
Camera.projection_kind = 2
Camera.perspective_fov_radians = 1.047197
Camera.near_clip = 0.1
Camera.far_clip = 1000.0

[entity.sun_directional_light]
components = ["Transform3D", "Light3D"]
Transform3D.position = (0.0, 30.0, 0.0)
Transform3D.rotation_quat = (-0.3826, 0.1913, 0.0792, 0.9002)
Transform3D.scale = (1.0, 1.0, 1.0)
Light3D.light_kind = 1
Light3D.color_linear_rgb = (1.0, 0.97, 0.92)
Light3D.intensity_lux = 4.5
Light3D.casts_shadows = true

[entity.physics_crate_3d]
components = ["Transform3D", "StaticMesh3D", "Collider3D", "RigidBody3D"]
Transform3D.position = (2.0, 4.0, -3.0)
Transform3D.rotation_quat = (0.0, 0.2588, 0.0, 0.9659)
Transform3D.scale = (1.0, 1.0, 1.0)
StaticMesh3D.mesh_asset = "asset.crate_mesh_3d"
StaticMesh3D.material_asset = "asset.crate_material_3d"
Collider3D.shape_kind = 2
Collider3D.half_extents = (0.5, 0.5, 0.5)
Collider3D.collision_layer = "interactable"
RigidBody3D.body_kind = 2
RigidBody3D.mass_kg = 25.0
```
