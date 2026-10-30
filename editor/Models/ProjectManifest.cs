namespace GameEngine.Editor.Models;

public sealed class ProjectManifest
{
    public string ProjectName { get; set; } = "MyGame";
    public string Author { get; set; } = "Developer";
    public string EngineVersion { get; set; } = "1.0.0";
    public uint TargetFps { get; set; } = 60;
    public uint WindowWidth { get; set; } = 1280;
    public uint WindowHeight { get; set; } = 720;
    public string StartScene { get; set; } = "@scenes://main.scene";
    public bool Is3DMode { get; set; } = false;
    public string VfsRoot { get; set; } = "data";
}
