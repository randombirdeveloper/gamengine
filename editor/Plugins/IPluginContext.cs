using System.Windows;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Plugins;

public interface IPluginContext
{
    MainViewModel ViewModel { get; }
    string WorkspaceRoot { get; }
    void RegisterMenuItem(string menuPath, Action action, string? shortcut = null);
    void RegisterToolbarButton(string tooltip, FrameworkElement icon, Action action);
    void RegisterBottomTab(string tabTitle, FrameworkElement panelView);
    void LogInfo(string message);
    void LogWarning(string message);
    void LogError(string message);
}
