using System.IO;
using System.Linq;
using System.Windows;
using GameEngine.Editor.Interop;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor;

public partial class App : Application
{
    protected override async void OnStartup(StartupEventArgs startupArgs)
    {
        base.OnStartup(startupArgs);

        string baseDir = AppDomain.CurrentDomain.BaseDirectory;
        string rootDir = baseDir;
        while (!string.IsNullOrEmpty(rootDir))
        {
            if (File.Exists(Path.Combine(rootDir, "CMakeLists.txt")) || Directory.Exists(Path.Combine(rootDir, "src"))) break;
            rootDir = Path.GetDirectoryName(rootDir) ?? "";
        }
        string searchDir = Path.Combine(rootDir, "build", "ninja-debug");
        EngineHost.ConfigureDllResolver(searchDir);

        try
        {
            uint abi = NativeMethods.host_abi_version();
            if (abi != EngineHost.ExpectedAbiVersion)
            {
                MessageBox.Show(
                    $"Engine ABI version mismatch. Expected {EngineHost.ExpectedAbiVersion}, found {abi}.",
                    "Engine Link Error",
                    MessageBoxButton.OK,
                    MessageBoxImage.Error);
                Shutdown(-1);
                return;
            }
        }
        catch (Exception ex)
        {
            MessageBox.Show(
                $"Failed to load native engine (engine.dll). Make sure the engine is compiled.\n\nDetails: {ex.Message}",
                "Engine Link Error",
                MessageBoxButton.OK,
                MessageBoxImage.Error);
            Shutdown(-1);
            return;
        }

        if (startupArgs.Args.Contains("--mcp"))
        {
            var viewModel = new MainViewModel();
            var mcpServer = new McpServerService(viewModel);
            await mcpServer.RunStdioServerAsync();
            Shutdown();
            return;
        }
    }
}
