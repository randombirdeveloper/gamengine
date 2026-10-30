using System.IO;
using System.Text.Json;

namespace GameEngine.Editor.Services;

public sealed class SpriteFrameDesc
{
    public string Name { get; set; } = "";
    public int X { get; set; }
    public int Y { get; set; }
    public int Width { get; set; }
    public int Height { get; set; }
    public float U0 { get; set; }
    public float V0 { get; set; }
    public float U1 { get; set; }
    public float V1 { get; set; }
}

public sealed class AtlasManifest
{
    public string TexturePath { get; set; } = "";
    public int TotalWidth { get; set; }
    public int TotalHeight { get; set; }
    public List<SpriteFrameDesc> Frames { get; set; } = new();
}

public static class SpriteSlicerService
{
    public static List<SpriteFrameDesc> ComputeGridSlices(int imgWidth, int imgHeight, int cellWidth, int cellHeight, int padding = 0)
    {
        var frames = new List<SpriteFrameDesc>();
        if (cellWidth <= 0 || cellHeight <= 0 || imgWidth <= 0 || imgHeight <= 0) return frames;

        int cols = (imgWidth + padding) / (cellWidth + padding);
        int rows = (imgHeight + padding) / (cellHeight + padding);

        int index = 0;
        for (int r = 0; r < rows; r++)
        {
            for (int c = 0; c < cols; c++)
            {
                int x = c * (cellWidth + padding);
                int y = r * (cellHeight + padding);
                if (x + cellWidth > imgWidth || y + cellHeight > imgHeight) continue;

                frames.Add(new SpriteFrameDesc
                {
                    Name = $"frame_{index++}",
                    X = x,
                    Y = y,
                    Width = cellWidth,
                    Height = cellHeight,
                    U0 = (float)x / imgWidth,
                    V0 = (float)y / imgHeight,
                    U1 = (float)(x + cellWidth) / imgWidth,
                    V1 = (float)(y + cellHeight) / imgHeight
                });
            }
        }
        return frames;
    }

    public static string ExportAtlasFile(string textureVfsPath, int imgWidth, int imgHeight, List<SpriteFrameDesc> frames, string outputDirectory)
    {
        Directory.CreateDirectory(outputDirectory);
        string baseName = Path.GetFileNameWithoutExtension(textureVfsPath);
        string outPath = Path.Combine(outputDirectory, $"{baseName}.atlas");

        var manifest = new AtlasManifest
        {
            TexturePath = textureVfsPath,
            TotalWidth = imgWidth,
            TotalHeight = imgHeight,
            Frames = frames
        };

        string json = JsonSerializer.Serialize(manifest, new JsonSerializerOptions { WriteIndented = true });
        File.WriteAllText(outPath, json);
        return outPath;
    }
}
