using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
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
        HitTestResult hitResult = VisualTreeHelper.HitTest(entitiesCanvas, mousePosition);
        DependencyObject? currentObject = hitResult?.VisualHit;
        while (currentObject != null && currentObject != entitiesCanvas)
        {
            if (currentObject is FrameworkElement element && element.Tag is Entity hitEntity)
            {
                return hitEntity;
            }
            currentObject = VisualTreeHelper.GetParent(currentObject);
        }

        if (viewModel.Is3DMode)
        {
            double w = entitiesCanvas.ActualWidth > 0 ? entitiesCanvas.ActualWidth : 800.0;
            double h = entitiesCanvas.ActualHeight > 0 ? entitiesCanvas.ActualHeight : 600.0;
            Entity? best3D = null; double bestDist = 36.0;
            foreach (var entity in viewModel.ActiveScene.RootEntities)
            {
                if (!GizmoRenderer.GetEntityScreenCenter(viewModel, entity, w, h, out double sx, out double sy)) continue;
                double d = Math.Sqrt(Math.Pow(mousePosition.X - sx, 2) + Math.Pow(mousePosition.Y - sy, 2));
                if (d < bestDist) { bestDist = d; best3D = entity; }
            }
            return best3D;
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
}
