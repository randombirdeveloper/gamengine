using System.Numerics;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Views;

public static class CameraPreviewRenderer
{
    public static Entity? FindActiveCamera(Scene scene)
    {
        foreach (var entity in scene.RootEntities)
        {
            if (entity.IsActive && entity.GetComponent<CameraComponent>() is not null)
            {
                return entity;
            }
        }
        return null;
    }

    public static void RenderLiveCameraView(
        Canvas canvas,
        Scene scene,
        Entity cameraEntity,
        double screenWidth,
        double screenHeight)
    {
        canvas.Children.Clear();
        if (screenWidth <= 0 || screenHeight <= 0) return;

        var cameraComponent = cameraEntity.GetComponent<CameraComponent>();
        float fieldOfView = cameraComponent?.FovOrSize ?? 60.0f;
        if (fieldOfView < 1.0f) fieldOfView = 60.0f;

        Vector3 cameraPosition = new(
            cameraEntity.Transform.PositionX,
            cameraEntity.Transform.PositionY,
            cameraEntity.Transform.PositionZ);

        float yawDegrees = cameraEntity.Transform.RotationY;
        float pitchDegrees = cameraEntity.Transform.RotationX;

        canvas.Children.Add(new Rectangle
        {
            Width = screenWidth,
            Height = screenHeight,
            Fill = new SolidColorBrush(Color.FromRgb(15, 23, 42))
        });

        Mesh3DRenderer.Render3DScene(
            canvas,
            scene,
            cameraPosition,
            yawDegrees,
            pitchDegrees,
            fieldOfView,
            screenWidth,
            screenHeight,
            null);
    }

    public static void RenderCameraPipOverlay(
        Canvas canvas,
        Scene scene,
        Entity selectedCameraEntity,
        double viewportWidth,
        double viewportHeight)
    {
        if (selectedCameraEntity.GetComponent<CameraComponent>() is null) return;

        double previewWidth = 240.0;
        double previewHeight = 135.0;
        double marginOffset = 16.0;

        double positionX = viewportWidth - previewWidth - marginOffset;
        double positionY = viewportHeight - previewHeight - marginOffset;
        if (positionX < 0 || positionY < 0) return;

        var borderContainer = new Border
        {
            Width = previewWidth,
            Height = previewHeight,
            Background = new SolidColorBrush(Color.FromRgb(15, 23, 42)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            BorderThickness = new System.Windows.Thickness(1.5),
            CornerRadius = new System.Windows.CornerRadius(4),
            ClipToBounds = true
        };

        var previewCanvas = new Canvas
        {
            Width = previewWidth,
            Height = previewHeight
        };

        RenderLiveCameraView(previewCanvas, scene, selectedCameraEntity, previewWidth, previewHeight);

        var headerBadge = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(200, 15, 23, 42)),
            Padding = new System.Windows.Thickness(6, 2, 6, 2),
            HorizontalAlignment = System.Windows.HorizontalAlignment.Left,
            VerticalAlignment = System.Windows.VerticalAlignment.Top,
            CornerRadius = new System.Windows.CornerRadius(2, 0, 4, 0),
            Child = new TextBlock
            {
                Text = $"Camera Preview ({selectedCameraEntity.Name})",
                FontSize = 9,
                FontWeight = System.Windows.FontWeights.SemiBold,
                Foreground = new SolidColorBrush(Color.FromRgb(56, 189, 248))
            }
        };

        var rootGrid = new Grid();
        rootGrid.Children.Add(previewCanvas);
        rootGrid.Children.Add(headerBadge);
        borderContainer.Child = rootGrid;

        Canvas.SetLeft(borderContainer, positionX);
        Canvas.SetTop(borderContainer, positionY);
        canvas.Children.Add(borderContainer);
    }
}
