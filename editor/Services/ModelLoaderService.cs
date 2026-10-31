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
        float cx = (mesh.MinX + mesh.MaxX) * 0.5f, cy = (mesh.MinY + mesh.MaxY) * 0.5f, cz = (mesh.MinZ + mesh.MaxZ) * 0.5f;
        bool isRadialClosed = mesh.Name is "Cube" or "Sphere" or "Cylinder";
        foreach (var face in mesh.Faces)
        {
            if (face.VertexIndexA >= mesh.Vertices.Count || face.VertexIndexB >= mesh.Vertices.Count || face.VertexIndexC >= mesh.Vertices.Count) continue;
            var a = mesh.Vertices[face.VertexIndexA]; var b = mesh.Vertices[face.VertexIndexB]; var c = mesh.Vertices[face.VertexIndexC];
            float e1x = b.PositionX - a.PositionX, e1y = b.PositionY - a.PositionY, e1z = b.PositionZ - a.PositionZ;
            float e2x = c.PositionX - a.PositionX, e2y = c.PositionY - a.PositionY, e2z = c.PositionZ - a.PositionZ;
            float nx = (e2y * e1z) - (e2z * e1y), ny = (e2z * e1x) - (e2x * e1z), nz = (e2x * e1y) - (e2y * e1x);
            float len = MathF.Sqrt((nx * nx) + (ny * ny) + (nz * nz));
            if (len > 0.0001f)
            {
                nx /= len; ny /= len; nz /= len;
                if (isRadialClosed && (nx * (((a.PositionX + b.PositionX + c.PositionX) / 3.0f) - cx) + ny * (((a.PositionY + b.PositionY + c.PositionY) / 3.0f) - cy) + nz * (((a.PositionZ + b.PositionZ + c.PositionZ) / 3.0f) - cz)) < 0.0f)
                { nx = -nx; ny = -ny; nz = -nz; }
                face.NormalX = nx; face.NormalY = ny; face.NormalZ = nz;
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
        int divs = 8;
        float halfW = width * 0.5f, halfD = depth * 0.5f;
        for (int z = 0; z <= divs; z++)
        {
            float pz = -halfD + (depth * z / divs);
            for (int x = 0; x <= divs; x++)
            {
                float px = -halfW + (width * x / divs);
                plane.Vertices.Add(new MeshVertex(px, 0.0f, pz));
            }
        }
        for (int z = 0; z < divs; z++)
        {
            for (int x = 0; x < divs; x++)
            {
                int i0 = z * (divs + 1) + x, i1 = i0 + 1, i2 = i0 + (divs + 1), i3 = i2 + 1;
                plane.Faces.Add(new MeshFace(i0, i2, i1));
                plane.Faces.Add(new MeshFace(i1, i2, i3));
            }
        }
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
