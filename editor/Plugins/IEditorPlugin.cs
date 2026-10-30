namespace GameEngine.Editor.Plugins;

public interface IEditorPlugin
{
    string Id { get; }
    string Name { get; }
    string Version { get; }
    string Author { get; }
    string Description { get; }

    void Initialize(IPluginContext context);
    void Shutdown();
}
