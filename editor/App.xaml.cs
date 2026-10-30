using System.Linq;
using System.Windows;
using GameEngine.Editor.Services;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor;

public partial class App : Application
{
    protected override async void OnStartup(StartupEventArgs startupArgs)
    {
        base.OnStartup(startupArgs);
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
