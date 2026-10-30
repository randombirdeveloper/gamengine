using System.IO;
using System.Media;

namespace GameEngine.Editor.Services;

public sealed class AudioPlayerService : IDisposable
{
    private static AudioPlayerService? _instance;
    public static AudioPlayerService Instance => _instance ??= new AudioPlayerService();

    private SoundPlayer? _player;

    public bool IsPlaying { get; private set; }
    public string? CurrentFile { get; private set; }

    public bool Play(string filePath)
    {
        try
        {
            if (!File.Exists(filePath))
            {
                return false;
            }

            Stop();

            _player = new SoundPlayer(filePath);
            _player.Load();
            _player.Play();
            IsPlaying = true;
            CurrentFile = filePath;
            return true;
        }
        catch
        {
            Stop();
            return false;
        }
    }

    public void Stop()
    {
        try
        {
            _player?.Stop();
            _player?.Dispose();
            _player = null;
        }
        catch
        {
        }
        finally
        {
            IsPlaying = false;
            CurrentFile = null;
        }
    }

    public void Dispose()
    {
        Stop();
    }
}
