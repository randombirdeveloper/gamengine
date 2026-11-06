namespace GameEngine.Editor.Models;

public sealed class ProjectWindowDesc
{
    public uint Width { get; set; } = 1280;
    public uint Height { get; set; } = 720;
    public bool Fullscreen { get; set; } = false;
}

public sealed class ProjectManifest
{
    public uint SchemaVersion { get; set; } = 3;
    public string ProjectId { get; set; } = "hospital_fps";
    public string ProjectName { get; set; } = "HospitalFPS";
    public string GameVersion { get; set; } = "0.1.0";
    public string RequiredEngineVersion { get; set; } = "0.1.0";
    public string GameModule { get; set; } = "example_fps";
    public uint GameModuleAbi { get; set; } = 3;
    public string DefaultLocale { get; set; } = "tr-TR";
    public string FallbackLocale { get; set; } = "en-US";
    public uint TargetFps { get; set; } = 60;
    public ProjectWindowDesc Window { get; set; } = new();
    public string StartScene { get; set; } = "@scenes://hospital_main.scene";
    public string VfsRoot { get; set; } = "data";
    public uint SaveSchemaVersion { get; set; } = 1;

    public string Author { get; set; } = "Developer";
    public string TemplateType { get; set; } = "2D Platformer";
    public bool Is3DMode { get; set; } = false;
    public bool AutoSaveEnabled { get; set; } = true;
    public string LastSavedTimestamp { get; set; } = "";
    public List<string> Scenes { get; set; } = ["@scenes://hospital_main.scene"];

    public string EngineVersion { get => RequiredEngineVersion; set => RequiredEngineVersion = value; }
    public uint WindowWidth { get => Window.Width; set => Window.Width = value; }
    public uint WindowHeight { get => Window.Height; set => Window.Height = value; }
}
