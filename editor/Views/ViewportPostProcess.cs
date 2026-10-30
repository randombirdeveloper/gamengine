using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class ViewportPostProcess
{
    private static readonly Brush ShadowBrush = new SolidColorBrush(Color.FromArgb(95, 8, 8, 12));

    public static void RenderDynamicShadows(Canvas canvas, MainViewModel vm, double cx, double cy, Entity lightEnt, double lx, double ly, double radius)
    {
        foreach (var ent in vm.ActiveScene.RootEntities)
        {
            if (ent == lightEnt || !ent.IsActive || !ent.IsVisible) continue;
            var col = ent.GetComponent<ColliderComponent>();
            if (col == null && !ent.Name.Contains("Floor") && !ent.Name.Contains("Wall")) continue;

            double ex = cx + ent.Transform.PositionX * vm.CameraZoom;
            double ey = cy - ent.Transform.PositionY * vm.CameraZoom;
            double dx = ex - lx, dy = ey - ly;
            double dist = Math.Sqrt(dx * dx + dy * dy);
            if (dist < 10.0 || dist > radius) continue;

            double ew = Math.Clamp((col?.SizeX ?? 32.0f) * ent.Transform.ScaleX * vm.CameraZoom * 0.5, 12.0, 160.0);
            double eh = Math.Clamp((col?.SizeY ?? 32.0f) * ent.Transform.ScaleY * vm.CameraZoom * 0.5, 12.0, 160.0);

            double castLen = radius * 1.4;
            double dirX = (dx / dist) * castLen, dirY = (dy / dist) * castLen;

            Point p1 = new(ex - ew, ey - eh);
            Point p2 = new(ex + ew, ey - eh);
            Point p3 = new(ex + ew + dirX, ey - eh + dirY);
            Point p4 = new(ex - ew + dirX, ey - eh + dirY);

            var poly = new Polygon
            {
                Points = [p1, p2, p3, p4],
                Fill = ShadowBrush,
                IsHitTestVisible = false
            };
            canvas.Children.Add(poly);
        }
    }

    public static void RenderVignette(Canvas canvas, double width, double height)
    {
        var vignette = new Rectangle
        {
            Width = width,
            Height = height,
            IsHitTestVisible = false,
            Fill = new RadialGradientBrush
            {
                Center = new Point(0.5, 0.5),
                GradientOrigin = new Point(0.5, 0.5),
                RadiusX = 0.75,
                RadiusY = 0.75,
                GradientStops =
                {
                    new GradientStop(Color.FromArgb(0, 0, 0, 0), 0.5),
                    new GradientStop(Color.FromArgb(140, 5, 5, 8), 1.0)
                }
            }
        };
        Canvas.SetLeft(vignette, 0);
        Canvas.SetTop(vignette, 0);
        canvas.Children.Add(vignette);
    }
}
