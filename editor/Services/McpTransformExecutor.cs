using System.Reflection;
using System.Text.Json;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Services;

public static class McpTransformExecutor
{
    public static McpToolCallResult ExecuteTransformGet(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        return entity == null ? McpToolCallResult.Failure("Entity not found.") : McpToolCallResult.Success(JsonSerializer.Serialize(new
        {
            position = new { x = entity.Transform.PositionX, y = entity.Transform.PositionY, z = entity.Transform.PositionZ },
            rotation = new { x = entity.Transform.RotationX, y = entity.Transform.RotationY, z = entity.Transform.RotationZ },
            scale = new { x = entity.Transform.ScaleX, y = entity.Transform.ScaleY, z = entity.Transform.ScaleZ }
        }));
    }

    public static McpToolCallResult ExecuteTransformSet(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");
        if (arguments.TryGetProperty("x", out var xProp)) entity.Transform.PositionX = (float)xProp.GetDouble();
        if (arguments.TryGetProperty("y", out var yProp)) entity.Transform.PositionY = (float)yProp.GetDouble();
        if (arguments.TryGetProperty("z", out var zProp)) entity.Transform.PositionZ = (float)zProp.GetDouble();
        if (arguments.TryGetProperty("rotX", out var rotXProp)) entity.Transform.RotationX = (float)rotXProp.GetDouble();
        if (arguments.TryGetProperty("rotY", out var rotYProp)) entity.Transform.RotationY = (float)rotYProp.GetDouble();
        if (arguments.TryGetProperty("rotZ", out var rotZProp)) entity.Transform.RotationZ = (float)rotZProp.GetDouble();
        if (arguments.TryGetProperty("scaleX", out var scaleXProp)) entity.Transform.ScaleX = (float)scaleXProp.GetDouble();
        if (arguments.TryGetProperty("scaleY", out var scaleYProp)) entity.Transform.ScaleY = (float)scaleYProp.GetDouble();
        if (arguments.TryGetProperty("scaleZ", out var scaleZProp)) entity.Transform.ScaleZ = (float)scaleZProp.GetDouble();
        viewModel.ActiveScene.IsDirty = true; HostSyncService.SyncTransform(viewModel.Host, entity); viewModel.LiveSync.SendTransform(entity);
        return McpToolCallResult.Success($"Updated transform for '{entity.Name}'.");
    }

    public static McpToolCallResult ExecuteTransformTranslate(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");
        float deltaX = arguments.TryGetProperty("dx", out var dxProp) ? (float)dxProp.GetDouble() : 0.0f, deltaY = arguments.TryGetProperty("dy", out var dyProp) ? (float)dyProp.GetDouble() : 0.0f, deltaZ = arguments.TryGetProperty("dz", out var dzProp) ? (float)dzProp.GetDouble() : 0.0f;
        entity.Transform.PositionX += deltaX; entity.Transform.PositionY += deltaY; entity.Transform.PositionZ += deltaZ;
        viewModel.ActiveScene.IsDirty = true; HostSyncService.SyncTransform(viewModel.Host, entity); viewModel.LiveSync.SendTransform(entity);
        return McpToolCallResult.Success($"Translated '{entity.Name}' by ({deltaX}, {deltaY}, {deltaZ}).");
    }

