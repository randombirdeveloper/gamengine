using System.IO;
using System.IO.Pipes;
using System.Text;
using System.Text.Json;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class LiveSyncService : IDisposable
{
    private const string PipeName = "GameEngineLiveSync";
    private NamedPipeServerStream? _pipeServer;
    private StreamWriter? _writer;
    private bool _isDisposed;

    public bool IsConnected => _pipeServer?.IsConnected ?? false;
    public int PacketsSent { get; private set; }

    public event Action<string>? LogReceived;

    public void Start()
    {
        if (_pipeServer != null) return;
        Task.Run(ListenLoop);
    }

    private async Task ListenLoop()
    {
        bool hasLoggedListening = false;
        while (!_isDisposed)
        {
            try
            {
                _pipeServer = new NamedPipeServerStream(PipeName, PipeDirection.InOut, 1, PipeTransmissionMode.Byte, PipeOptions.Asynchronous);
                if (!hasLoggedListening)
                {
                    LogReceived?.Invoke("[LIVE-SYNC] Ready for engine connection on \\\\.\\pipe\\" + PipeName);
                    hasLoggedListening = true;
                }
                await _pipeServer.WaitForConnectionAsync();
                _writer = new StreamWriter(_pipeServer, Encoding.UTF8) { AutoFlush = true };
                LogReceived?.Invoke("[LIVE-SYNC] Engine connected! Real-time synchronization active.");

                var reader = new StreamReader(_pipeServer, Encoding.UTF8);
                while (_pipeServer.IsConnected && !_isDisposed)
                {
                    string? line = await reader.ReadLineAsync();
                    if (line == null) break;
                    LogReceived?.Invoke($"[LIVE-SYNC RECV] {line}");
                }
            }
            catch (Exception)
            {
            }
            finally
            {
                _writer?.Dispose();
                _writer = null;
                _pipeServer?.Dispose();
                _pipeServer = null;
                await Task.Delay(1000);
            }
        }
    }

    public void SendTransform(Entity entity)
    {
        if (!IsConnected || _writer == null) return;
        try
        {
            var packet = new
            {
                cmd = "SET_TRANSFORM",
                entity = entity.Name,
                x = entity.Transform.PositionX,
                y = entity.Transform.PositionY,
                z = entity.Transform.PositionZ,
                rotZ = entity.Transform.RotationZ,
                scaleX = entity.Transform.ScaleX,
                scaleY = entity.Transform.ScaleY
            };
            string json = JsonSerializer.Serialize(packet);
            _writer.WriteLine(json);
            PacketsSent++;
        }
        catch
        {
        }
    }

    public void SendEntityCreated(Entity entity)
    {
        if (!IsConnected || _writer == null) return;
        try
        {
            var packet = new
            {
                cmd = "SPAWN_ENTITY",
                entity = entity.Name,
                x = entity.Transform.PositionX,
                y = entity.Transform.PositionY
            };
            _writer.WriteLine(JsonSerializer.Serialize(packet));
            PacketsSent++;
        }
        catch
        {
        }
    }

    public void SendEntityDeleted(string entityName)
    {
        if (!IsConnected || _writer == null) return;
        try
        {
            var packet = new { cmd = "DELETE_ENTITY", entity = entityName };
            _writer.WriteLine(JsonSerializer.Serialize(packet));
            PacketsSent++;
        }
        catch
        {
        }
    }

    public void Dispose()
    {
        _isDisposed = true;
        _writer?.Dispose();
        _pipeServer?.Dispose();
    }
}
