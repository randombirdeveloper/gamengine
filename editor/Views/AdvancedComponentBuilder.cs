using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Views;

public static class AdvancedComponentBuilder
{
    public static bool TryBuildAdvanced(StackPanel panel, Component comp, Entity parent)
    {
        if (comp is AnimationComponent anim)
        {
            panel.Children.Add(CreateRow("Clip", anim.ClipName, v => anim.ClipName = v));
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
                MessageBox.Show($"Found A* Path with {path.Count} waypoints from ({sx},{sy}) to ({gx},{gy})!", "Pathfinding", MessageBoxButton.OK, MessageBoxImage.Information);
            };
            panel.Children.Add(btnPath);
            return true;
        }

        return false;
    }

    private static Grid CreateRow(string label, string initial, Action<string> setter)
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        grid.Children.Add(new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)), VerticalAlignment = VerticalAlignment.Center, FontSize = 10 });
        var tb = new TextBox { Text = initial, Background = new SolidColorBrush(Color.FromRgb(22, 22, 22)), Foreground = Brushes.White, BorderBrush = new SolidColorBrush(Color.FromRgb(56, 56, 56)), FontSize = 10 };
        tb.LostFocus += (_, _) => setter(tb.Text);
        Grid.SetColumn(tb, 1);
        grid.Children.Add(tb);
        return grid;
    }

    private static Grid CreateFloatRow(string label, float initial, Action<float> setter) =>
        CreateRow(label, initial.ToString("F2"), s => { if (float.TryParse(s, out float v)) setter(v); });

    private static Grid CreateBoolRow(string label, bool initial, Action<bool> setter)
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        grid.Children.Add(new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)), VerticalAlignment = VerticalAlignment.Center, FontSize = 10 });
        var cb = new CheckBox { IsChecked = initial, VerticalAlignment = VerticalAlignment.Center };
        cb.Checked += (_, _) => setter(true);
        cb.Unchecked += (_, _) => setter(false);
        Grid.SetColumn(cb, 1);
        grid.Children.Add(cb);
        return grid;
    }
}
