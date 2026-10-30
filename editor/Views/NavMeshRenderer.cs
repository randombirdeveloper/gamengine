using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class NavMeshRenderer
{
    public static void DrawNavMesh(Canvas canvas, MainViewModel vm, double width, double height)
    {
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;

        foreach (var ent in vm.ActiveScene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible) continue;
            var nav = ent.GetComponent<NavGridComponent>();
            if (nav == null) continue;

            int sx = (int)(ent.Transform.PositionX / nav.CellSize);
            int sy = (int)(ent.Transform.PositionY / nav.CellSize);
            int gx = (int)(nav.TargetX / nav.CellSize);
            int gy = (int)(nav.TargetY / nav.CellSize);

            var path = PathfindingService.FindPath(nav, sx, sy, gx, gy);
            if (path.Count < 2) continue;

            var polyline = new Polyline
            {
                Stroke = new SolidColorBrush(Color.FromRgb(16, 185, 129)),
                StrokeThickness = 2.0,
                StrokeDashArray = [4, 2],
                IsHitTestVisible = false
            };

            foreach (var pt in path)
            {
                double px = cx + (pt.X * nav.CellSize) * vm.CameraZoom;
                double py = cy - (pt.Y * nav.CellSize) * vm.CameraZoom;
                polyline.Points.Add(new Point(px, py));

                var nodeDot = new Ellipse
                {
                    Width = 6,
                    Height = 6,
                    Fill = new SolidColorBrush(Color.FromRgb(52, 211, 153)),
                    IsHitTestVisible = false
                };
                Canvas.SetLeft(nodeDot, px - 3);
                Canvas.SetTop(nodeDot, py - 3);
                canvas.Children.Add(nodeDot);
            }

            canvas.Children.Add(polyline);
        }
    }
}
