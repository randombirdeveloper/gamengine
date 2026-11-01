using System.IO;
using System.Media;

namespace GameEngine.Editor.Services;

public static class FpsAudioService
{
    private static readonly Dictionary<string, SoundPlayer> SoundCache = new(StringComparer.OrdinalIgnoreCase);
    private static string? _audioRootDir;

    public static void Initialize(string projectRoot)
    {
        _audioRootDir = Path.Combine(projectRoot, "data", "assets", "audio");
    }

    public static void PlaySfx(string soundName)
    {
        if (string.IsNullOrWhiteSpace(soundName)) return;
        try
        {
            var player = GetOrCreatePlayer(soundName);
            player?.Play();
        }
        catch
        {
        }
    }

    private static SoundPlayer? GetOrCreatePlayer(string soundName)
    {
        if (SoundCache.TryGetValue(soundName, out var existing))
        {
            return existing;
        }

        string basePath = _audioRootDir ?? Path.Combine(Directory.GetCurrentDirectory(), "data", "assets", "audio");
        string fullPath = Path.Combine(basePath, soundName);
        if (!File.Exists(fullPath))
        {
            string fallbackPath = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "data", "assets", "audio", soundName);
            if (File.Exists(fallbackPath)) fullPath = fallbackPath;
            else return null;
        }

        try
        {
            var player = new SoundPlayer(fullPath);
            player.Load();
            SoundCache[soundName] = player;
            return player;
        }
        catch
        {
            return null;
        }
    }
}
