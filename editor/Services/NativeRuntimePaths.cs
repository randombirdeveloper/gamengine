using System.IO;

namespace GameEngine.Editor.Services;

public static class NativeRuntimePaths
{
    public static string ResolveEngineRoot(string workspace)
    {
        foreach (string initial in new[] { workspace, AppContext.BaseDirectory })
        {
            string? directory = Path.GetFullPath(initial);
            while (directory != null)
            {
                if (File.Exists(Path.Combine(directory, "CMakeLists.txt"))) return directory;
                directory = Path.GetDirectoryName(directory);
            }
        }
        throw new DirectoryNotFoundException("Native engine workspace could not be located.");
    }

    public static string FindExecutable(string engineRoot)
    {
        string[] candidates = { Path.Combine(engineRoot, "build", "ninja-release", "engine_app.exe"),
            Path.Combine(engineRoot, "build", "ninja-debug", "engine_app.exe") };
        return candidates.Where(File.Exists).OrderByDescending(File.GetLastWriteTimeUtc).FirstOrDefault()
            ?? throw new FileNotFoundException("Build the native engine before starting FPS play mode.");
    }
}
