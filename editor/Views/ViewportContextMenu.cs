using System.Windows;
using System.Windows.Controls;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class ViewportContextMenu
{
    public static void Show(
        FrameworkElement targetElement,
        MainViewModel viewModel,
        Point mousePosition,
        double viewportWidth,
        double viewportHeight)
    {
        double centerX = (viewportWidth / 2.0) - (viewModel.CameraX * viewModel.CameraZoom);
        double centerY = (viewportHeight / 2.0) + (viewModel.CameraY * viewModel.CameraZoom);
        float worldX = (float)((mousePosition.X - centerX) / viewModel.CameraZoom);
        float worldY = (float)((centerY - mousePosition.Y) / viewModel.CameraZoom);

        var contextMenu = new ContextMenu();
        void AddMenuItem(string headerText, Action clickAction)
        {
            var item = new MenuItem { Header = headerText };
            item.Click += (_, _) => clickAction();
            contextMenu.Items.Add(item);
        }

        AddMenuItem("Create 3D Cube", () => viewModel.SpawnFromDrop("Cube", worldX, worldY));
        AddMenuItem("Create 3D Sphere", () => viewModel.SpawnFromDrop("Sphere", worldX, worldY));
        AddMenuItem("Create 3D Plane", () => viewModel.SpawnFromDrop("Plane", worldX, worldY));
        AddMenuItem("Create 3D Camera", () => viewModel.SpawnFromDrop("Camera", worldX, worldY));
        AddMenuItem("Create Point Light", () => viewModel.SpawnFromDrop("Point Light", worldX, worldY));
        AddMenuItem("Create 2D Sprite", () => viewModel.SpawnFromDrop("Sprite_New", worldX, worldY));
        AddMenuItem("Create Platform", () => viewModel.SpawnFromDrop("Floor_Platform", worldX, worldY));
        AddMenuItem("Create Player", () => viewModel.SpawnFromDrop("Player", worldX, worldY));
        contextMenu.Items.Add(new Separator());
        AddMenuItem("Duplicate (Ctrl+D)", () => viewModel.DuplicateSelectedEntity());
        AddMenuItem("Delete (Del)", () => viewModel.DeleteSelectedEntity());
        AddMenuItem("Focus (F)", () => viewModel.FocusCameraOnSelected());

        contextMenu.PlacementTarget = targetElement;
        contextMenu.IsOpen = true;
    }
}