    public static McpToolCallResult ExecuteComponentAdd(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        string componentType = arguments.TryGetProperty("type", out var typeProp) ? typeProp.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");

        Component? newComponent = componentType.ToLowerInvariant().Replace("_", "") switch
        {
            "transform" or "transform3d" => new TransformComponent(),
            "sprite" or "spriterenderer" => new SpriteRendererComponent(),
            "collider" or "collider2d" or "collider3d" => new ColliderComponent(),
            "rigidbody" or "rigidbody2d" or "rigidbody3d" => new RigidbodyComponent(),
            "light" or "light2d" or "light3d" => new LightComponent(),
            "camera" or "cameracomponent" => new CameraComponent { Projection = "Perspective", FovOrSize = 60.0f },
            "audio" or "audiosource" => new AudioSourceComponent(),
            "script" or "scriptcomponent" => new ScriptComponent(),
            "destructiblewall" or "wall" => new DestructibleWallComponent(),
            "chest" or "chestcomponent" => new ChestComponent(),
            "armor" or "armorcomponent" => new ArmorComponent(),
            "enemy" or "enemycomponent" => new EnemyComponent(),
            "goldpickup" or "gold" => new GoldPickupComponent(),
            "bow" or "bowcomponent" => new BowComponent(),
            "mesh3d" or "mesh" => new Mesh3DComponent(),
            "material3d" => new Material3DComponent(),
            "material" or "material2d" => new MaterialComponent(),
            "inversekinematics" or "ik" => new InverseKinematicsComponent(),
            "animation" or "animator" => new AnimationComponent(),
            "particle" or "particlesystem" => new ParticleComponent(),
            "tilemap" or "tilemapcomponent" => new TilemapComponent(),
            "navgrid" or "navmesh" => new NavGridComponent(),
            "camerafollow" => new CameraFollowComponent(),
            _ => null
        };
        if (newComponent == null) return McpToolCallResult.Failure($"Unknown component type '{componentType}'.");
        entity.Components.Add(newComponent);
        viewModel.ActiveScene.IsDirty = true;
        HostSyncService.SyncFullScene(viewModel.Host, viewModel.ActiveScene);
        return McpToolCallResult.Success($"Attached component '{newComponent.TypeName}' to '{entity.Name}'.");
    }

    public static McpToolCallResult ExecuteComponentRemove(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        string componentType = arguments.TryGetProperty("type", out var typeProp) ? typeProp.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");
        var matchingComponent = entity.Components.FirstOrDefault(c => c.TypeName.Equals(componentType, StringComparison.OrdinalIgnoreCase) || c.GetType().Name.Equals(componentType, StringComparison.OrdinalIgnoreCase));
        if (matchingComponent == null) return McpToolCallResult.Failure($"Component '{componentType}' not found on '{entity.Name}'.");
        entity.Components.Remove(matchingComponent);
        viewModel.ActiveScene.IsDirty = true;
        HostSyncService.SyncFullScene(viewModel.Host, viewModel.ActiveScene);
        return McpToolCallResult.Success($"Removed component '{componentType}' from '{entity.Name}'.");
    }

    public static McpToolCallResult ExecuteCameraSetActive(JsonElement arguments, MainViewModel viewModel)
    {
        string cameraName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var cameraEntity = viewModel.ActiveScene.FindEntity(cameraName);
        if (cameraEntity?.GetComponent<CameraComponent>() == null) return McpToolCallResult.Failure($"Camera entity '{cameraName}' not found.");
        viewModel.SelectedEntity = cameraEntity;
        return McpToolCallResult.Success($"Active camera set to '{cameraName}'.");
    }

    public static McpToolCallResult ExecuteCameraConfigure(JsonElement arguments, MainViewModel viewModel)
    {
        string cameraName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        var cameraComp = (viewModel.ActiveScene.FindEntity(cameraName) ?? viewModel.SelectedEntity)?.GetComponent<CameraComponent>();
        if (cameraComp == null) return McpToolCallResult.Failure("CameraComponent not found.");
        if (arguments.TryGetProperty("fov", out var fovProp)) cameraComp.FovOrSize = (float)fovProp.GetDouble();
        if (arguments.TryGetProperty("projection", out var projProp)) cameraComp.Projection = projProp.GetString() ?? "Perspective";
        viewModel.ActiveScene.IsDirty = true;
        return McpToolCallResult.Success($"Camera configured: FOV={cameraComp.FovOrSize}, Projection={cameraComp.Projection}.");
    }

