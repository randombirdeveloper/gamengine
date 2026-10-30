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
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");

        return McpToolCallResult.Success(JsonSerializer.Serialize(new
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

        viewModel.LiveSync.SendTransform(entity);
        return McpToolCallResult.Success($"Updated transform for '{entity.Name}'.");
    }

    public static McpToolCallResult ExecuteTransformTranslate(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");

        float deltaX = arguments.TryGetProperty("dx", out var dxProp) ? (float)dxProp.GetDouble() : 0.0f;
        float deltaY = arguments.TryGetProperty("dy", out var dyProp) ? (float)dyProp.GetDouble() : 0.0f;
        float deltaZ = arguments.TryGetProperty("dz", out var dzProp) ? (float)dzProp.GetDouble() : 0.0f;

        entity.Transform.PositionX += deltaX;
        entity.Transform.PositionY += deltaY;
        entity.Transform.PositionZ += deltaZ;

        viewModel.LiveSync.SendTransform(entity);
        return McpToolCallResult.Success($"Translated '{entity.Name}' by ({deltaX}, {deltaY}, {deltaZ}).");
    }

    public static McpToolCallResult ExecuteComponentAdd(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        string componentType = arguments.TryGetProperty("type", out var typeProp) ? typeProp.GetString() ?? "" : "";

        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");

        Component? newComponent = componentType.ToLowerInvariant() switch
        {
            "mesh3d" or "mesh" => new Mesh3DComponent(),
            "material3d" or "material" => new Material3DComponent(),
            "camera" => new CameraComponent { Projection = "Perspective", FovOrSize = 60.0f },
            "light" => new LightComponent(),
            "rigidbody" => new RigidbodyComponent(),
            "collider" => new ColliderComponent(),
            "inversekinematics" or "ik" => new InverseKinematicsComponent(),
            _ => null
        };

        if (newComponent == null) return McpToolCallResult.Failure($"Unknown component type '{componentType}'.");

        entity.Components.Add(newComponent);
        return McpToolCallResult.Success($"Attached component '{componentType}' to '{entity.Name}'.");
    }

    public static McpToolCallResult ExecuteComponentRemove(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        string componentType = arguments.TryGetProperty("type", out var typeProp) ? typeProp.GetString() ?? "" : "";

        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");

        var matchingComponent = entity.Components.FirstOrDefault(c => c.TypeName.Equals(componentType, StringComparison.OrdinalIgnoreCase));
        if (matchingComponent == null) return McpToolCallResult.Failure($"Component '{componentType}' not found on '{entity.Name}'.");

        entity.Components.Remove(matchingComponent);
        return McpToolCallResult.Success($"Removed component '{componentType}' from '{entity.Name}'.");
    }

    public static McpToolCallResult ExecuteCameraSetActive(JsonElement arguments, MainViewModel viewModel)
    {
        string cameraName = arguments.TryGetProperty("name", out var prop) ? prop.GetString() ?? "" : "";
        var cameraEntity = viewModel.ActiveScene.FindEntity(cameraName);
        if (cameraEntity?.GetComponent<CameraComponent>() == null)
        {
            return McpToolCallResult.Failure($"Camera entity '{cameraName}' not found.");
        }
        viewModel.SelectedEntity = cameraEntity;
        return McpToolCallResult.Success($"Active camera set to '{cameraName}'.");
    }

    public static McpToolCallResult ExecuteCameraConfigure(JsonElement arguments, MainViewModel viewModel)
    {
        string cameraName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        var cameraEntity = viewModel.ActiveScene.FindEntity(cameraName) ?? viewModel.SelectedEntity;
        var cameraComp = cameraEntity?.GetComponent<CameraComponent>();
        if (cameraComp == null) return McpToolCallResult.Failure("CameraComponent not found.");

        if (arguments.TryGetProperty("fov", out var fovProp)) cameraComp.FovOrSize = (float)fovProp.GetDouble();
        if (arguments.TryGetProperty("projection", out var projProp)) cameraComp.Projection = projProp.GetString() ?? "Perspective";

        return McpToolCallResult.Success($"Camera configured: FOV={cameraComp.FovOrSize}, Projection={cameraComp.Projection}.");
    }

    public static McpToolCallResult ExecuteViewportSetMode(JsonElement arguments, MainViewModel viewModel)
    {
        if (arguments.TryGetProperty("is3D", out var is3DProp))
        {
            viewModel.Is3DMode = is3DProp.GetBoolean();
        }
        return McpToolCallResult.Success($"Viewport mode updated: Is3DMode={viewModel.Is3DMode}.");
    }

    public static McpToolCallResult ExecuteComponentUpdate(JsonElement arguments, MainViewModel viewModel)
    {
        string entityName = arguments.TryGetProperty("name", out var nameProp) ? nameProp.GetString() ?? "" : "";
        string componentType = arguments.TryGetProperty("type", out var typeProp) ? typeProp.GetString() ?? "" : "";

        var entity = viewModel.ActiveScene.FindEntity(entityName) ?? viewModel.SelectedEntity;
        if (entity == null) return McpToolCallResult.Failure("Entity not found.");

        var component = entity.Components.FirstOrDefault(comp => comp.TypeName.Equals(componentType, StringComparison.OrdinalIgnoreCase));
        if (component == null) return McpToolCallResult.Failure($"Component '{componentType}' not found on '{entity.Name}'.");

        if (component is SpriteRendererComponent sprite)
        {
            if (arguments.TryGetProperty("texture", out var texProp)) sprite.TexturePath = texProp.GetString() ?? sprite.TexturePath;
            if (arguments.TryGetProperty("color", out var colProp)) sprite.ColorHex = colProp.GetString() ?? sprite.ColorHex;
        }
        else if (component is ColliderComponent collider)
        {
            if (arguments.TryGetProperty("sizeX", out var sxProp)) collider.SizeX = (float)sxProp.GetDouble();
            if (arguments.TryGetProperty("sizeY", out var syProp)) collider.SizeY = (float)syProp.GetDouble();
            if (arguments.TryGetProperty("isTrigger", out var trigProp)) collider.IsTrigger = trigProp.GetBoolean();
        }
        else if (component is RigidbodyComponent rigidbody)
        {
            if (arguments.TryGetProperty("bodyType", out var btProp)) rigidbody.BodyType = btProp.GetString() ?? rigidbody.BodyType;
            if (arguments.TryGetProperty("mass", out var massProp)) rigidbody.Mass = (float)massProp.GetDouble();
        }

        viewModel.ActiveScene.IsDirty = true;
        return McpToolCallResult.Success($"Updated '{componentType}' on '{entity.Name}'.");
    }
}
