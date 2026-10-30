namespace GameEngine.Editor.Interop;

public sealed class EngineHostException : Exception
{
    public HostResult ResultCode { get; }

    public EngineHostException(HostResult code, string message)
        : base($"{message} (ResultCode: {code})")
    {
        ResultCode = code;
    }

    public EngineHostException(string message)
        : base(message)
    {
        ResultCode = HostResult.ErrGeneric;
    }
}
