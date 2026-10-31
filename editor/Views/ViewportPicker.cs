using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class ViewportPicker
{
    public static Entity? FindEntityAt(
        Canvas entitiesCanvas,
        MainViewModel viewModel,
        Point mousePosition,
        float worldX,
        float worldY)
    {
        if (viewModel.Is3DMode)
        {
            double w = entitiesCanvas.ActualWidth > 0 ? entitiesCanvas.ActualWidth : 800.0;
            double h = entitiesCanvas.ActualHeight > 0 ? entitiesCanvas.ActualHeight : 600.0;
            Entity? bestCenter = null;
            double bestDist = 36.0;
            foreach (var entity in viewModel.ActiveScene.RootEntities)
            {
                if (!GizmoRenderer.GetEntityScreenCenter(viewModel, entity, w, h, out double sx, out double sy)) continue;
                double d = Math.Sqrt(Math.Pow(mousePosition.X - sx, 2) + Math.Pow(mousePosition.Y - sy, 2));
                if (d < bestDist) { bestDist = d; bestCenter = entity; }
            }
            if (bestCenter != null && bestCenter.GetComponent<Mesh3DComponent>()?.PrimitiveType != "Plane")
                return bestCenter;

            for (int i = entitiesCanvas.Children.Count - 1; i >= 0; i--)
            {
                if (entitiesCanvas.Children[i] is Polygon { Tag: Entity hitEnt } poly && poly.Points.Count == 3)
                {
                    if (hitEnt.GetComponent<Mesh3DComponent>()?.PrimitiveType == "Plane") continue;
                    if (IsPointInTriangle(mousePosition, poly.Points[0], poly.Points[1], poly.Points[2]))
                        return hitEnt;
                }
            }
            return bestCenter;
        }

        HitTestResult hitResult = VisualTreeHelper.HitTest(entitiesCanvas, mousePosition);
        DependencyObject? currentObject = hitResult?.VisualHit;
        while (currentObject != null && currentObject != entitiesCanvas)
        {
            if (currentObject is FrameworkElement element && element.Tag is Entity hitEntity)
                return hitEntity;
            currentObject = VisualTreeHelper.GetParent(currentObject);
        }

        foreach (var entity in viewModel.ActiveScene.RootEntities)
        {
            var (halfWidth, halfHeight) = Services.GameSimulationRunner.GetEntityHalfExtents(entity);
            halfWidth = Math.Max(20.0f, halfWidth);
            halfHeight = Math.Max(16.0f, halfHeight);

            if (worldX >= entity.Transform.PositionX - halfWidth &&
                worldX <= entity.Transform.PositionX + halfWidth &&
                worldY >= entity.Transform.PositionY - halfHeight &&
                worldY <= entity.Transform.PositionY + halfHeight)
            {
                return entity;
            }
        }

        return null;
    }

    private static bool IsPointInTriangle(Point p, Point a, Point b, Point c)
    {
        double d1 = Sign(p, a, b), d2 = Sign(p, b, c), d3 = Sign(p, c, a);
        bool hasNeg = (d1 < 0) || (d2 < 0) || (d3 < 0);
        bool hasPos = (d1 > 0) || (d2 > 0) || (d3 > 0);
        return !(hasNeg && hasPos);
    }

    private static double Sign(Point p1, Point p2, Point p3) =>
        (p1.X - p3.X) * (p2.Y - p3.Y) - (p2.X - p3.X) * (p1.Y - p3.Y);
}
