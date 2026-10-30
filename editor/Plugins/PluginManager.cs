using System.Collections.ObjectModel;
using System.Windows;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Plugins;

public sealed class PluginMenuItemDescriptor
{
    public required string MenuPath { get; init; }
    public required Action Action { get; init; }
    public string? Shortcut { get; init; }
}

public sealed class PluginToolbarItemDescriptor
{
    public required string Tooltip { get; init; }
    public required FrameworkElement Icon { get; init; }
    public required Action Action { get; init; }
}

public sealed class PluginTabDescriptor
{
    public required string TabTitle { get; init; }
    public required FrameworkElement PanelView { get; init; }
}

public sealed class PluginManager : IPluginContext
{
    private readonly MainViewModel _viewModel;
    private readonly List<IEditorPlugin> _plugins = [];

    public MainViewModel ViewModel => _viewModel;
    public string WorkspaceRoot => _viewModel.WorkspaceRoot;

    public ObservableCollection<PluginMenuItemDescriptor> CustomMenuItems { get; } = [];
    public ObservableCollection<PluginToolbarItemDescriptor> CustomToolbarItems { get; } = [];
    public ObservableCollection<PluginTabDescriptor> CustomTabs { get; } = [];
    public ReadOnlyCollection<IEditorPlugin> ActivePlugins => _plugins.AsReadOnly();

    public event Action<PluginMenuItemDescriptor>? MenuItemRegistered;
    public event Action<PluginToolbarItemDescriptor>? ToolbarItemRegistered;
    public event Action<PluginTabDescriptor>? TabRegistered;

    public PluginManager(MainViewModel viewModel)
    {
        _viewModel = viewModel;
    }

    public void RegisterPlugin(IEditorPlugin plugin)
    {
        if (_plugins.Any(p => p.Id == plugin.Id)) return;
        _plugins.Add(plugin);
        plugin.Initialize(this);
        LogInfo($"[PLUGIN] Loaded '{plugin.Name}' v{plugin.Version} by {plugin.Author}.");
    }

    public void UnregisterPlugin(string pluginId)
    {
        var found = _plugins.FirstOrDefault(p => p.Id == pluginId);
        if (found == null) return;
        found.Shutdown();
        _plugins.Remove(found);
        LogInfo($"[PLUGIN] Unloaded '{found.Name}'.");
    }

    public void ShutdownAll()
    {
        foreach (var p in _plugins) p.Shutdown();
        _plugins.Clear();
        CustomMenuItems.Clear();
        CustomToolbarItems.Clear();
        CustomTabs.Clear();
    }

    public void RegisterMenuItem(string menuPath, Action action, string? shortcut = null)
    {
        var item = new PluginMenuItemDescriptor { MenuPath = menuPath, Action = action, Shortcut = shortcut };
        CustomMenuItems.Add(item);
        MenuItemRegistered?.Invoke(item);
    }

    public void RegisterToolbarButton(string tooltip, FrameworkElement icon, Action action)
    {
        var item = new PluginToolbarItemDescriptor { Tooltip = tooltip, Icon = icon, Action = action };
        CustomToolbarItems.Add(item);
        ToolbarItemRegistered?.Invoke(item);
    }

    public void RegisterBottomTab(string tabTitle, FrameworkElement panelView)
    {
        var item = new PluginTabDescriptor { TabTitle = tabTitle, PanelView = panelView };
        CustomTabs.Add(item);
        TabRegistered?.Invoke(item);
    }

    public void LogInfo(string message) => _viewModel.AddLog(message);
    public void LogWarning(string message) => _viewModel.AddLog($"[WARN] {message}");
    public void LogError(string message) => _viewModel.AddLog($"[ERROR] {message}");
}
