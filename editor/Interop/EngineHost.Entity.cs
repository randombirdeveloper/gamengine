using System;
using System.Runtime.InteropServices;

namespace GameEngine.Editor.Interop;

public sealed partial class EngineHost
{
    public void CreateScene(string sceneName)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_scene_new(_handle, sceneName);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to create new scene");
    }

    public void LoadScene(string vfsPath)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_scene_load(_handle, vfsPath);
        if (res != HostResult.Ok) throw new EngineHostException(res, $"Failed to load scene from '{vfsPath}'");
    }

    public void SaveScene(string vfsPath)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_scene_save(_handle, vfsPath);
        if (res != HostResult.Ok) throw new EngineHostException(res, $"Failed to save scene to '{vfsPath}'");
    }

    public string GetSceneName()
    {
        if (_handle == IntPtr.Zero) return "";
        IntPtr ptr = NativeMethods.host_scene_get_name(_handle);
        return ptr != IntPtr.Zero ? (Marshal.PtrToStringAnsi(ptr) ?? "") : "";
    }

    public bool IsSceneLoaded => _handle != IntPtr.Zero && NativeMethods.host_scene_is_loaded(_handle);
    public uint EntityCount => _handle != IntPtr.Zero ? NativeMethods.host_scene_entity_count(_handle) : 0;

    public ulong CreateEntity()
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_entity_create(_handle, out ulong handle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to create entity");
        return handle;
    }

    public void DestroyEntity(ulong entityHandle)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_entity_destroy(_handle, entityHandle);
        if (res != HostResult.Ok) throw new EngineHostException(res, $"Failed to destroy entity {entityHandle}");
    }

    public bool IsEntityAlive(ulong entityHandle)
    {
        return _handle != IntPtr.Zero && NativeMethods.host_entity_is_alive(_handle, entityHandle);
    }

    public HostTransformData GetTransform(ulong entityHandle)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_entity_get_transform(_handle, entityHandle, out HostTransformData tf);
        if (res != HostResult.Ok) throw new EngineHostException(res, $"Failed to get transform for entity {entityHandle}");
        return tf;
    }

    public void SetTransform(ulong entityHandle, HostTransformData transform)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_entity_set_transform(_handle, entityHandle, ref transform);
        if (res != HostResult.Ok) throw new EngineHostException(res, $"Failed to set transform for entity {entityHandle}");
    }

    public ulong[] GetAllEntities()
    {
        ThrowIfDisposed();
        uint count = EntityCount;
        if (count == 0) return Array.Empty<ulong>();
        var handles = new ulong[count + 16];
        HostResult res = NativeMethods.host_entity_get_all(_handle, handles, (uint)handles.Length, out uint actualCount);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to get entities");
        Array.Resize(ref handles, (int)actualCount);
        return handles;
    }

    public bool Pick(float screenX, float screenY, uint viewWidth, uint viewHeight, out HostPickResult pick)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_pick(_handle, screenX, screenY, viewWidth, viewHeight, out pick);
        return res == HostResult.Ok && pick.HasHit;
    }

    public ulong DuplicateEntity(ulong handle)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_entity_duplicate(_handle, handle, out ulong newHandle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to duplicate entity");
        return newHandle;
    }

    public void ReparentEntity(ulong childHandle, ulong newParentHandle)
    {
        ThrowIfDisposed();
        HostResult res = NativeMethods.host_entity_reparent(_handle, childHandle, newParentHandle);
        if (res != HostResult.Ok) throw new EngineHostException(res, "Failed to reparent entity");
    }
}