    public static McpToolCallResult ExecuteViewportSetMode(JsonElement arguments, MainViewModel viewModel)
    {
        if (arguments.TryGetProperty("is3D", out var is3DProp)) viewModel.Is3DMode = is3DProp.GetBoolean();
        return McpToolCallResult.Success($"Viewport mode updated: Is3DMode={viewModel.Is3DMode}.");
    }

    public static McpToolCallResult ExecuteComponentUpdate(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        string componentType = arguments.TryGetProperty("type", out var typeProp) ? typeProp.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");
        var component = entity.Components.FirstOrDefault(comp => comp.TypeName.Equals(componentType, StringComparison.OrdinalIgnoreCase) || comp.GetType().Name.Equals(componentType, StringComparison.OrdinalIgnoreCase) || comp.GetType().Name.Equals(componentType + "Component", StringComparison.OrdinalIgnoreCase));
        if (component == null) return McpToolCallResult.Failure($"Component '{componentType}' not found on '{entity.Name}'.");
        if (component is SpriteRendererComponent sprite)
        {
            if (arguments.TryGetProperty("texture", out var texProp)) sprite.TexturePath = texProp.GetString() ?? sprite.TexturePath;
            if (arguments.TryGetProperty("color", out var colProp)) sprite.ColorHex = colProp.GetString() ?? sprite.ColorHex;
        }
        ApplyDynamicProperties(component, arguments);
        viewModel.ActiveScene.IsDirty = true;
        HostSyncService.SyncFullScene(viewModel.Host, viewModel.ActiveScene);
        return McpToolCallResult.Success($"Updated '{component.TypeName}' on '{entity.Name}'.");
    }

    private static void ApplyDynamicProperties(Component component, JsonElement arguments)
    {
        var props = component.GetType().GetProperties(BindingFlags.Public | BindingFlags.Instance).Where(p => p.CanWrite).ToArray();
        foreach (var jsonProp in arguments.EnumerateObject())
        {
            if (jsonProp.Name.Equals("name", StringComparison.OrdinalIgnoreCase) || jsonProp.Name.Equals("type", StringComparison.OrdinalIgnoreCase)) continue;
            string cleanKey = jsonProp.Name.Replace("_", "");
            var propInfo = props.FirstOrDefault(p => p.Name.Equals(cleanKey, StringComparison.OrdinalIgnoreCase));
            if (propInfo == null) continue;
            try
            {
                if (propInfo.PropertyType == typeof(string) && jsonProp.Value.ValueKind == JsonValueKind.String) propInfo.SetValue(component, jsonProp.Value.GetString() ?? "");
                else if (propInfo.PropertyType == typeof(float) && jsonProp.Value.ValueKind == JsonValueKind.Number) propInfo.SetValue(component, (float)jsonProp.Value.GetDouble());
                else if (propInfo.PropertyType == typeof(int) && jsonProp.Value.ValueKind == JsonValueKind.Number) propInfo.SetValue(component, jsonProp.Value.GetInt32());
                else if (propInfo.PropertyType == typeof(bool) && (jsonProp.Value.ValueKind is JsonValueKind.True or JsonValueKind.False)) propInfo.SetValue(component, jsonProp.Value.GetBoolean());
            }
            catch { }
        }
    }

    public static McpToolCallResult ExecuteReparentEntity(JsonElement arguments, MainViewModel viewModel)
    {
        string childName = arguments.TryGetProperty("child", out var cp) ? cp.GetString() ?? "" : "";
        string parentName = arguments.TryGetProperty("parent", out var pp) ? pp.GetString() ?? "" : "";
        var child = viewModel.ActiveScene.FindEntity(childName) ?? viewModel.SelectedEntity;
        if (child == null) return McpToolCallResult.Failure("Child entity not found.");
        var parent = viewModel.ActiveScene.FindEntity(parentName);
        if (parent != null && parent != child) { viewModel.ActiveScene.RootEntities.Remove(child); if (!parent.Children.Contains(child)) parent.Children.Add(child); }
        else { if (!viewModel.ActiveScene.RootEntities.Contains(child)) viewModel.ActiveScene.RootEntities.Add(child); }
        viewModel.ActiveScene.IsDirty = true;
        return McpToolCallResult.Success($"Reparented '{child.Name}' to '{parent?.Name ?? "Root"}'.");
    }

