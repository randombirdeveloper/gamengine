using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class TilemapRenderer
{
    private static readonly Dictionary<int, (Color Color, string Label)> TileColors = new()
    {
        { 1, (Color.FromRgb(34, 197, 94), "F") },
        { 2, (Color.FromRgb(100, 116, 139), "W") },
        { 3, (Color.FromRgb(2, 132, 199), "~") },
        { 4, (Color.FromRgb(234, 88, 12), "!") },
        { 5, (Color.FromRgb(217, 119, 6), "=") },
        { 6, (Color.FromRgb(220, 38, 38), "X") },
        { 7, (Color.FromRgb(234, 179, 8), "$") }
    };

    public static void DrawTilemaps(Canvas canvas, MainViewModel vm, double width, double height)
    {
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;
        double tileSize = 32.0 * vm.CameraZoom;

        foreach (var ent in vm.ActiveScene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible) continue;
            var tilemap = ent.GetComponent<TilemapComponent>();
            if (tilemap == null) continue;

            double rootX = cx + ent.Transform.PositionX * vm.CameraZoom;
            double rootY = cy - ent.Transform.PositionY * vm.CameraZoom;

            foreach (var (key, tileId) in tilemap.Tiles)
            {
                var (tx, ty) = TilemapComponent.UnpackCoord(key);

                double cellLeft = rootX + tx * tileSize;
                double cellTop = rootY - (ty + 1) * tileSize;

                if (!TileColors.TryGetValue(tileId, out var info))
                {
                    info = (Color.FromRgb(80, 80, 80), "?");
                }

                var rect = new Rectangle
                {
                    Width = tileSize,
                    Height = tileSize,
                    Fill = new SolidColorBrush(info.Color),
                    Stroke = new SolidColorBrush(Color.FromArgb(60, 0, 0, 0)),
                    StrokeThickness = 1,
                    IsHitTestVisible = false
                };
                Canvas.SetLeft(rect, cellLeft);
                Canvas.SetTop(rect, cellTop);
                canvas.Children.Add(rect);
            }
        }
    }
}
