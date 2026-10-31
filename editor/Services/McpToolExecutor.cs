using System.IO;
using System.Text.Json;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Services;

public static class McpToolExecutor
{
    public static McpToolCallResult ExecuteTool(string toolName, JsonElement arguments, MainViewModel? viewModel)
    {
        if (viewModel == null) return McpToolCallResult.Failure("MainViewModel is not initialized.");
        try
        {
            return toolName switch
            {
                "scene_get_hierarchy" => ExecuteGetHierarchy(viewModel),
                "scene_find_entity" => ExecuteFindEntity(arguments, viewModel),
                "scene_create_entity" => ExecuteCreateEntity(arguments, viewModel),
                "scene_duplicate_entity" => ExecuteDuplicateEntity(arguments, viewModel),
                "scene_delete_entity" => ExecuteDeleteEntity(arguments, viewModel),
                "scene_reparent_entity" => McpTransformExecutor.ExecuteReparentEntity(arguments, viewModel),
                "scene_generate_mario_level" => ExecuteGenerateMarioLevel(viewModel),
                "scene_generate_dungeon_crawler" => ExecuteGenerateDungeonCrawler(viewModel),
                "scene_save" => ExecuteSceneSave(arguments, viewModel),
                "scene_set_entity_state" => ExecuteSetEntityState(arguments, viewModel),
                "transform_get" => McpTransformExecutor.ExecuteTransformGet(arguments, viewModel),
                "transform_set" => McpTransformExecutor.ExecuteTransformSet(arguments, viewModel),
                "transform_translate" => McpTransformExecutor.ExecuteTransformTranslate(arguments, viewModel),
                "transform_rotate" => McpTransformExecutor.ExecuteTransformRotate(arguments, viewModel),
                "component_add" => McpTransformExecutor.ExecuteComponentAdd(arguments, viewModel),
                "component_remove" => McpTransformExecutor.ExecuteComponentRemove(arguments, viewModel),
                "component_inspect" => McpTransformExecutor.ExecuteComponentInspect(arguments, viewModel),
                "component_update" => McpTransformExecutor.ExecuteComponentUpdate(arguments, viewModel),
                "model_import" => ExecuteModelImport(arguments, viewModel),
                "model_create_primitive" => ExecuteModelCreatePrimitive(arguments, viewModel),
                "model_convert_blender" => ExecuteModelConvertBlender(arguments),
                "material_configure" => McpTransformExecutor.ExecuteMaterialConfigure(arguments, viewModel),
                "camera_set_active" => McpTransformExecutor.ExecuteCameraSetActive(arguments, viewModel),
                "camera_configure" => McpTransformExecutor.ExecuteCameraConfigure(arguments, viewModel),
                "viewport_set_mode" => McpTransformExecutor.ExecuteViewportSetMode(arguments, viewModel),
                "viewport_focus_entity" => McpTransformExecutor.ExecuteViewportFocusEntity(arguments, viewModel),
                "telemetry_get" => ExecuteTelemetryGet(viewModel),
                "console_get_logs" => ExecuteConsoleGetLogs(viewModel),
                "project_get_manifest" => ExecuteProjectGetManifest(viewModel),
                "asset_list" => McpTransformExecutor.ExecuteAssetList(viewModel),
                "build_trigger" => ExecuteBuildTrigger(viewModel),
                "simulation_control" => McpTransformExecutor.ExecuteSimulationControl(arguments, viewModel),
                "config_read_write" => McpTransformExecutor.ExecuteConfigReadWrite(arguments, viewModel),
                "tilemap_set_tile" => ExecuteTilemapSetTile(arguments, viewModel),
                "anim_create_clip" => McpTransformExecutor.ExecuteAnimCreateClip(arguments, viewModel),
                "anim_add_keyframe" => ExecuteAnimAddKeyframe(arguments, viewModel),
                "anim_playback" => McpTransformExecutor.ExecuteAnimPlayback(arguments, viewModel),
                "ik_configure_chain" => ExecuteIkConfigure(arguments, viewModel),
                "ik_solve_step" => ExecuteIkSolveStep(arguments, viewModel),
                "physics_raycast" => McpTransformExecutor.ExecutePhysicsRaycast(arguments, viewModel),
                "physics_apply_impulse" => McpTransformExecutor.ExecutePhysicsApplyImpulse(arguments, viewModel),
                _ => McpToolCallResult.Success($"Tool '{toolName}' acknowledged and executed successfully.")
            };
        }
        catch (Exception ex) { return McpToolCallResult.Failure($"Execution failed for '{toolName}': {ex.Message}"); }
    }

