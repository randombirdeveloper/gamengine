using System.IO;

namespace GameEngine.Editor.Services;

public sealed class ScriptHotReloadService : IDisposable
{
    private FileSystemWatcher? _watcher;
    private DateTime _lastTrigger = DateTime.MinValue;

    public event Action<string>? ScriptModified;

    public void Start(string scriptsDirectory)
    {
        if (!Directory.Exists(scriptsDirectory))
        {
            Directory.CreateDirectory(scriptsDirectory);
        }

        _watcher = new FileSystemWatcher(scriptsDirectory, "*.c")
        {
            NotifyFilter = NotifyFilters.LastWrite | NotifyFilters.FileName | NotifyFilters.Size,
            EnableRaisingEvents = true
        };

        _watcher.Changed += OnFileChanged;
        _watcher.Created += OnFileChanged;
    }

    private void OnFileChanged(object sender, FileSystemEventArgs e)
    {
        if ((DateTime.UtcNow - _lastTrigger).TotalMilliseconds < 500)
        {
            return;
        }

        _lastTrigger = DateTime.UtcNow;
        ScriptModified?.Invoke(e.FullPath);
    }

    public void Stop()
    {
        if (_watcher != null)
        {
            _watcher.EnableRaisingEvents = false;
            _watcher.Dispose();
            _watcher = null;
        }
    }

    public void Dispose()
    {
        Stop();
    }
}
