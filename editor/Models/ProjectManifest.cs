namespace GameEngine.Editor.Models;

public sealed class ProjectManifest
{
    public string ProjectName { get; set; } = "MyGame";
    public string Author { get; set; } = "Developer";
    public string EngineVersion { get; set; } = "2.0.0";
    public string TemplateType { get; set; } = "2D Platformer";
    public string GameModule { get; set; } = "platformer";
    public string DefaultLocale { get; set; } = "tr-TR";
    public uint TargetFps { get; set; } = 60;
    public uint WindowWidth { get; set; } = 1280;
    public uint WindowHeight { get; set; } = 720;
    public string StartScene { get; set; } = "@scenes://main.scene";
    public bool Is3DMode { get; set; } = false;
    public bool AutoSaveEnabled { get; set; } = true;
    public string VfsRoot { get; set; } = "data";
    public string LastSavedTimestamp { get; set; } = "";
    public List<string> Scenes { get; set; } = ["@scenes://main.scene"];
}
