using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Views;

public static class AdvancedComponentBuilder
{
    private static Action? s_onModified;

    public static bool TryBuildAdvanced(StackPanel panel, Component comp, Entity parent, Action? onModified = null)
    {
        s_onModified = onModified;
        if (comp is AnimationComponent anim)
        {
            panel.Children.Add(CreateRow("Clip", anim.ClipName, v => anim.ClipName = v));
            panel.Children.Add(CreateFloatRow("Duration", anim.Duration, v => anim.Duration = Math.Max(0.1f, v)));
            panel.Children.Add(CreateFloatRow("Speed", anim.PlaybackSpeed, v => anim.PlaybackSpeed = v));
            panel.Children.Add(CreateBoolRow("Loop", anim.Loop, v => anim.Loop = v));
            return true;
        }

        if (comp is ParticleComponent part)
        {
            panel.Children.Add(CreateFloatRow("Rate", part.EmissionRate, v => part.EmissionRate = v));
            panel.Children.Add(CreateFloatRow("Speed", part.InitialSpeed, v => part.InitialSpeed = v));
            panel.Children.Add(CreateFloatRow("Lifetime", part.Lifetime, v => part.Lifetime = v));
            panel.Children.Add(CreateFloatRow("Gravity", part.GravityModifier, v => part.GravityModifier = v));
            panel.Children.Add(CreateRow("Color Start", part.StartColorHex, v => part.StartColorHex = v));
            panel.Children.Add(CreateRow("Color End", part.EndColorHex, v => part.EndColorHex = v));
            panel.Children.Add(CreateBoolRow("Emitting", part.IsEmitting, v => part.IsEmitting = v));
            return true;
        }

        if (comp is MaterialComponent mat)
        {
            panel.Children.Add(CreateRow("Albedo", mat.AlbedoColorHex, v => mat.AlbedoColorHex = v));
            panel.Children.Add(CreateFloatRow("Metallic", mat.Metallic, v => mat.Metallic = v));
            panel.Children.Add(CreateFloatRow("Roughness", mat.Roughness, v => mat.Roughness = v));
            panel.Children.Add(CreateRow("Emissive", mat.EmissiveColorHex, v => mat.EmissiveColorHex = v));
            panel.Children.Add(CreateFloatRow("Emission Int", mat.EmissiveIntensity, v => mat.EmissiveIntensity = v));
            return true;
        }

        if (comp is NavGridComponent nav)
        {
            panel.Children.Add(CreateFloatRow("Cell Size", nav.CellSize, v => nav.CellSize = v));
            panel.Children.Add(CreateFloatRow("Target X", nav.TargetX, v => nav.TargetX = v));
            panel.Children.Add(CreateFloatRow("Target Y", nav.TargetY, v => nav.TargetY = v));

            var btnPath = new Button
            {
                Content = "▶ Solve A* Path",
                Background = new SolidColorBrush(Color.FromRgb(30, 50, 40)),
                Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(16, 185, 129)),
                Padding = new Thickness(6, 2, 6, 2),
                Margin = new Thickness(0, 4, 0, 4),
                FontSize = 10
            };
            btnPath.Click += (_, _) =>
            {
                int sx = (int)(parent.Transform.PositionX / nav.CellSize);
                int sy = (int)(parent.Transform.PositionY / nav.CellSize);
                int gx = (int)(nav.TargetX / nav.CellSize);
                int gy = (int)(nav.TargetY / nav.CellSize);
                var path = PathfindingService.FindPath(nav, sx, sy, gx, gy);
                StudioDialog.ShowInfo(null, "Pathfinding", $"Found A* Path with {path.Count} waypoints from ({sx},{sy}) to ({gx},{gy})!");
            };
            panel.Children.Add(btnPath);
            return true;
        }

