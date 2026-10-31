using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace GameEngine.Editor.Models;

public sealed class ProjectedTriangle
{
    public System.Windows.Point ScreenPointA { get; set; }
    public System.Windows.Point ScreenPointB { get; set; }
    public System.Windows.Point ScreenPointC { get; set; }
    public float DepthZ { get; set; }
    public System.Windows.Media.Color ShadedColor { get; set; }
    public bool IsWireframe { get; set; }
    public Entity? SourceEntity { get; set; }
}

public sealed class MeshVertex
{
    public float PositionX { get; set; }
    public float PositionY { get; set; }
    public float PositionZ { get; set; }
    public float NormalX { get; set; }
    public float NormalY { get; set; }
    public float NormalZ { get; set; }
    public float TexCoordU { get; set; }
    public float TexCoordV { get; set; }

    public MeshVertex(float posX = 0.0f, float posY = 0.0f, float posZ = 0.0f)
    {
        PositionX = posX;
        PositionY = posY;
        PositionZ = posZ;
    }
}

public sealed class MeshFace
{
    public int VertexIndexA { get; set; }
    public int VertexIndexB { get; set; }
    public int VertexIndexC { get; set; }
    public float NormalX { get; set; }
    public float NormalY { get; set; }
    public float NormalZ { get; set; }

    public MeshFace(int indexA = 0, int indexB = 0, int indexC = 0)
    {
        VertexIndexA = indexA;
        VertexIndexB = indexB;
        VertexIndexC = indexC;
    }
}

public sealed class MeshData
{
    public string Name { get; set; } = "DefaultMesh";
    public List<MeshVertex> Vertices { get; } = [];
    public List<MeshFace> Faces { get; } = [];
    public float MinX { get; set; }
    public float MinY { get; set; }
    public float MinZ { get; set; }
    public float MaxX { get; set; }
    public float MaxY { get; set; }
    public float MaxZ { get; set; }

    public float SizeX => MaxX - MinX;
    public float SizeY => MaxY - MinY;
    public float SizeZ => MaxZ - MinZ;

    public void RecalculateBounds()
    {
        if (Vertices.Count == 0) return;
        MinX = MaxX = Vertices[0].PositionX;
        MinY = MaxY = Vertices[0].PositionY;
        MinZ = MaxZ = Vertices[0].PositionZ;
        foreach (var vert in Vertices)
        {
            if (vert.PositionX < MinX) MinX = vert.PositionX;
            if (vert.PositionX > MaxX) MaxX = vert.PositionX;
            if (vert.PositionY < MinY) MinY = vert.PositionY;
            if (vert.PositionY > MaxY) MaxY = vert.PositionY;
            if (vert.PositionZ < MinZ) MinZ = vert.PositionZ;
            if (vert.PositionZ > MaxZ) MaxZ = vert.PositionZ;
        }
    }
}

public sealed class Mesh3DComponent : Component
{
    private string _meshPath = "@assets://models/cube.obj";
    private string _primitiveType = "Custom";
    private bool _isWireframe = false;
    private bool _castShadows = true;
    private bool _receiveShadows = true;
    private string _tintColorHex = "#CCCCCC";

    public override string TypeName => "Mesh3D";

    public string MeshPath
    {
        get => _meshPath;
        set { if (_meshPath != value) { _meshPath = value; OnPropertyChanged(); } }
    }

    public string PrimitiveType
    {
        get => _primitiveType;
        set { if (_primitiveType != value) { _primitiveType = value; OnPropertyChanged(); } }
    }

    public bool IsWireframe
    {
        get => _isWireframe;
        set { if (_isWireframe != value) { _isWireframe = value; OnPropertyChanged(); } }
    }

    public bool CastShadows
    {
        get => _castShadows;
        set { if (_castShadows != value) { _castShadows = value; OnPropertyChanged(); } }
    }

    public bool ReceiveShadows
    {
        get => _receiveShadows;
        set { if (_receiveShadows != value) { _receiveShadows = value; OnPropertyChanged(); } }
    }

    public string TintColorHex
    {
        get => _tintColorHex;
        set { if (_tintColorHex != value) { _tintColorHex = value; OnPropertyChanged(); } }
    }
}

public sealed class Material3DComponent : Component
{
    private string _albedoColorHex = "#A0A0A0";
    private float _roughness = 0.5f;
    private float _metallic = 0.0f;
    private string _normalMapPath = "";
    private string _emissiveColorHex = "#000000";
    private float _emissiveIntensity = 0.0f;

    public override string TypeName => "Material3D";

    public string AlbedoColorHex
    {
        get => _albedoColorHex;
        set { if (_albedoColorHex != value) { _albedoColorHex = value; OnPropertyChanged(); } }
    }

    public float Roughness
    {
        get => _roughness;
        set { if (_roughness != value) { _roughness = value; OnPropertyChanged(); } }
    }

    public float Metallic
    {
        get => _metallic;
        set { if (_metallic != value) { _metallic = value; OnPropertyChanged(); } }
    }

    public string NormalMapPath
    {
        get => _normalMapPath;
        set { if (_normalMapPath != value) { _normalMapPath = value; OnPropertyChanged(); } }
    }

    public string EmissiveColorHex
    {
        get => _emissiveColorHex;
        set { if (_emissiveColorHex != value) { _emissiveColorHex = value; OnPropertyChanged(); } }
    }

    public float EmissiveIntensity
    {
        get => _emissiveIntensity;
        set { if (_emissiveIntensity != value) { _emissiveIntensity = value; OnPropertyChanged(); } }
    }

    public string ShaderName { get; set; } = "PBR";
}
