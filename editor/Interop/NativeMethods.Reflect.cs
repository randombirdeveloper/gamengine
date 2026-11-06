using System;
using System.Runtime.InteropServices;

namespace GameEngine.Editor.Interop;

internal static partial class NativeMethods
{
    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint host_reflect_component_count(IntPtr host);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr host_reflect_component_name(IntPtr host, uint index);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern uint host_reflect_field_count(IntPtr host, uint componentIndex);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern IntPtr host_reflect_field_name(
        IntPtr host, uint componentIndex, uint fieldIndex);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    [return: MarshalAs(UnmanagedType.I1)]
    public static extern bool host_reflect_has_component(
        IntPtr host,
        ulong entityHandle,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string componentName);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_reflect_add_component(
        IntPtr host,
        ulong entityHandle,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string componentName);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_reflect_remove_component(
        IntPtr host,
        ulong entityHandle,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string componentName);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_reflect_set_field_floats(
        IntPtr host,
        ulong entityHandle,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string componentName,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string fieldName,
        [In] float[] values,
        uint floatCount);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_reflect_set_field_int(
        IntPtr host,
        ulong entityHandle,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string componentName,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string fieldName,
        int value);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_reflect_get_field_floats(
        IntPtr host,
        ulong entityHandle,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string componentName,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string fieldName,
        [Out] float[] outValues,
        uint floatCount);

    [DllImport(DllName, CallingConvention = CallingConvention.Cdecl)]
    public static extern HostResult host_reflect_get_field_int(
        IntPtr host,
        ulong entityHandle,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string componentName,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string fieldName,
        out int outValue);
}