        if (comp is TilemapComponent tm)
        {
            panel.Children.Add(CreateRow("Atlas", tm.TileAtlasPath, v => tm.TileAtlasPath = v));
            panel.Children.Add(CreateFloatRow("Grid W", tm.GridWidth, v => tm.GridWidth = (int)v));
            panel.Children.Add(CreateFloatRow("Grid H", tm.GridHeight, v => tm.GridHeight = (int)v));
            panel.Children.Add(CreateFloatRow("Tile Size", tm.TileSize, v => tm.TileSize = Math.Max(4, (int)v)));
            var btnCol = new Button
            {
                Content = "▶ Generate Merged Colliders",
                Background = new SolidColorBrush(Color.FromRgb(30, 50, 40)),
                Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(16, 185, 129)),
                Padding = new Thickness(6, 2, 6, 2), Margin = new Thickness(0, 4, 0, 4), FontSize = 10
            };
            btnCol.Click += (_, _) =>
            {
                if (Application.Current?.MainWindow is MainWindow mw)
                {
                    int n = Services.TilemapColliderService.GenerateColliders(mw.ViewModel.ActiveScene);
                    mw.HierarchyPanel.RefreshTree(); mw.ViewportPanel.Redraw();
                    StudioDialog.ShowInfo(mw, "Tilemap Collider", $"Generated {n} merged Box2D collider(s) from Tilemap cells.");
                }
            };
            panel.Children.Add(btnCol);
            return true;
        }

        if (comp is CameraFollowComponent cf)
        {
            panel.Children.Add(CreateRow("Target Entity", cf.TargetEntityName, v => cf.TargetEntityName = v));
            panel.Children.Add(CreateFloatRow("Smooth Speed", cf.SmoothSpeed, v => cf.SmoothSpeed = v));
            panel.Children.Add(CreateFloatRow("Offset X", cf.OffsetX, v => cf.OffsetX = v));
            panel.Children.Add(CreateFloatRow("Offset Y", cf.OffsetY, v => cf.OffsetY = v));
            return true;
        }

        if (comp is Mesh3DComponent mesh3d)
        {
            panel.Children.Add(CreateRow("Mesh Path", mesh3d.MeshPath, v => mesh3d.MeshPath = v));
            panel.Children.Add(CreateRow("Primitive", mesh3d.PrimitiveType, v => mesh3d.PrimitiveType = v));
            panel.Children.Add(CreateRow("Tint Hex", mesh3d.TintColorHex, v => mesh3d.TintColorHex = v));
            panel.Children.Add(CreateBoolRow("Wireframe", mesh3d.IsWireframe, v => mesh3d.IsWireframe = v));
            panel.Children.Add(CreateBoolRow("Cast Shadow", mesh3d.CastShadows, v => mesh3d.CastShadows = v));
            return true;
        }

        if (comp is Material3DComponent mat3d)
        {
            panel.Children.Add(CreateRow("Albedo", mat3d.AlbedoColorHex, v => mat3d.AlbedoColorHex = v));
            panel.Children.Add(CreateFloatRow("Roughness", mat3d.Roughness, v => mat3d.Roughness = v));
            panel.Children.Add(CreateFloatRow("Metallic", mat3d.Metallic, v => mat3d.Metallic = v));
            return true;
        }

        if (comp is InverseKinematicsComponent ik)
        {
            panel.Children.Add(CreateRow("Solver", ik.SolverType, v => ik.SolverType = v));
            panel.Children.Add(CreateRow("Target", ik.TargetEntityName, v => ik.TargetEntityName = v));
            panel.Children.Add(CreateFloatRow("Target X", ik.TargetPositionX, v => ik.TargetPositionX = v));
            panel.Children.Add(CreateFloatRow("Target Y", ik.TargetPositionY, v => ik.TargetPositionY = v));
            panel.Children.Add(CreateFloatRow("Target Z", ik.TargetPositionZ, v => ik.TargetPositionZ = v));
            panel.Children.Add(CreateFloatRow("Weight", ik.Weight, v => ik.Weight = Math.Clamp(v, 0.0f, 1.0f)));
            var btnSolve = new Button
            {
                Content = "▶ Solve Two-Bone IK",
                Background = new SolidColorBrush(Color.FromRgb(30, 50, 40)),
                Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(16, 185, 129)),
                Padding = new Thickness(6, 2, 6, 2),
                Margin = new Thickness(0, 4, 0, 4),
                FontSize = 10
            };
            btnSolve.Click += (_, _) =>
            {
                var root = new System.Numerics.Vector3(parent.Transform.PositionX, parent.Transform.PositionY, parent.Transform.PositionZ);
                var mid = root + new System.Numerics.Vector3(0.0f, 1.0f, 0.0f);
                var end = root + new System.Numerics.Vector3(0.0f, 2.0f, 0.0f);
                var target = new System.Numerics.Vector3(ik.TargetPositionX, ik.TargetPositionY, ik.TargetPositionZ);
                var pole = new System.Numerics.Vector3(ik.PoleVectorX, ik.PoleVectorY, ik.PoleVectorZ);
                if (Services.InverseKinematicsSolver.SolveTwoBoneIk(root, mid, end, target, pole, 1.0f, 1.0f, out var solvedMid, out var solvedEnd))
                {
                    parent.Transform.PositionX = solvedEnd.X;
                    parent.Transform.PositionY = solvedEnd.Y;
                    parent.Transform.PositionZ = solvedEnd.Z;
                    if (Application.Current?.MainWindow is MainWindow mw) mw.ViewportPanel.Redraw();
                    StudioDialog.ShowInfo(null, "IK Solver", $"Solved Two-Bone IK -> Mid: ({solvedMid.X:F2}, {solvedMid.Y:F2}, {solvedMid.Z:F2}), End: ({solvedEnd.X:F2}, {solvedEnd.Y:F2}, {solvedEnd.Z:F2})");
                }
            };
            panel.Children.Add(btnSolve);
            return true;
        }

        return false;
    }

    private static Grid CreateRow(string label, string initial, Action<string> setter)
    {
        Action? cb = s_onModified;
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        grid.Children.Add(new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)), VerticalAlignment = VerticalAlignment.Center, FontSize = 10 });
        var tb = new TextBox { Text = initial, Background = new SolidColorBrush(Color.FromRgb(22, 22, 22)), Foreground = Brushes.White, BorderBrush = new SolidColorBrush(Color.FromRgb(56, 56, 56)), FontSize = 10 };
        tb.TextChanged += (_, _) => { setter(tb.Text); cb?.Invoke(); };
        tb.LostFocus += (_, _) => { setter(tb.Text); cb?.Invoke(); };
        tb.KeyDown += (_, e) => { if (e.Key == System.Windows.Input.Key.Enter) { setter(tb.Text); cb?.Invoke(); System.Windows.Input.Keyboard.ClearFocus(); } };
        Grid.SetColumn(tb, 1);
        grid.Children.Add(tb);
        return grid;
    }

    private static Grid CreateFloatRow(string label, float initial, Action<float> setter) =>
        CreateRow(label, initial.ToString("0.##", System.Globalization.CultureInfo.InvariantCulture), s => { if (InspectorView.TryParseFloatInvariant(s, out float v)) setter(v); });

    private static Grid CreateBoolRow(string label, bool initial, Action<bool> setter)
    {
        Action? cbMod = s_onModified;
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        grid.Children.Add(new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)), VerticalAlignment = VerticalAlignment.Center, FontSize = 10 });
        var cb = new CheckBox { IsChecked = initial, VerticalAlignment = VerticalAlignment.Center };
        cb.Checked += (_, _) => { setter(true); cbMod?.Invoke(); };
        cb.Unchecked += (_, _) => { setter(false); cbMod?.Invoke(); };
        Grid.SetColumn(cb, 1);
        grid.Children.Add(cb);
        return grid;
    }
}
