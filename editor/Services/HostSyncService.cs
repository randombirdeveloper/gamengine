using GameEngine.Editor.Interop;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class HostSyncService
{
    public static void SyncFullScene(EngineHost? host, Scene? scene)
    {
        if (host == null || scene == null) return;

        host.CreateScene(scene.Name);
        foreach (var entity in scene.RootEntities)
        {
            SyncEntityRecursive(host, entity);
        }
    }

    private static void SyncEntityRecursive(EngineHost host, Entity entity)
    {
        ulong handle = host.CreateEntity();
        entity.NativeHandle = handle;

        var tf = new HostTransformData
        {
            PosX = entity.Transform.PositionX,
            PosY = entity.Transform.PositionY,
            PosZ = entity.Transform.PositionZ,
            RotX = entity.Transform.RotationX,
            RotY = entity.Transform.RotationY,
            RotZ = entity.Transform.RotationZ,
            RotW = 1.0f,
            ScaleX = entity.Transform.ScaleX,
            ScaleY = entity.Transform.ScaleY,
            ScaleZ = entity.Transform.ScaleZ
        };
        host.SetTransform(handle, tf);
        if (entity.HasComponent<SpriteRendererComponent>())
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "Sprite2DComponent");
        }
        if (entity.HasComponent<Mesh3DComponent>())
        {
            NativeMethods.host_reflect_add_component(host.NativeHandle, handle, "StaticMesh3DComponent");
        }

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

        var tf = new HostTransformData
        {
            PosX = entity.Transform.PositionX,
            PosY = entity.Transform.PositionY,
            PosZ = entity.Transform.PositionZ,
            RotX = entity.Transform.RotationX,
            RotY = entity.Transform.RotationY,
            RotZ = entity.Transform.RotationZ,
            RotW = 1.0f,
            ScaleX = entity.Transform.ScaleX,
            ScaleY = entity.Transform.ScaleY,
            ScaleZ = entity.Transform.ScaleZ
        };
        host.SetTransform(entity.NativeHandle, tf);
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
