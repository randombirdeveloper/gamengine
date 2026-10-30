namespace GameEngine.Editor.Models;

public sealed class MaterialComponent : Component
{
    public override string TypeName => "Material";

    public string AlbedoColorHex { get; set; } = "#FFFFFF";
    public string AlbedoTexturePath { get; set; } = "@assets://textures/default_albedo.png";
    public string NormalMapPath { get; set; } = "";
    public string AoMapPath { get; set; } = "";
    public float Metallic { get; set; } = 0.0f;
    public float Roughness { get; set; } = 0.5f;
    public string EmissiveColorHex { get; set; } = "#000000";
    public float EmissiveIntensity { get; set; } = 0.0f;
    public bool EnableAlphaBlend { get; set; } = false;
}
