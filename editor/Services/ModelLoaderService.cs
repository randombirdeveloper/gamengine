using System.Globalization;
using System.IO;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class ModelLoaderService
{
    private static readonly Dictionary<string, MeshData> MeshCache = new(StringComparer.OrdinalIgnoreCase);

    public static MeshData GetOrLoadMesh(string pathOrPrimitive, string? primitiveFallback = null)
    {
        string cacheKey = $"{pathOrPrimitive}|{primitiveFallback}";
        if (MeshCache.TryGetValue(cacheKey, out var cachedMesh))
        {
            return cachedMesh;
        }

        string resolvedPath = ResolveAssetPath(pathOrPrimitive);
        string prim = !string.IsNullOrWhiteSpace(primitiveFallback) && !primitiveFallback.Equals("Custom", StringComparison.OrdinalIgnoreCase)
            ? primitiveFallback
            : pathOrPrimitive;

        MeshData generatedMesh;
        if (!string.IsNullOrWhiteSpace(resolvedPath) && File.Exists(resolvedPath))
            generatedMesh = LoadObjFromFile(resolvedPath);
        else if (prim.Equals("Cube", StringComparison.OrdinalIgnoreCase))
            generatedMesh = CreatePrimitiveCube(1.0f);
        else if (prim.Equals("Sphere", StringComparison.OrdinalIgnoreCase))
            generatedMesh = CreatePrimitiveSphere(0.5f, 10, 16);
        else if (prim.Equals("Plane", StringComparison.OrdinalIgnoreCase))
            generatedMesh = CreatePrimitivePlane(10.0f, 10.0f);
        else if (prim.Equals("Cylinder", StringComparison.OrdinalIgnoreCase))
            generatedMesh = CreatePrimitiveCylinder(0.5f, 1.5f, 12);
        else
            generatedMesh = CreatePrimitiveCube(1.0f);

        MeshCache[cacheKey] = generatedMesh;
        return generatedMesh;
    }

    private static string ResolveAssetPath(string rawPath)
    {
        if (string.IsNullOrWhiteSpace(rawPath)) return "";
        if (File.Exists(rawPath)) return rawPath;
        if (rawPath.StartsWith("@assets://", StringComparison.OrdinalIgnoreCase))
        {
            string rel = rawPath.Substring("@assets://".Length).Replace('/', Path.DirectorySeparatorChar);
            string dir = AppDomain.CurrentDomain.BaseDirectory;
            while (!string.IsNullOrEmpty(dir))
            {
                string candidate = Path.Combine(dir, "data", "assets", rel);
                if (File.Exists(candidate)) return candidate;
                dir = Path.GetDirectoryName(dir) ?? "";
            }
        }
        return rawPath;
    }

    public static MeshData LoadObjFromFile(string filePath)
    {
        if (!File.Exists(filePath)) return CreatePrimitiveCube(1.0f);
        string fileContent = File.ReadAllText(filePath);
        return LoadObjFromText(fileContent, Path.GetFileNameWithoutExtension(filePath));
    }

    public static MeshData LoadObjFromText(string text, string meshName)
    {
        var mesh = new MeshData { Name = meshName };
        using var reader = new StringReader(text);
        string? currentLine;

        while ((currentLine = reader.ReadLine()) != null)
        {
            string trimmed = currentLine.Trim();
            if (trimmed.Length == 0) continue;

            string[] tokens = trimmed.Split(' ', StringSplitOptions.RemoveEmptyEntries);
            if (tokens.Length < 2) continue;

            string prefix = tokens[0].ToLowerInvariant();
            if (prefix == "v" && tokens.Length >= 4)
            {
                if (float.TryParse(tokens[1], NumberStyles.Float, CultureInfo.InvariantCulture, out float posX) &&
                    float.TryParse(tokens[2], NumberStyles.Float, CultureInfo.InvariantCulture, out float posY) &&
                    float.TryParse(tokens[3], NumberStyles.Float, CultureInfo.InvariantCulture, out float posZ))
                {
                    mesh.Vertices.Add(new MeshVertex(posX, posY, posZ));
                }
            }
            else if (prefix == "f" && tokens.Length >= 4)
            {
                int indexA = ParseFaceIndex(tokens[1], mesh.Vertices.Count);
                int indexB = ParseFaceIndex(tokens[2], mesh.Vertices.Count);
                int indexC = ParseFaceIndex(tokens[3], mesh.Vertices.Count);

                if (indexA >= 0 && indexB >= 0 && indexC >= 0)
                {
                    mesh.Faces.Add(new MeshFace(indexA, indexB, indexC));
                    if (tokens.Length >= 5)
                    {
                        int indexD = ParseFaceIndex(tokens[4], mesh.Vertices.Count);
                        if (indexD >= 0)
                        {
                            mesh.Faces.Add(new MeshFace(indexA, indexC, indexD));
                        }
                    }
                }
            }
        }

        mesh.RecalculateBounds();
        ComputeFaceNormals(mesh);
        return mesh;
    }

    private static int ParseFaceIndex(string token, int totalVertexCount)
    {
        string[] parts = token.Split('/');
        if (int.TryParse(parts[0], out int rawIndex))
        {
            if (rawIndex > 0) return rawIndex - 1;
            if (rawIndex < 0) return totalVertexCount + rawIndex;
        }
        return -1;
    }

    private static void ComputeFaceNormals(MeshData mesh)
    {
        foreach (var face in mesh.Faces)
        {
            if (face.VertexIndexA >= mesh.Vertices.Count ||
                face.VertexIndexB >= mesh.Vertices.Count ||
                face.VertexIndexC >= mesh.Vertices.Count) continue;

            var vertA = mesh.Vertices[face.VertexIndexA];
            var vertB = mesh.Vertices[face.VertexIndexB];
            var vertC = mesh.Vertices[face.VertexIndexC];

            float edge1X = vertB.PositionX - vertA.PositionX;
            float edge1Y = vertB.PositionY - vertA.PositionY;
            float edge1Z = vertB.PositionZ - vertA.PositionZ;

            float edge2X = vertC.PositionX - vertA.PositionX;
            float edge2Y = vertC.PositionY - vertA.PositionY;
            float edge2Z = vertC.PositionZ - vertA.PositionZ;

            float normalX = (edge1Y * edge2Z) - (edge1Z * edge2Y);
            float normalY = (edge1Z * edge2X) - (edge1X * edge2Z);
            float normalZ = (edge1X * edge2Y) - (edge1Y * edge2X);

            float length = MathF.Sqrt((normalX * normalX) + (normalY * normalY) + (normalZ * normalZ));
            if (length > 0.0001f)
            {
                face.NormalX = normalX / length;
                face.NormalY = normalY / length;
                face.NormalZ = normalZ / length;
            }
        }
    }

    public static MeshData CreatePrimitiveCube(float halfExtent)
    {
        var cube = new MeshData { Name = "Cube" };
        cube.Vertices.Add(new MeshVertex(-halfExtent, -halfExtent, -halfExtent));
        cube.Vertices.Add(new MeshVertex(halfExtent, -halfExtent, -halfExtent));
        cube.Vertices.Add(new MeshVertex(halfExtent, halfExtent, -halfExtent));
        cube.Vertices.Add(new MeshVertex(-halfExtent, halfExtent, -halfExtent));
        cube.Vertices.Add(new MeshVertex(-halfExtent, -halfExtent, halfExtent));
        cube.Vertices.Add(new MeshVertex(halfExtent, -halfExtent, halfExtent));
        cube.Vertices.Add(new MeshVertex(halfExtent, halfExtent, halfExtent));
        cube.Vertices.Add(new MeshVertex(-halfExtent, halfExtent, halfExtent));

        int[][] faceIndices = [
            [0, 1, 2, 3],
            [5, 4, 7, 6],
            [4, 0, 3, 7],
            [1, 5, 6, 2],
            [3, 2, 6, 7],
            [4, 5, 1, 0]
        ];

        foreach (var face in faceIndices)
        {
            cube.Faces.Add(new MeshFace(face[0], face[1], face[2]));
            cube.Faces.Add(new MeshFace(face[0], face[2], face[3]));
        }

        cube.RecalculateBounds();
        ComputeFaceNormals(cube);
        return cube;
    }

    public static MeshData CreatePrimitivePlane(float width, float depth)
    {
        var plane = new MeshData { Name = "Plane" };
        float halfWidth = width * 0.5f;
        float halfDepth = depth * 0.5f;

        plane.Vertices.Add(new MeshVertex(-halfWidth, 0.0f, -halfDepth));
        plane.Vertices.Add(new MeshVertex(halfWidth, 0.0f, -halfDepth));
        plane.Vertices.Add(new MeshVertex(halfWidth, 0.0f, halfDepth));
        plane.Vertices.Add(new MeshVertex(-halfWidth, 0.0f, halfDepth));

        plane.Faces.Add(new MeshFace(0, 1, 2));
        plane.Faces.Add(new MeshFace(0, 2, 3));

        plane.RecalculateBounds();
        ComputeFaceNormals(plane);
        return plane;
    }

    public static MeshData CreatePrimitiveSphere(float radius, int rings, int sectors)
    {
        var sphere = new MeshData { Name = "Sphere" };
        float ringStep = MathF.PI / rings;
        float sectorStep = (2.0f * MathF.PI) / sectors;

        for (int ringIndex = 0; ringIndex <= rings; ringIndex++)
        {
            float ringAngle = (MathF.PI * 0.5f) - (ringIndex * ringStep);
            float currentY = radius * MathF.Sin(ringAngle);
            float radiusXZ = radius * MathF.Cos(ringAngle);

            for (int sectorIndex = 0; sectorIndex <= sectors; sectorIndex++)
            {
                float sectorAngle = sectorIndex * sectorStep;
                float currentX = radiusXZ * MathF.Cos(sectorAngle);
                float currentZ = radiusXZ * MathF.Sin(sectorAngle);
                sphere.Vertices.Add(new MeshVertex(currentX, currentY, currentZ));
            }
        }

        for (int ringIndex = 0; ringIndex < rings; ringIndex++)
        {
            int currentRingStart = ringIndex * (sectors + 1);
            int nextRingStart = (ringIndex + 1) * (sectors + 1);

            for (int sectorIndex = 0; sectorIndex < sectors; sectorIndex++)
            {
                int indexA = currentRingStart + sectorIndex;
                int indexB = nextRingStart + sectorIndex;
                int indexC = nextRingStart + sectorIndex + 1;
                int indexD = currentRingStart + sectorIndex + 1;

                if (ringIndex != 0) sphere.Faces.Add(new MeshFace(indexA, indexB, indexC));
                if (ringIndex != rings - 1) sphere.Faces.Add(new MeshFace(indexA, indexC, indexD));
            }
        }

        sphere.RecalculateBounds();
        ComputeFaceNormals(sphere);
        return sphere;
    }

    public static MeshData CreatePrimitiveCylinder(float radius, float height, int sectors)
    {
        var cylinder = new MeshData { Name = "Cylinder" };
        float halfHeight = height * 0.5f;
        float sectorStep = (2.0f * MathF.PI) / sectors;

        cylinder.Vertices.Add(new MeshVertex(0.0f, halfHeight, 0.0f));
        cylinder.Vertices.Add(new MeshVertex(0.0f, -halfHeight, 0.0f));

        for (int sectorIndex = 0; sectorIndex < sectors; sectorIndex++)
        {
            float angle = sectorIndex * sectorStep;
            float posX = radius * MathF.Cos(angle);
            float posZ = radius * MathF.Sin(angle);
            cylinder.Vertices.Add(new MeshVertex(posX, halfHeight, posZ));
            cylinder.Vertices.Add(new MeshVertex(posX, -halfHeight, posZ));
        }

        for (int sectorIndex = 0; sectorIndex < sectors; sectorIndex++)
        {
            int nextSector = (sectorIndex + 1) % sectors;
            int topCurrent = 2 + (sectorIndex * 2);
            int bottomCurrent = topCurrent + 1;
            int topNext = 2 + (nextSector * 2);
            int bottomNext = topNext + 1;

            cylinder.Faces.Add(new MeshFace(0, topNext, topCurrent));
            cylinder.Faces.Add(new MeshFace(1, bottomCurrent, bottomNext));
            cylinder.Faces.Add(new MeshFace(topCurrent, topNext, bottomNext));
            cylinder.Faces.Add(new MeshFace(topCurrent, bottomNext, bottomCurrent));
        }

        cylinder.RecalculateBounds();
        ComputeFaceNormals(cylinder);
        return cylinder;
    }
}