    public static McpToolCallResult ExecuteTransformRotate(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");
        if (arguments.TryGetProperty("pitch", out var p)) entity.Transform.RotationX += (float)p.GetDouble();
        if (arguments.TryGetProperty("yaw", out var y)) entity.Transform.RotationY += (float)y.GetDouble();
        if (arguments.TryGetProperty("roll", out var r)) entity.Transform.RotationZ += (float)r.GetDouble();
        viewModel.ActiveScene.IsDirty = true;
        HostSyncService.SyncTransform(viewModel.Host, entity);
        return McpToolCallResult.Success($"Rotated '{entity.Name}'.");
    }

    public static McpToolCallResult ExecuteComponentInspect(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        return entity == null ? McpToolCallResult.Failure("Entity not found.") : McpToolCallResult.Success(JsonSerializer.Serialize(EntityDto.FromEntity(entity).Components));
    }

    public static McpToolCallResult ExecuteMaterialConfigure(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "";
        var ent = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (ent == null) return McpToolCallResult.Failure("Entity not found.");
        var mat = ent.GetComponent<Material3DComponent>() ?? ent.AddComponent<Material3DComponent>();
        if (arguments.TryGetProperty("albedo", out var ap)) mat.AlbedoColorHex = ap.GetString() ?? mat.AlbedoColorHex;
        if (arguments.TryGetProperty("roughness", out var rp)) mat.Roughness = (float)rp.GetDouble();
        if (arguments.TryGetProperty("metallic", out var mp)) mat.Metallic = (float)mp.GetDouble();
        viewModel.ActiveScene.IsDirty = true;
        return McpToolCallResult.Success($"Configured Material on '{ent.Name}'.");
    }

    public static McpToolCallResult ExecuteAnimCreateClip(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "";
        var ent = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (ent == null) return McpToolCallResult.Failure("Entity not found.");
        var anim = ent.GetComponent<AnimationComponent>() ?? ent.AddComponent<AnimationComponent>();
        if (arguments.TryGetProperty("clip", out var cp)) anim.ClipName = cp.GetString() ?? anim.ClipName;
        if (arguments.TryGetProperty("duration", out var dp)) anim.Duration = (float)dp.GetDouble();
        viewModel.ActiveScene.IsDirty = true;
        return McpToolCallResult.Success($"Created clip '{anim.ClipName}' ({anim.Duration:F1}s) on '{ent.Name}'.");
    }

    public static McpToolCallResult ExecuteAnimPlayback(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "";
        var ent = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        var anim = ent?.GetComponent<AnimationComponent>();
        if (anim == null) return McpToolCallResult.Failure("AnimationComponent not found.");
        if (arguments.TryGetProperty("playing", out var pp)) anim.IsPlaying = pp.GetBoolean();
        if (arguments.TryGetProperty("time", out var tp)) anim.CurrentTime = (float)tp.GetDouble();
        return McpToolCallResult.Success($"Playback state updated for '{ent!.Name}': IsPlaying={anim.IsPlaying}, Time={anim.CurrentTime:F2}s.");
    }

