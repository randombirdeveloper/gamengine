using System.Diagnostics;
using System.Windows;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Tests;

public static class EditorNativeFpsTests
{
    public static async Task<int> RunAsync(string root)
    {
        var viewport = new NativeFpsViewport();
        var window = new Window { Content = viewport, Width = 960, Height = 640, Title = "Native FPS integration validation" };
        string? failure = null;
        viewport.Failed += message => failure = message;
        var scene = new Scene { Name = "Native FPS validation", GameModule = "fps3d", IsDirty = true };
        string? originalPath = scene.FilePath;
        try
        {
            window.Show();
            for (int iteration = 0; iteration < 2; iteration++)
            {
                viewport.Start(root, scene);
                var timeout = Stopwatch.StartNew();
                while (!viewport.IsAttached && failure == null && timeout.Elapsed < TimeSpan.FromSeconds(30)) await Task.Delay(50);
                if (failure != null || !viewport.IsAttached) throw new InvalidOperationException(failure ?? "Native viewport did not attach.");
                window.Width = 1024;
                window.Height = 700;
                await Task.Delay(3000);
                if (!viewport.IsAttached) throw new InvalidOperationException("Native viewport stopped while rendering or resizing.");
                viewport.Stop();
                if (viewport.IsRunning) throw new InvalidOperationException("Native FPS process did not stop.");
                if (!scene.IsDirty || scene.FilePath != originalPath) throw new InvalidOperationException("Play mode modified the source scene.");
            }
            Console.WriteLine("[PASS] Native FPS attach, resize, render lifetime, stop, restart, and scene isolation.");
            return 0;
        }
        catch (Exception exception)
        {
            Console.Error.WriteLine(exception);
            return 1;
        }
        finally { viewport.Stop(); window.Close(); }
    }
}
