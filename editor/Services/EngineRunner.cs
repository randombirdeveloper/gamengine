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

        string root = NativeRuntimePaths.ResolveEngineRoot(workspaceRoot);
        string exePath;
        try { exePath = NativeRuntimePaths.FindExecutable(root); }
        catch (FileNotFoundException exception) { OutputReceived?.Invoke(exception.Message); return false; }
        if (!File.Exists(exePath))
        {
            string alt = Path.Combine(workspaceRoot, "dist", "Windows", "engine_app.exe");
            if (File.Exists(alt)) exePath = alt;
            else
            {
                OutputReceived?.Invoke($"[ERROR] Game executable not found at: {exePath}");
                return false;
            }
        }

        var startInfo = new ProcessStartInfo
        {
            FileName = exePath,
            WorkingDirectory = workspaceRoot,
            UseShellExecute = false,
            CreateNoWindow = false,
            WindowStyle = ProcessWindowStyle.Normal
        };
        startInfo.ArgumentList.Add("--project");
        startInfo.ArgumentList.Add(workspaceRoot);
        if (!string.IsNullOrEmpty(scenePath))
        {
            startInfo.ArgumentList.Add("--scene");
            startInfo.ArgumentList.Add(scenePath);
        }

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

    private static string ResolveEngineRoot(string root)
    {
        if (File.Exists(Path.Combine(root, "build", "ninja-debug", "engine_app.exe"))) return root;
        string? parent = Path.GetDirectoryName(root);
        if (parent != null && File.Exists(Path.Combine(parent, "build", "ninja-debug", "engine_app.exe"))) return parent;
        return root;
    }
}
