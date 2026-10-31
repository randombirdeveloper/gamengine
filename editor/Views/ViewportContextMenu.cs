using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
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

        var contextMenu = new ContextMenu
        {
            Background = new SolidColorBrush(Color.FromRgb(30, 30, 34)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(62, 62, 66)),
            BorderThickness = new Thickness(1)
        };

        void AddItem(ItemsControl parent, string headerText, Action clickAction)
        {
            var item = new MenuItem { Header = headerText };
            item.Click += (_, _) =>
            {
                clickAction();
                if (Application.Current?.MainWindow is MainWindow mw)
                {
                    mw.ViewportPanel.Redraw();
                    mw.InspectorPanel.OnEntityChanged();
                }
            };
            parent.Items.Add(item);
        }

        var menu2D = new MenuItem { Header = "Create 2D Gameplay Object" };
        AddItem(menu2D, "Player / Hero", () => viewModel.SpawnFromDrop("Player", worldX, worldY));
        AddItem(menu2D, "Platform / Ground", () => viewModel.SpawnFromDrop("Floor_Platform", worldX, worldY));
        AddItem(menu2D, "Brick Block", () => viewModel.SpawnFromDrop("BrickBlock", worldX, worldY));
        AddItem(menu2D, "Question Block (?)", () => viewModel.SpawnFromDrop("QuestionBlock", worldX, worldY));
        AddItem(menu2D, "Warp Pipe", () => viewModel.SpawnFromDrop("WarpPipe", worldX, worldY));
        AddItem(menu2D, "Goomba Enemy", () => viewModel.SpawnFromDrop("Goomba", worldX, worldY));
        AddItem(menu2D, "Gold Coin", () => viewModel.SpawnFromDrop("Coin", worldX, worldY));
        AddItem(menu2D, "Checkpoint Flag", () => viewModel.SpawnFromDrop("Checkpoint", worldX, worldY));
        contextMenu.Items.Add(menu2D);

        var menu3D = new MenuItem { Header = "Create 3D & FPS Object" };
        AddItem(menu3D, "3D Cube", () => viewModel.SpawnFromDrop("Cube", worldX, worldY));
        AddItem(menu3D, "3D Sphere", () => viewModel.SpawnFromDrop("Sphere", worldX, worldY));
        AddItem(menu3D, "3D Ground Plane", () => viewModel.SpawnFromDrop("Plane", worldX, worldY));
        AddItem(menu3D, "3D Cylinder Pillar", () => viewModel.SpawnFromDrop("Cylinder", worldX, worldY));
        AddItem(menu3D, "FPS Polygon Target", () => viewModel.SpawnFromDrop("PolygonTarget", worldX, worldY));
        AddItem(menu3D, "FPS Enemy Bot", () => viewModel.SpawnFromDrop("FpsEnemyBot", worldX, worldY));
        AddItem(menu3D, "Tactical Helmet Pickup (Kask)", () => viewModel.SpawnFromDrop("TacticalHelmet", worldX, worldY));
        AddItem(menu3D, "Kevlar Armor Pickup (Zırh)", () => viewModel.SpawnFromDrop("KevlarArmor", worldX, worldY));
        AddItem(menu3D, "Ammo Crate Pickup", () => viewModel.SpawnFromDrop("AmmoCrate", worldX, worldY));
        contextMenu.Items.Add(menu3D);

        AddItem(contextMenu, "Create Camera", () => viewModel.SpawnFromDrop("Camera", worldX, worldY));
        AddItem(contextMenu, "Create Point Light", () => viewModel.SpawnFromDrop("Point Light", worldX, worldY));
        contextMenu.Items.Add(new Separator());

        if (viewModel.SelectedEntity is { } sel)
        {
            AddItem(contextMenu, "Rotate +45°", () =>
            {
                sel.Transform.RotationZ = (sel.Transform.RotationZ + 45.0f) % 360.0f;
                if (viewModel.Is3DMode) sel.Transform.RotationY = (sel.Transform.RotationY + 45.0f) % 360.0f;
                Services.HostSyncService.SyncTransform(viewModel.Host, sel);
            });
            AddItem(contextMenu, "Rotate -45°", () =>
            {
                sel.Transform.RotationZ = (sel.Transform.RotationZ - 45.0f) % 360.0f;
                if (viewModel.Is3DMode) sel.Transform.RotationY = (sel.Transform.RotationY - 45.0f) % 360.0f;
                Services.HostSyncService.SyncTransform(viewModel.Host, sel);
            });
            AddItem(contextMenu, "Reset Rotation (0°)", () =>
            {
                sel.Transform.RotationX = 0; sel.Transform.RotationY = 0; sel.Transform.RotationZ = 0;
                Services.HostSyncService.SyncTransform(viewModel.Host, sel);
            });
            AddItem(contextMenu, "Reset Scale (1, 1, 1)", () =>
            {
                sel.Transform.ScaleX = 1; sel.Transform.ScaleY = 1; sel.Transform.ScaleZ = 1;
                Services.HostSyncService.SyncTransform(viewModel.Host, sel);
            });
            AddItem(contextMenu, "Save as Prefab...", () => Services.PrefabService.SaveEntityAsPrefab(sel, System.IO.Path.Combine(viewModel.WorkspaceRoot, "data", "prefabs")));
            AddItem(contextMenu, sel.IsVisible ? "Hide Selected Object" : "Show Selected Object", () => sel.IsVisible = !sel.IsVisible);
            AddItem(contextMenu, sel.IsLocked ? "Unlock Selected Object" : "Lock Selected Object", () => sel.IsLocked = !sel.IsLocked);
            contextMenu.Items.Add(new Separator());
        }

        var menuTemplates = new MenuItem { Header = "Load Starter Template" };
        AddItem(menuTemplates, "3D FPS Shooter & Polygon Simulator", () => viewModel.LoadTemplateFpsShooter());
        AddItem(menuTemplates, "Super Mario World 1-1", () => viewModel.LoadTemplateMarioPlatformer());
        AddItem(menuTemplates, "2D Platformer Deluxe", () => viewModel.LoadTemplatePlatformer());
        AddItem(menuTemplates, "Multi-Room RPG Dungeon", () => viewModel.LoadTemplateDungeon());
        contextMenu.Items.Add(menuTemplates);
        contextMenu.Items.Add(new Separator());

        AddItem(contextMenu, "Duplicate (Ctrl+D)", () => viewModel.DuplicateSelectedEntity());
        AddItem(contextMenu, "Delete (Del)", () => viewModel.DeleteSelectedEntity());
        AddItem(contextMenu, "Focus Selected (F)", () => viewModel.FocusCameraOnSelected());
        AddItem(contextMenu, "Reset Camera (H)", () => viewModel.ResetCamera());

        contextMenu.PlacementTarget = targetElement;
        contextMenu.IsOpen = true;
    }
}
