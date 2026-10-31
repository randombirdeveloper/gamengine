using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class GizmoRenderer
{
    private static readonly Brush RedBrush = new SolidColorBrush(Color.FromRgb(239, 68, 68));
    private static readonly Brush GreenBrush = new SolidColorBrush(Color.FromRgb(16, 185, 129));
    private static readonly Brush BlueBrush = new SolidColorBrush(Color.FromRgb(59, 130, 246));
    private static readonly Brush YellowBrush = new SolidColorBrush(Color.FromRgb(245, 158, 11));
    private static readonly Brush CyanBrush = new SolidColorBrush(Color.FromRgb(56, 189, 248));
    private static readonly Brush WhiteBrush = Brushes.White;

    public static bool GetEntityScreenCenter(MainViewModel vm, Entity ent, double width, double height, out double ex, out double ey)
    {
        if (vm.Is3DMode)
        {
            float camDist = 10.0f / Math.Clamp(vm.CameraZoom, 0.25f, 4.0f);
            var camPos = new System.Numerics.Vector3(vm.CameraX, vm.CameraY + 2.0f, -camDist);
            var vp = Mesh3DRenderer.ComputeViewMatrix(camPos, vm.CameraYaw, vm.CameraPitch)
                * Mesh3DRenderer.ComputeProjectionMatrix(60.0f, (float)(width / Math.Max(1.0, height)), 0.1f, 1000.0f);
            var worldPos = new System.Numerics.Vector3(ent.Transform.PositionX, ent.Transform.PositionY, ent.Transform.PositionZ);
            if (Mesh3DRenderer.ProjectToScreen(worldPos, vp, width, height, out Point pt, out _))
            {
                ex = pt.X; ey = pt.Y; return true;
            }
            ex = width / 2.0; ey = height / 2.0; return false;
        }
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;
        ex = cx + ent.Transform.PositionX * vm.CameraZoom;
        ey = cy - ent.Transform.PositionY * vm.CameraZoom;
        return true;
    }

    public static void RenderGizmo(Canvas canvas, MainViewModel vm, double width, double height)
    {
        canvas.Children.Clear();
        if (vm.SelectedEntity == null) return;

        var ent = vm.SelectedEntity;
        if (!GetEntityScreenCenter(vm, ent, width, height, out double ex, out double ey)) return;

        string tool = vm.ActiveTool;
        float dispRot = vm.Is3DMode ? ent.Transform.RotationY : ent.Transform.RotationZ;
        float angle = vm.IsLocalCoordSpace ? dispRot : 0.0f;
        if (tool == "Rotate")
        {
            DrawRotateGizmo(canvas, ex, ey, dispRot);
        }
        else if (tool == "Scale")
        {
            DrawScaleGizmo(canvas, ex, ey, dispRot);
        }
        else
        {
            DrawMoveGizmo(canvas, ex, ey, angle);
        }
    }

    private static void DrawMoveGizmo(Canvas canvas, double ex, double ey, float angleDeg)
    {
        double len = 48.0;
        double rx = -angleDeg * (Math.PI / 180.0);
        double ry = (-angleDeg - 90.0) * (Math.PI / 180.0);
        double xEnd = ex + Math.Cos(rx) * len, yEndX = ey + Math.Sin(rx) * len;
        double xEndY = ex + Math.Cos(ry) * len, yEnd = ey + Math.Sin(ry) * len;

        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = xEnd, Y2 = yEndX, Stroke = RedBrush, StrokeThickness = 2.5, IsHitTestVisible = false });
        var arrowX = new Polygon
        {
            Points = new PointCollection
            {
                new(xEnd - Math.Sin(rx) * 5, yEndX + Math.Cos(rx) * 5),
                new(xEnd + Math.Cos(rx) * 10, yEndX + Math.Sin(rx) * 10),
                new(xEnd + Math.Sin(rx) * 5, yEndX - Math.Cos(rx) * 5)
            },
            Fill = RedBrush, IsHitTestVisible = false
        };
        canvas.Children.Add(arrowX);

        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = xEndY, Y2 = yEnd, Stroke = GreenBrush, StrokeThickness = 2.5, IsHitTestVisible = false });
        var arrowY = new Polygon
        {
            Points = new PointCollection
            {
                new(xEndY - Math.Sin(ry) * 5, yEnd + Math.Cos(ry) * 5),
                new(xEndY + Math.Cos(ry) * 10, yEnd + Math.Sin(ry) * 10),
                new(xEndY + Math.Sin(ry) * 5, yEnd - Math.Cos(ry) * 5)
            },
            Fill = GreenBrush, IsHitTestVisible = false
        };
        canvas.Children.Add(arrowY);

        var quad = new Rectangle
        {
            Width = 14, Height = 14,
            Fill = new SolidColorBrush(Color.FromArgb(80, 56, 189, 248)),
            Stroke = CyanBrush, StrokeThickness = 1, IsHitTestVisible = false
        };
        Canvas.SetLeft(quad, ex + 6);
        Canvas.SetTop(quad, ey - 20);
        canvas.Children.Add(quad);

        var center = new Ellipse { Width = 8, Height = 8, Fill = WhiteBrush, Stroke = BlueBrush, StrokeThickness = 2, IsHitTestVisible = false };
        Canvas.SetLeft(center, ex - 4);
        Canvas.SetTop(center, ey - 4);
        canvas.Children.Add(center);
    }

    private static void DrawRotateGizmo(Canvas canvas, double ex, double ey, float angleDeg)
    {
        double radius = 46.0;

        var outerRing = new Ellipse
        {
            Width = radius * 2.0, Height = radius * 2.0,
            Stroke = CyanBrush, StrokeThickness = 2.2,
            Fill = new SolidColorBrush(Color.FromArgb(24, 56, 189, 248)),
            IsHitTestVisible = false
        };
        Canvas.SetLeft(outerRing, ex - radius);
        Canvas.SetTop(outerRing, ey - radius);
        canvas.Children.Add(outerRing);

        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = ex + radius, Y2 = ey, Stroke = new SolidColorBrush(Color.FromArgb(90, 255, 255, 255)), StrokeThickness = 1.2, StrokeDashArray = new DoubleCollection { 2, 2 }, IsHitTestVisible = false });

        double rad = -angleDeg * (Math.PI / 180.0);
        double hx = ex + Math.Cos(rad) * radius;
        double hy = ey + Math.Sin(rad) * radius;

        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = hx, Y2 = hy, Stroke = YellowBrush, StrokeThickness = 2.5, IsHitTestVisible = false });

        var handle = new Ellipse { Width = 12, Height = 12, Fill = YellowBrush, Stroke = WhiteBrush, StrokeThickness = 1.5, IsHitTestVisible = false };
        Canvas.SetLeft(handle, hx - 6);
        Canvas.SetTop(handle, hy - 6);
        canvas.Children.Add(handle);

        var badge = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(225, 20, 20, 24)),
            BorderBrush = YellowBrush, BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(3), Padding = new Thickness(6, 2, 6, 2),
            Child = new TextBlock { Text = $"⟳ {angleDeg:F1}°", Foreground = YellowBrush, FontSize = 10, FontWeight = FontWeights.Bold },
            IsHitTestVisible = false
        };
        Canvas.SetLeft(badge, ex + radius + 6);
        Canvas.SetTop(badge, ey - 10);
        canvas.Children.Add(badge);
    }

    private static void DrawScaleGizmo(Canvas canvas, double ex, double ey, float angleDeg)
    {
        double len = 48.0;
        double rx = -angleDeg * (Math.PI / 180.0);
        double ry = (-angleDeg - 90.0) * (Math.PI / 180.0);
        double xEnd = ex + Math.Cos(rx) * len, yEndX = ey + Math.Sin(rx) * len;
        double xEndY = ex + Math.Cos(ry) * len, yEnd = ey + Math.Sin(ry) * len;

        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = xEnd, Y2 = yEndX, Stroke = RedBrush, StrokeThickness = 2.5, IsHitTestVisible = false });
        var boxX = new Rectangle { Width = 9, Height = 9, Fill = RedBrush, Stroke = WhiteBrush, StrokeThickness = 1, IsHitTestVisible = false };
        Canvas.SetLeft(boxX, xEnd - 4.5);
        Canvas.SetTop(boxX, yEndX - 4.5);
        canvas.Children.Add(boxX);

        canvas.Children.Add(new Line { X1 = ex, Y1 = ey, X2 = xEndY, Y2 = yEnd, Stroke = GreenBrush, StrokeThickness = 2.5, IsHitTestVisible = false });
        var boxY = new Rectangle { Width = 9, Height = 9, Fill = GreenBrush, Stroke = WhiteBrush, StrokeThickness = 1, IsHitTestVisible = false };
        Canvas.SetLeft(boxY, xEndY - 4.5);
        Canvas.SetTop(boxY, yEnd - 4.5);
        canvas.Children.Add(boxY);

        var centerBox = new Rectangle { Width = 10, Height = 10, Fill = YellowBrush, Stroke = WhiteBrush, StrokeThickness = 1.5, IsHitTestVisible = false };
        Canvas.SetLeft(centerBox, ex - 5);
        Canvas.SetTop(centerBox, ey - 5);
        canvas.Children.Add(centerBox);
    }

    public static void DrawLasso(Canvas canvas, Point p1, Point p2)
    {
        double x = Math.Min(p1.X, p2.X);
        double y = Math.Min(p1.Y, p2.Y);
        double w = Math.Abs(p2.X - p1.X);
        double h = Math.Abs(p2.Y - p1.Y);

        if (w < 2 || h < 2) return;

        var rect = new Rectangle
        {
            Width = w,
            Height = h,
            Fill = new SolidColorBrush(Color.FromArgb(40, 33, 150, 243)),
            Stroke = new SolidColorBrush(Color.FromRgb(33, 150, 243)),
            StrokeThickness = 1.0,
            StrokeDashArray = new DoubleCollection { 3, 2 },
            IsHitTestVisible = false
        };
        Canvas.SetLeft(rect, x);
        Canvas.SetTop(rect, y);
        canvas.Children.Add(rect);
    }
}
