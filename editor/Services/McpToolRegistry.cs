namespace GameEngine.Editor.Services;

public static class McpToolRegistry
{
    public static List<McpToolDefinition> GetRegisteredTools()
    {
        return
        [
            new("scene_get_hierarchy", "Returns full active scene hierarchy with entities, tags, and components."),
            new("scene_find_entity", "Finds entity by name or tag in the active scene."),
            new("scene_create_entity", "Creates a new entity in the scene with position, rotation, and scale."),
            new("scene_duplicate_entity", "Duplicates an existing entity with all attached components."),
            new("scene_generate_mario_level", "Generates a complete Mario-style 2D platformer level in the active scene."),
            new("scene_generate_dungeon_crawler", "Generates an authentic C17 top-down dungeon crawler template scene with 20 levels."),
            new("scene_save", "Saves the active scene to a target file path or default disk location."),
            new("scene_delete_entity", "Deletes an entity from the active scene by name or identifier."),
            new("scene_reparent_entity", "Sets or clears the parent entity for a child entity."),
            new("scene_set_entity_state", "Updates entity active, visible, or locked state."),

            new("transform_get", "Reads world and local transform (position, rotation, scale) of an entity."),
            new("transform_set", "Sets position, rotation, or scale of an entity with live synchronization."),
            new("transform_translate", "Translates an entity by a delta 3D vector (dx, dy, dz)."),
            new("transform_rotate", "Rotates an entity by delta Euler angles (pitch, yaw, roll)."),

            new("component_add", "Attaches an engine component (Mesh3D, Camera, Light, Rigidbody, Collider, Audio, Script, IK)."),
            new("component_remove", "Removes a component of given type from an entity."),
            new("component_inspect", "Inspects all property values of an attached component."),
            new("component_update", "Updates specific property values on a component."),

            new("model_import", "Imports 3D model (OBJ, GLTF, Blend) into assets and instantiates in scene."),
            new("model_convert_blender", "Converts a .blend file to GLTF using headless Blender execution."),
            new("model_create_primitive", "Spawns 3D primitive (Cube, Sphere, Plane, Cylinder) in scene."),
            new("material_configure", "Configures PBR material properties (albedo, roughness, metallic, emissive)."),

            new("anim_create_clip", "Creates a new animation clip with duration and frame rate."),
            new("anim_add_keyframe", "Adds keyframe to an entity property track on the timeline."),
            new("anim_playback", "Controls timeline animation playback (play, pause, stop, seek)."),
            new("ik_configure_chain", "Configures Two-Bone or FABRIK inverse kinematics chain on entity."),
            new("ik_solve_step", "Calculates inverse kinematics solution for given target coordinates."),

            new("physics_raycast", "Casts 2D or 3D ray in active scene returning hit entity and distance."),
            new("physics_apply_impulse", "Applies linear or angular impulse to entity rigidbody."),
            new("camera_set_active", "Selects the active camera entity driving the Game View."),
            new("camera_configure", "Modifies camera FOV, projection (Perspective/Ortho), and near/far planes."),
            new("viewport_set_mode", "Switches between Scene, Game, or 2D/3D viewport mode."),
            new("viewport_focus_entity", "Focuses editor viewport camera on target entity."),

            new("project_get_manifest", "Returns current project manifest settings and engine version."),
            new("asset_list", "Scans and lists assets categorized by models, textures, audio, scenes, scripts."),
            new("build_trigger", "Triggers Ninja build compilation of standalone engine executable."),
            new("simulation_control", "Controls game simulation runner (start, pause, step, stop)."),
            new("telemetry_get", "Reads real-time FPS, frame time, draw calls, and memory watermark metrics."),
            new("console_get_logs", "Retrieves buffered console logs with optional severity filter."),
            new("config_read_write", "Reads or writes engine configuration store key-value pairs.")
        ];
    }

    public static List<McpResourceDefinition> GetRegisteredResources()
    {
        return
        [
            new("engine://scene/active", "Active Scene", "Full active scene JSON hierarchy with all entities and components."),
            new("engine://scene/selected", "Selected Entity", "Details and component fields of the currently selected entity."),
            new("engine://assets/catalog", "Asset Catalog", "Catalog of all assets in data/assets categorized by type."),
            new("engine://telemetry/stats", "Engine Telemetry", "Current FPS, frame time, draw calls, and memory usage."),
            new("engine://console/logs", "Console Logs", "Recent console logs recorded by the editor log buffer.")
        ];
    }

    public static List<McpPromptDefinition> GetRegisteredPrompts()
    {
        return
        [
            new("audit_scene_3d", "Audits active 3D scene camera coverage, lighting, and performance."),
            new("generate_3d_environment", "Generates a complete 3D environment layout with meshes, lights, and collision."),
            new("generate_mario_platformer", "Generates and configures a complete Mario-style platformer game scene."),
            new("setup_character_ik", "Guides character limb IK chain setup with Two-Bone solver and pole vector.")
        ];
    }
}