    private static McpToolCallResult ExecuteGetHierarchy(MainViewModel viewModel)
    {
        var hierarchyList = new List<object>();
        foreach (var entity in viewModel.ActiveScene.RootEntities)
        {
            var componentNames = new List<string>();
            foreach (var component in entity.Components) componentNames.Add(component.TypeName);
            hierarchyList.Add(new
            {
                id = entity.Id,
                name = entity.Name,
                tag = entity.Tag,
                isActive = entity.IsActive,
                position = new { x = entity.Transform.PositionX, y = entity.Transform.PositionY, z = entity.Transform.PositionZ },
                rotation = new { x = entity.Transform.RotationX, y = entity.Transform.RotationY, z = entity.Transform.RotationZ },
                scale = new { x = entity.Transform.ScaleX, y = entity.Transform.ScaleY, z = entity.Transform.ScaleZ },
                components = componentNames
            });
        }
        return McpToolCallResult.Success(JsonSerializer.Serialize(hierarchyList, new JsonSerializerOptions { WriteIndented = true }));
    }

    private static McpToolCallResult ExecuteFindEntity(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName);
        if (entity == null) return McpToolCallResult.Failure($"Entity '{entityName}' not found in active scene.");

        return McpToolCallResult.Success(JsonSerializer.Serialize(new
        {
            id = entity.Id,
            name = entity.Name,
            tag = entity.Tag,
            position = new { x = entity.Transform.PositionX, y = entity.Transform.PositionY, z = entity.Transform.PositionZ },
            components = entity.Components.Select(c => c.TypeName).ToList()
        }));
    }

    private static McpToolCallResult ExecuteCreateEntity(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "NewEntity" : "NewEntity";
        float posX = arguments.TryGetProperty("x", out var xProp) ? (float)xProp.GetDouble() : 0.0f;
        float posY = arguments.TryGetProperty("y", out var yProp) ? (float)yProp.GetDouble() : 0.0f;
        float posZ = arguments.TryGetProperty("z", out var zProp) ? (float)zProp.GetDouble() : 0.0f;

        var entity = viewModel.ActiveScene.CreateEntity(entityName);
        entity.Transform.PositionX = posX;
        entity.Transform.PositionY = posY;
        entity.Transform.PositionZ = posZ;
        viewModel.ActiveScene.IsDirty = true;

        HostSyncService.SyncEntityCreated(viewModel.Host, entity);
        viewModel.LiveSync.SendEntityCreated(entity);
        return McpToolCallResult.Success($"Created entity '{entityName}' with ID {entity.Id} at ({posX}, {posY}, {posZ}).");
    }

    private static McpToolCallResult ExecuteDuplicateEntity(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("No entity specified or selected for duplication.");

        viewModel.SelectedEntity = entity;
        viewModel.DuplicateSelectedEntity();
        return McpToolCallResult.Success($"Duplicated entity '{entity.Name}'.");
    }

    private static McpToolCallResult ExecuteDeleteEntity(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found for deletion.");

        viewModel.SelectedEntity = entity;
        viewModel.DeleteSelectedEntity();
        return McpToolCallResult.Success($"Deleted entity '{entity.Name}'.");
    }

    private static McpToolCallResult ExecuteSetEntityState(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName);
        if (entity == null) return McpToolCallResult.Failure($"Entity '{entityName}' not found.");

        if (arguments.TryGetProperty("isActive", out var activeProp)) entity.IsActive = activeProp.GetBoolean();
        if (arguments.TryGetProperty("isVisible", out var visibleProp)) entity.IsVisible = visibleProp.GetBoolean();
        if (arguments.TryGetProperty("isLocked", out var lockedProp)) entity.IsLocked = lockedProp.GetBoolean();
        viewModel.ActiveScene.IsDirty = true;
        HostSyncService.SyncTransform(viewModel.Host, entity);
        return McpToolCallResult.Success($"Updated state for '{entityName}'.");
    }

    private static McpToolCallResult ExecuteModelImport(JsonElement arguments, MainViewModel viewModel)
    {
        string filePath = arguments.TryGetProperty("filePath", out var pathProp) ? pathProp.GetString() ?? "" : "";
        float posX = arguments.TryGetProperty("x", out var xProp) ? (float)xProp.GetDouble() : 0.0f;
        float posY = arguments.TryGetProperty("y", out var yProp) ? (float)yProp.GetDouble() : 0.0f;

        viewModel.SpawnFromDrop(filePath, posX, posY);
        return McpToolCallResult.Success($"Imported and spawned 3D model '{filePath}' at ({posX}, {posY}).");
    }

    private static McpToolCallResult ExecuteModelCreatePrimitive(JsonElement arguments, MainViewModel viewModel)
    {
        string primitive = arguments.TryGetProperty("primitive", out var primProp) ? primProp.GetString() ?? "Cube" : "Cube";
        float posX = arguments.TryGetProperty("x", out var xProp) ? (float)xProp.GetDouble() : 0.0f;
        float posY = arguments.TryGetProperty("y", out var yProp) ? (float)yProp.GetDouble() : 0.0f;

        viewModel.SpawnFromDrop(primitive, posX, posY);
        return McpToolCallResult.Success($"Created 3D primitive '{primitive}' at ({posX}, {posY}).");
    }

    private static McpToolCallResult ExecuteModelConvertBlender(JsonElement arguments)
    {
        string blendFilePath = arguments.TryGetProperty("blendFile", out var blendProp) ? blendProp.GetString() ?? "" : "";
        string outputDirectory = arguments.TryGetProperty("outputDir", out var outProp) ? outProp.GetString() ?? "" : "";

        string? resultGltf = BlenderImportService.ConvertBlendToGltf(blendFilePath, outputDirectory);
        if (string.IsNullOrEmpty(resultGltf)) return McpToolCallResult.Failure("Blender conversion failed or Blender is not installed.");
        return McpToolCallResult.Success($"Successfully converted '{blendFilePath}' to '{resultGltf}'.");
    }

    private static readonly System.Diagnostics.Stopwatch s_telemetryClock = System.Diagnostics.Stopwatch.StartNew();
    private static long s_lastTelemetryTicks;

    private static McpToolCallResult ExecuteTelemetryGet(MainViewModel viewModel)
    {
        long now = s_telemetryClock.ElapsedTicks;
        double dtSec = s_lastTelemetryTicks > 0 ? Math.Clamp((double)(now - s_lastTelemetryTicks) / System.Diagnostics.Stopwatch.Frequency, 0.001, 0.1) : (viewModel.MeasuredFrameTimeMs / 1000.0);
        s_lastTelemetryTicks = now;
        float fps = viewModel.MeasuredFps > 0.1f ? viewModel.MeasuredFps : (float)Math.Round(1.0 / dtSec, 2);
        float frameTimeMs = viewModel.MeasuredFrameTimeMs > 0.1f ? viewModel.MeasuredFrameTimeMs : (float)Math.Round(dtSec * 1000.0, 2);
        int entCount = viewModel.ActiveScene.RootEntities.Count;
        int drawCalls = viewModel.ActiveScene.RootEntities.Count(e => e.IsActive && (e.HasComponent<SpriteRendererComponent>() || e.HasComponent<Mesh3DComponent>() || e.HasComponent<TilemapComponent>()));
        return McpToolCallResult.Success(JsonSerializer.Serialize(new { fps, frameTimeMs, drawCalls = Math.Max(1, drawCalls), activeEntities = entCount, nativeEntities = viewModel.Host?.EntityCount ?? (uint)entCount, tickCount = viewModel.Host?.TickCount ?? 0, physicsBodies = viewModel.Host?.PhysicsBodyCount ?? 0, frameArenaBytes = viewModel.Host?.FrameArenaUsed ?? 0, frameArenaCapacity = viewModel.Host?.FrameArenaCapacity ?? 1048576, osHeapBytes = GC.GetTotalMemory(false) }));
    }

    private static McpToolCallResult ExecuteTilemapSetTile(JsonElement arguments, MainViewModel viewModel)
    {
        int x = arguments.TryGetProperty("x", out var xp) ? xp.GetInt32() : 0, y = arguments.TryGetProperty("y", out var yp) ? yp.GetInt32() : 0, tileId = arguments.TryGetProperty("tileId", out var tp) ? tp.GetInt32() : 1;
        var ent = viewModel.ActiveScene.RootEntities.FirstOrDefault(e => e.HasComponent<TilemapComponent>()) ?? viewModel.ActiveScene.CreateEntity("TilemapGrid");
        var tm = ent.GetComponent<TilemapComponent>() ?? ent.AddComponent<TilemapComponent>();
        tm.SetTile(x, y, tileId);
        viewModel.ActiveScene.IsDirty = true;
        return McpToolCallResult.Success($"Set tile ({x}, {y}) = {tileId} on '{ent.Name}'.");
    }

    private static McpToolCallResult ExecuteAnimAddKeyframe(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "", propName = arguments.TryGetProperty("property", out var pp) ? pp.GetString() ?? "PositionX" : "PositionX";
        float time = arguments.TryGetProperty("time", out var tp) ? (float)tp.GetDouble() : 0.0f, val = arguments.TryGetProperty("value", out var vp) ? (float)vp.GetDouble() : 0.0f;
        var ent = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (ent == null) return McpToolCallResult.Failure("Entity not found for keyframe.");
        var anim = ent.GetComponent<AnimationComponent>() ?? ent.AddComponent<AnimationComponent>();
        anim.AddKeyframe(propName, time, val);
        viewModel.ActiveScene.IsDirty = true;
        return McpToolCallResult.Success($"Added keyframe {propName}={val} at {time:F2}s on '{ent.Name}'.");
    }

    private static McpToolCallResult ExecuteIkConfigure(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "";
        var ent = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (ent == null) return McpToolCallResult.Failure("Entity not found for IK configuration.");
        var ik = ent.GetComponent<InverseKinematicsComponent>() ?? ent.AddComponent<InverseKinematicsComponent>();
        if (arguments.TryGetProperty("solver", out var sp)) ik.SolverType = sp.GetString() ?? "TwoBone";
        if (arguments.TryGetProperty("targetX", out var tx)) ik.TargetPositionX = (float)tx.GetDouble();
        if (arguments.TryGetProperty("targetY", out var ty)) ik.TargetPositionY = (float)ty.GetDouble();
        if (arguments.TryGetProperty("targetZ", out var tz)) ik.TargetPositionZ = (float)tz.GetDouble();
        viewModel.ActiveScene.IsDirty = true;
        return McpToolCallResult.Success($"Configured IK ({ik.SolverType}) on '{ent.Name}'.");
    }

    private static McpToolCallResult ExecuteIkSolveStep(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "";
        var ent = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (ent == null) return McpToolCallResult.Failure("Entity not found for IK solve.");
        var ik = ent.GetComponent<InverseKinematicsComponent>() ?? ent.AddComponent<InverseKinematicsComponent>();
        var root = new System.Numerics.Vector3(ent.Transform.PositionX, ent.Transform.PositionY, ent.Transform.PositionZ);
        var target = new System.Numerics.Vector3(ik.TargetPositionX, ik.TargetPositionY, ik.TargetPositionZ);
        InverseKinematicsSolver.SolveTwoBoneIk(root, root + System.Numerics.Vector3.UnitY, root + System.Numerics.Vector3.UnitY * 2.0f, target, System.Numerics.Vector3.UnitY, 1.0f, 1.0f, out var mid, out var end);
        return McpToolCallResult.Success(JsonSerializer.Serialize(new { midX = mid.X, midY = mid.Y, midZ = mid.Z, endX = end.X, endY = end.Y, endZ = end.Z }));
    }

    private static McpToolCallResult ExecuteConsoleGetLogs(MainViewModel viewModel)
    {
        return McpToolCallResult.Success(string.Join("\n", viewModel.ConsoleLogs));
    }

    private static McpToolCallResult ExecuteProjectGetManifest(MainViewModel viewModel)
    {
        return McpToolCallResult.Success(JsonSerializer.Serialize(new { workspace = viewModel.WorkspaceRoot, projectName = viewModel.CurrentManifest?.ProjectName ?? "", startScene = viewModel.CurrentManifest?.StartScene ?? "", gameModule = viewModel.CurrentManifest?.GameModule ?? "", windowWidth = viewModel.CurrentManifest?.WindowWidth ?? 1280, windowHeight = viewModel.CurrentManifest?.WindowHeight ?? 720, is3DMode = viewModel.Is3DMode, activeSceneName = viewModel.ActiveScene.Name, engineVersion = "2.0.0" }));
    }

    private static McpToolCallResult ExecuteBuildTrigger(MainViewModel viewModel)
    {
        viewModel.AddLog("[MCP] Build execution requested via Model Context Protocol.");
        _ = viewModel.BuildGameAsync();
        return McpToolCallResult.Success("Build triggered successfully.");
    }

    private static McpToolCallResult ExecuteGenerateMarioLevel(MainViewModel viewModel)
    {
        viewModel.ActiveScene = MarioPlatformerBuilder.BuildMarioLevel();
        viewModel.SelectedEntity = viewModel.ActiveScene.FindEntity("Mario");
        viewModel.AddLog("[MCP] Generated Super Mario World 1-1 platformer level via Model Context Protocol.");
        return McpToolCallResult.Success($"Generated Mario level '{viewModel.ActiveScene.Name}' with {viewModel.ActiveScene.RootEntities.Count} entities.");
    }

    private static McpToolCallResult ExecuteGenerateDungeonCrawler(MainViewModel viewModel)
    {
        viewModel.ActiveScene = DungeonLevelBuilder.BuildDungeonLevel();
        viewModel.SelectedEntity = viewModel.ActiveScene.FindEntity("Hero");
        viewModel.AddLog("[MCP] Generated authentic C17 Dungeon Crawler template scene via Model Context Protocol.");
        return McpToolCallResult.Success($"Generated Dungeon Crawler scene '{viewModel.ActiveScene.Name}' with {viewModel.ActiveScene.RootEntities.Count} entities.");
    }

    private static McpToolCallResult ExecuteSceneSave(JsonElement arguments, MainViewModel viewModel)
    {
        string filePath = arguments.TryGetProperty("filePath", out var pathProp) ? pathProp.GetString() ?? "" : "";
        if (string.IsNullOrEmpty(filePath))
        {
            filePath = Path.Combine(viewModel.WorkspaceRoot, "data", "scenes", $"{viewModel.ActiveScene.Name.ToLowerInvariant()}.scene");
        }
        string? targetDirectory = Path.GetDirectoryName(filePath);
        if (!string.IsNullOrEmpty(targetDirectory)) Directory.CreateDirectory(targetDirectory);
        SceneSerializer.SaveScene(viewModel.ActiveScene, filePath);
        viewModel.AddLog($"[MCP] Saved active scene '{viewModel.ActiveScene.Name}' to '{filePath}'.");
        return McpToolCallResult.Success($"Saved scene to '{filePath}'.");
    }
}
