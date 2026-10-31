using System;
using System.Globalization;
using GameEngine.Editor.Interop;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class HostSyncService
{
    public static void SyncFullScene(EngineHost? host, Scene? scene)
    {
        if (host == null || scene == null) return;

        host.CreateScene(scene.Name);
        host.IsDungeonMode = string.Equals(scene.GameModule, "dungeon", StringComparison.OrdinalIgnoreCase)
            || scene.Name.Contains("Dungeon", StringComparison.OrdinalIgnoreCase);

        foreach (var entity in scene.RootEntities)
        {
            SyncEntityRecursive(host, entity);
        }
    }

    private static HostTransformData BuildTransformData(Entity entity)
    {
        const float degToRadHalf = (float)(Math.PI / 360.0);
        float rx = entity.Transform.RotationX * degToRadHalf;
        float ry = entity.Transform.RotationY * degToRadHalf;
        float rz = entity.Transform.RotationZ * degToRadHalf;

        float cx = MathF.Cos(rx), sx = MathF.Sin(rx);
        float cy = MathF.Cos(ry), sy = MathF.Sin(ry);
        float cz = MathF.Cos(rz), sz = MathF.Sin(rz);

        return new HostTransformData
        {
            PosX = entity.Transform.PositionX,
            PosY = entity.Transform.PositionY,
            PosZ = entity.Transform.PositionZ,
            RotX = sx * cy * cz - cx * sy * sz,
            RotY = cx * sy * cz + sx * cy * sz,
            RotZ = cx * cy * sz - sx * sy * cz,
            RotW = cx * cy * cz + sx * sy * sz,
            ScaleX = entity.Transform.ScaleX,
            ScaleY = entity.Transform.ScaleY,
            ScaleZ = entity.Transform.ScaleZ
        };
    }

    private static float[] ParseColorRgba(string? hex)
    {
        if (!string.IsNullOrWhiteSpace(hex))
        {
            string s = hex.TrimStart('#');
            if (s.Length == 6 && uint.TryParse(s, NumberStyles.HexNumber, CultureInfo.InvariantCulture, out uint rgb))
            {
                return new[] { ((rgb >> 16) & 0xFF) / 255.0f, ((rgb >> 8) & 0xFF) / 255.0f, (rgb & 0xFF) / 255.0f, 1.0f };
            }
        }
        return new[] { 1.0f, 1.0f, 1.0f, 1.0f };
    }

    private static void SyncEntityComponents(EngineHost host, ulong handle, Entity entity)
    {
        if (entity.GetComponent<SpriteRendererComponent>() is SpriteRendererComponent sp)
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "Sprite2DComponent");
            var col = entity.GetComponent<ColliderComponent>();
            float w = col != null && col.SizeX > 0 ? col.SizeX : 32.0f;
            float h = col != null && col.SizeY > 0 ? col.SizeY : 32.0f;
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "Sprite2DComponent", "size", new[] { w, h }, 2);
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "Sprite2DComponent", "color_tint", ParseColorRgba(sp.ColorHex), 4);
            NativeMethods.host_reflect_set_field_int(host.NativeHandle, handle, "Sprite2DComponent", "visible", entity.IsActive ? 1 : 0);
        }
        if (entity.GetComponent<CameraComponent>() is CameraComponent cam)
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "CameraComponent");
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "CameraComponent", "fov_y_degrees", new[] { cam.FovOrSize }, 1);
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "CameraComponent", "ortho_size", new[] { cam.FovOrSize }, 1);
        }
        if (entity.GetComponent<RigidbodyComponent>() is RigidbodyComponent rb)
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "RigidBody2DComponent");
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "RigidBody2DComponent", "mass", new[] { rb.Mass }, 1);
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "RigidBody2DComponent", "gravity_scale", new[] { rb.GravityScale }, 1);
        }
        if (entity.GetComponent<ColliderComponent>() is ColliderComponent colComp)
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "Collider2DComponent");
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "Collider2DComponent", "half_extents", new[] { colComp.SizeX * 0.5f, colComp.SizeY * 0.5f }, 2);
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "Collider2DComponent", "radius", new[] { colComp.SizeX * 0.5f }, 1);
            NativeMethods.host_reflect_set_field_int(host.NativeHandle, handle, "Collider2DComponent", "is_trigger", colComp.IsTrigger ? 1 : 0);
        }
        if (entity.HasComponent<Mesh3DComponent>())
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "StaticMesh3DComponent");
        }
    }

    private static void SyncEntityRecursive(EngineHost host, Entity entity)
    {
        ulong handle = host.CreateEntity();
        entity.NativeHandle = handle;

        host.SetTransform(handle, BuildTransformData(entity));
        SyncEntityComponents(host, handle, entity);

        foreach (var child in entity.Children)
        {
            SyncEntityRecursive(host, child);
        }
    }

    public static void SyncTransform(EngineHost? host, Entity? entity)
    {
        if (host == null || entity == null) return;
        if (entity.NativeHandle == 0)
        {
            entity.NativeHandle = host.CreateEntity();
        }

        host.SetTransform(entity.NativeHandle, BuildTransformData(entity));
        SyncEntityComponents(host, entity.NativeHandle, entity);
    }

    public static void SyncEntityCreated(EngineHost? host, Entity? entity)
    {
        if (host == null || entity == null) return;
        ulong handle = host.CreateEntity();
        entity.NativeHandle = handle;
        SyncTransform(host, entity);
    }

    public static void SyncEntityDeleted(EngineHost? host, Entity? entity)
    {
        if (host == null || entity == null || entity.NativeHandle == 0) return;
        if (host.IsEntityAlive(entity.NativeHandle))
        {
            host.DestroyEntity(entity.NativeHandle);
        }
        entity.NativeHandle = 0;
    }
}
