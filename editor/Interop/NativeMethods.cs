using System.Runtime.InteropServices;

namespace GameEngine.Editor.Interop;

internal static partial class NativeMethods
{
    private const string DllName = "engine.dll";

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint host_abi_version();

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_create(
        ref HostConfig config,
        IntPtr optionalAllocator,
        out IntPtr outHost);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_destroy(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_tick(IntPtr host, float deltaTimeSeconds);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void host_set_log_callback(
        IntPtr host,
        HostLogCallback callback,
        IntPtr userData);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr host_last_error(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_is_initialized(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern ulong host_get_tick_count(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern ulong host_get_frame_arena_used(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern ulong host_get_frame_arena_capacity(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint host_get_physics_body_count(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_project_open(
        IntPtr host,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string projectPath,
        nuint pathLen);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_project_close(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_metrics_read(
        IntPtr host,
        out HostMetrics outMetrics);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_change_poll(
        IntPtr host,
        out ulong outChangeFlags);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_input_submit(
        IntPtr host,
        ref HostInputEvent ev);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_pick(
        IntPtr host,
        float screenX,
        float screenY,
        uint viewWidth,
        uint viewHeight,
        out HostPickResult outPick);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_scene_new(
        IntPtr host,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string sceneName);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_scene_load(
        IntPtr host,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string sceneVfsPath);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_scene_save(
        IntPtr host,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string sceneVfsPath);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr host_scene_get_name(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_scene_is_loaded(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint host_scene_entity_count(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_entity_create(IntPtr host, out ulong outEntityHandle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_entity_destroy(IntPtr host, ulong entityHandle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_entity_duplicate(
        IntPtr host,
        ulong sourceHandle,
        out ulong outNewHandle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_entity_reparent(
        IntPtr host,
        ulong childHandle,
        ulong newParentHandle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_entity_is_alive(IntPtr host, ulong entityHandle);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_entity_get_transform(
        IntPtr host,
        ulong entityHandle,
        out HostTransformData outTransform);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_entity_set_transform(
        IntPtr host,
        ulong entityHandle,
        ref HostTransformData transform);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_entity_get_all(
        IntPtr host,
        [Out] ulong[]? outHandles,
        uint maxCount,
        out uint outCount);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_history_undo(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_history_redo(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_history_can_undo(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_history_can_redo(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_history_clear(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint host_history_count(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_viewport_create(
        IntPtr host,
        HostViewKind kind,
        uint width,
        uint height,
        out IntPtr outViewport);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_viewport_destroy(IntPtr viewport);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_viewport_resize(
        IntPtr viewport,
        uint newWidth,
        uint newHeight);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_viewport_render(
        IntPtr viewport,
        out HostFrame outFrame);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_viewport_pan(
        IntPtr viewport,
        float deltaX,
        float deltaY);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_viewport_zoom(
        IntPtr viewport,
        float zoomFactor);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_viewport_set_camera(
        IntPtr viewport,
        float camX,
        float camY,
        float zoom);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void host_viewport_update_camera_follow(
        IntPtr viewport,
        float deltaTimeSeconds);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint host_viewport_get_width(IntPtr viewport);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint host_viewport_get_height(IntPtr viewport);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_play_start(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_play_pause(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_play_step(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_play_stop(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostPlayState host_play_get_state(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_play_is_playing(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void host_input_key(
        IntPtr host,
        uint scancode,
        [MarshalAs(UnmanagedType.I1)] bool isDown);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_is_key_down(
        IntPtr host,
        uint scancode);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_is_game_mode(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern void host_set_game_mode(IntPtr host, [MarshalAs(UnmanagedType.I1)] bool isGame);
}
