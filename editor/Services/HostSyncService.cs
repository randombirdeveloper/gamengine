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
        host.IsGameMode = !string.IsNullOrEmpty(scene.GameModule);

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
            var (pw, ph) = GameSimulationRunner.GetEntitySize(entity);
            float sx = Math.Max(0.01f, MathF.Abs(entity.Transform.ScaleX));
            float sy = Math.Max(0.01f, MathF.Abs(entity.Transform.ScaleY));
            float w = pw / sx;
            float h = ph / sy;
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
            int btype = string.Equals(rb.BodyType, "Dynamic", StringComparison.OrdinalIgnoreCase) ? 2 :
                        (string.Equals(rb.BodyType, "Kinematic", StringComparison.OrdinalIgnoreCase) ? 1 : 0);
            bool isPlayer = string.Equals(entity.Tag, "Player", StringComparison.OrdinalIgnoreCase) ||
                            entity.Name.Contains("Player", StringComparison.OrdinalIgnoreCase) ||
                            entity.Name.Contains("Hero", StringComparison.OrdinalIgnoreCase) ||
                            entity.Name.Contains("Mario", StringComparison.OrdinalIgnoreCase);
            bool isEnemy = !isPlayer && (entity.HasComponent<EnemyComponent>() ||
                            string.Equals(entity.Tag, "Enemy", StringComparison.OrdinalIgnoreCase) ||
                            entity.Name.Contains("Enemy", StringComparison.OrdinalIgnoreCase) ||
                            entity.Name.Contains("Goomba", StringComparison.OrdinalIgnoreCase));
            NativeMethods.host_reflect_set_field_int(host.NativeHandle, handle, "RigidBody2DComponent", "type", btype);
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "RigidBody2DComponent", "mass", new[] { rb.Mass }, 1);
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "RigidBody2DComponent", "gravity_scale", new[] { rb.UseGravity ? rb.GravityScale : 0.0f }, 1);
            NativeMethods.host_reflect_set_field_int(host.NativeHandle, handle, "RigidBody2DComponent", "is_player", isPlayer ? 1 : 0);
            NativeMethods.host_reflect_set_field_int(host.NativeHandle, handle, "RigidBody2DComponent", "is_enemy", isEnemy ? 1 : 0);
        }
        if (entity.GetComponent<ColliderComponent>() is ColliderComponent colComp)
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "Collider2DComponent");
            var (pw, ph) = GameSimulationRunner.GetEntitySize(entity);
            float hx = pw * 0.5f;
            float hy = ph * 0.5f;
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "Collider2DComponent", "half_extents", new[] { hx, hy }, 2);
            NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "Collider2DComponent", "radius", new[] { hx }, 1);
            NativeMethods.host_reflect_set_field_int(host.NativeHandle, handle, "Collider2DComponent", "is_trigger", colComp.IsTrigger ? 1 : 0);
        }
        if (entity.HasComponent<Mesh3DComponent>())
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "StaticMesh3DComponent");
            if (entity.GetComponent<RigidbodyComponent>() is RigidbodyComponent rb3d)
            {
                NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "RigidBody3DComponent");
                int btype3d = string.Equals(rb3d.BodyType, "Dynamic", StringComparison.OrdinalIgnoreCase) ? 2 :
                              (string.Equals(rb3d.BodyType, "Kinematic", StringComparison.OrdinalIgnoreCase) ? 1 : 0);
                NativeMethods.host_reflect_set_field_int(host.NativeHandle, handle, "RigidBody3DComponent", "type", btype3d);
                NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "RigidBody3DComponent", "mass", new[] { rb3d.Mass }, 1);
            }
            if (entity.GetComponent<ColliderComponent>() is ColliderComponent col3d)
            {
                NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "Collider3DComponent");
                var (pw, ph) = GameSimulationRunner.GetEntitySize(entity);
                float hx = pw * 0.5f;
                float hy = ph * 0.5f;
                NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "Collider3DComponent", "half_extents", new[] { hx, hy, hx }, 3);
                NativeMethods.host_reflect_set_field_floats(host.NativeHandle, handle, "Collider3DComponent", "radius", new[] { hx }, 1);
                NativeMethods.host_reflect_set_field_int(host.NativeHandle, handle, "Collider3DComponent", "is_trigger", col3d.IsTrigger ? 1 : 0);
            }
        }
    }

    private static void SyncEntityRecursive(EngineHost host, Entity entity, ulong parentHandle = 0)
    {
        ulong handle = host.CreateEntity();
        entity.NativeHandle = handle;

        if (parentHandle != 0)
        {
            NativeMethods.host_entity_reparent(host.NativeHandle, handle, parentHandle);
        }

        host.SetTransform(handle, BuildTransformData(entity));
        SyncEntityComponents(host, handle, entity);

        foreach (var child in entity.Children)
        {
            SyncEntityRecursive(host, child, handle);
        }
    }

    public static void PullSceneStateFromHost(EngineHost? host, Scene? scene)
    {
        if (host == null || scene == null) return;
        foreach (var entity in scene.RootEntities)
        {
            PullEntityRecursive(host, entity);
        }
    }

    private static void PullEntityRecursive(EngineHost host, Entity entity)
    {
        if (entity.NativeHandle != 0 && host.IsEntityAlive(entity.NativeHandle))
        {
            try
            {
                HostTransformData tf = host.GetTransform(entity.NativeHandle);
                if (MathF.Abs(entity.Transform.PositionX - tf.PosX) > 0.01f) entity.Transform.PositionX = tf.PosX;
                if (MathF.Abs(entity.Transform.PositionY - tf.PosY) > 0.01f) entity.Transform.PositionY = tf.PosY;
                if (MathF.Abs(entity.Transform.PositionZ - tf.PosZ) > 0.01f) entity.Transform.PositionZ = tf.PosZ;
            }
            catch { }
        }
        foreach (var child in entity.Children)
        {
            PullEntityRecursive(host, child);
        }
    }

    public static void SyncTransform(EngineHost? host, Entity? entity)
    {
        if (host == null || entity == null) return;
        try
        {
            if (entity.NativeHandle == 0 || !host.IsEntityAlive(entity.NativeHandle))
            {
                entity.NativeHandle = host.CreateEntity();
            }
            host.SetTransform(entity.NativeHandle, BuildTransformData(entity));
            SyncEntityComponents(host, entity.NativeHandle, entity);
        }
        catch { }
    }

    public static void SyncTransformFast(EngineHost? host, Entity? entity)
    {
        if (host == null || entity == null || entity.NativeHandle == 0) return;
        try
        {
            if (host.IsEntityAlive(entity.NativeHandle))
            {
                host.SetTransform(entity.NativeHandle, BuildTransformData(entity));
            }
        }
        catch { }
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
