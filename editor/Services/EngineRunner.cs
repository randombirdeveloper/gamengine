using System.Diagnostics;
using System.IO;

namespace GameEngine.Editor.Services;

public sealed class EngineRunner
{
    private Process? _engineProcess;

    public bool IsRunning => _engineProcess != null && !_engineProcess.HasExited;

    public event Action<bool>? StateChanged;
    public event Action<string>? OutputReceived;

    public bool StartGame(string workspaceRoot, string? scenePath = null)
    {
        if (IsRunning) { return false; }

        string exePath = Path.Combine(workspaceRoot, "build", "ninja-debug", "engine_app.exe");
        if (!File.Exists(exePath))
        {
            string alt = Path.Combine(workspaceRoot, "dist", "GameBuild", "MyAwesomeGame.exe");
            if (File.Exists(alt)) exePath = alt;
            else
            {
                OutputReceived?.Invoke($"[ERROR] Game executable not found at: {exePath}");
                return false;
            }
        }

        string args = string.IsNullOrEmpty(scenePath) ? "" : $"--scene \"{scenePath}\"";

        var startInfo = new ProcessStartInfo
        {
            FileName = exePath,
            Arguments = args,
            WorkingDirectory = workspaceRoot,
            UseShellExecute = false,
            CreateNoWindow = false,
            WindowStyle = ProcessWindowStyle.Normal
        };

        try
        {
            _engineProcess = new Process { StartInfo = startInfo, EnableRaisingEvents = true };
            _engineProcess.Exited += (_, _) =>
            {
                StateChanged?.Invoke(false);
                OutputReceived?.Invoke("[GAME] Game process stopped.");
            };

            _engineProcess.Start();
            StateChanged?.Invoke(true);
            OutputReceived?.Invoke($"[GAME] Started game process (PID: {_engineProcess.Id}).");
            return true;
        }
        catch (Exception ex)
        {
            OutputReceived?.Invoke($"[LAUNCH EXCEPTION] {ex.Message}");
            return false;
        }
    }

    public void StopGame()
    {
        if (!IsRunning || _engineProcess == null) { return; }
        try
        {
            _engineProcess.Kill(true);
            _engineProcess.Dispose();
            _engineProcess = null;
            StateChanged?.Invoke(false);
            OutputReceived?.Invoke("[GAME] Game process terminated by user.");
        }
        catch (Exception ex)
        {
            OutputReceived?.Invoke($"[STOP EXCEPTION] {ex.Message}");
        }
    }
}