    public static McpToolCallResult ExecutePhysicsRaycast(JsonElement arguments, MainViewModel viewModel)
    {
        float ox = arguments.TryGetProperty("x", out var xp) ? (float)xp.GetDouble() : 0f, oy = arguments.TryGetProperty("y", out var yp) ? (float)yp.GetDouble() : 0f;
        var hit = viewModel.ActiveScene.RootEntities.OrderBy(e => MathF.Abs(e.Transform.PositionX - ox) + MathF.Abs(e.Transform.PositionY - oy)).FirstOrDefault();
        return McpToolCallResult.Success(JsonSerializer.Serialize(new { hit = hit != null, entity = hit?.Name ?? "", distance = hit != null ? MathF.Sqrt(MathF.Pow(hit.Transform.PositionX - ox, 2) + MathF.Pow(hit.Transform.PositionY - oy, 2)) : -1f }));
    }

    public static McpToolCallResult ExecutePhysicsApplyImpulse(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "";
        var ent = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (ent == null) return McpToolCallResult.Failure("Entity not found.");
        float ix = arguments.TryGetProperty("ix", out var xp) ? (float)xp.GetDouble() : (arguments.TryGetProperty("x", out var x2) ? (float)x2.GetDouble() : 0f);
        float iy = arguments.TryGetProperty("iy", out var yp) ? (float)yp.GetDouble() : (arguments.TryGetProperty("y", out var y2) ? (float)y2.GetDouble() : 0f);
        ent.Transform.PositionX += ix; ent.Transform.PositionY += iy;
        viewModel.ActiveScene.IsDirty = true;
        HostSyncService.SyncTransform(viewModel.Host, ent);
        if (viewModel.Host is { IsInitialized: true } host && ent.NativeHandle != 0)
        {
            Interop.NativeMethods.host_reflect_add_component(host.NativeHandle, ent.NativeHandle, "RigidBody2DComponent");
            Interop.NativeMethods.host_reflect_set_field_floats(host.NativeHandle, ent.NativeHandle, "RigidBody2DComponent", "linear_velocity", new[] { ix, iy }, 2);
        }
        return McpToolCallResult.Success($"Applied impulse ({ix}, {iy}) to '{ent.Name}'.");
    }

    public static McpToolCallResult ExecuteViewportFocusEntity(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var np) ? np.GetString() ?? "" : "";
        var ent = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (ent == null) return McpToolCallResult.Failure("Entity not found.");
        viewModel.SelectedEntity = ent;
        return McpToolCallResult.Success($"Focused viewport on '{ent.Name}'.");
    }

    public static McpToolCallResult ExecuteAssetList(MainViewModel viewModel) =>
        McpToolCallResult.Success(JsonSerializer.Serialize(AssetDatabaseService.FlattenAssets(viewModel.AssetItems).Select(a => new { name = a.Name, category = a.Category, relativePath = a.RelativePath, path = a.FullPath })));

    public static McpToolCallResult ExecuteSimulationControl(JsonElement arguments, MainViewModel viewModel)
    {
        string cmd = arguments.TryGetProperty("action", out var ap) ? ap.GetString() ?? "step" : "step";
        if (viewModel.Host is { IsInitialized: true } host)
        {
            if (cmd == "start") host.StartPlay(); else if (cmd == "pause") host.PausePlay(); else if (cmd == "stop") host.StopPlay(); else host.StepPlay();
        }
        return McpToolCallResult.Success($"Executed simulation control '{cmd}'.");
    }

    public static McpToolCallResult ExecuteConfigReadWrite(JsonElement arguments, MainViewModel viewModel)
    {
        string file = arguments.TryGetProperty("file", out var fp) && !string.IsNullOrWhiteSpace(fp.GetString()) ? System.IO.Path.GetFileName(fp.GetString()!) : "engine.cfg";
        string cfgPath = System.IO.Path.Combine(viewModel.WorkspaceRoot, "data", "configs", file);
        if (arguments.TryGetProperty("content", out var cp) && cp.GetString() is string newContent) System.IO.File.WriteAllText(cfgPath, newContent);
        return McpToolCallResult.Success(System.IO.File.Exists(cfgPath) ? System.IO.File.ReadAllText(cfgPath) : "");
    }
}
