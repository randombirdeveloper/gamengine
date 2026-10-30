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

        foreach (var entity in viewModel.ActiveScene.RootEntities)
        {
            float halfWidth = 24.0f;
            float halfHeight = 20.0f;

            if (entity.GetComponent<ColliderComponent>() is ColliderComponent collider && collider.SizeX > 0 && collider.SizeY > 0)
            {
                halfWidth = Math.Max(halfWidth, collider.SizeX * 0.5f * Math.Abs(entity.Transform.ScaleX));
                halfHeight = Math.Max(halfHeight, collider.SizeY * 0.5f * Math.Abs(entity.Transform.ScaleY));
            }
            else
            {
                bool isPlatform = entity.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase) ||
                                  entity.Name.Contains("Ground", StringComparison.OrdinalIgnoreCase) ||
                                  entity.Name.Contains("Platform", StringComparison.OrdinalIgnoreCase);
                halfWidth = Math.Max(halfWidth, (isPlatform ? 160.0f : 32.0f) * 0.5f * Math.Abs(entity.Transform.ScaleX));
                halfHeight = Math.Max(halfHeight, 32.0f * 0.5f * Math.Abs(entity.Transform.ScaleY));
            }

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
