using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Views;

public static class ComponentEditorBuilder
{
    public static FrameworkElement BuildEditor(Component comp, Entity parent)
    {
        var panel = new StackPanel { Margin = new Thickness(6) };

        if (AdvancedComponentBuilder.TryBuildAdvanced(panel, comp, parent))
        {
        }
        else if (comp is SpriteRendererComponent sprite)
        {
            panel.Children.Add(CreateTextRow("Texture", sprite.TexturePath, v => sprite.TexturePath = v, "📁"));
            panel.Children.Add(CreateTextRow("Color", sprite.ColorHex, v => sprite.ColorHex = v, "🎨"));
            panel.Children.Add(CreateIntRow("Order", sprite.SortingOrder, v => sprite.SortingOrder = v));
        }
        else if (comp is ColliderComponent col)
        {
            panel.Children.Add(CreateComboRow("Shape", col.ShapeType, ["Box2D", "Circle2D", "Capsule2D"], v => col.ShapeType = v));
            panel.Children.Add(CreateFloatRow("Size X", col.SizeX, v => col.SizeX = v));
            panel.Children.Add(CreateFloatRow("Size Y", col.SizeY, v => col.SizeY = v));
            panel.Children.Add(CreateBoolRow("Is Trigger", col.IsTrigger, v => col.IsTrigger = v));
        }
        else if (comp is RigidbodyComponent rb)
        {
            panel.Children.Add(CreateComboRow("Body Type", rb.BodyType, ["Dynamic", "Static", "Kinematic"], v => rb.BodyType = v));
            panel.Children.Add(CreateFloatRow("Mass", rb.Mass, v => rb.Mass = v));
            panel.Children.Add(CreateFloatRow("Gravity Scale", rb.GravityScale, v => rb.GravityScale = v));
        }
        else if (comp is LightComponent light)
        {
            panel.Children.Add(CreateComboRow("Type", light.LightType, ["Point", "Directional", "Spot"], v => light.LightType = v));
            panel.Children.Add(CreateTextRow("Color", light.ColorHex, v => light.ColorHex = v, "🎨"));
            panel.Children.Add(CreateFloatRow("Intensity", light.Intensity, v => light.Intensity = v));
            panel.Children.Add(CreateFloatRow("Range", light.Range, v => light.Range = v));
        }
        else if (comp is CameraComponent cam)
        {
            panel.Children.Add(CreateComboRow("Projection", cam.Projection, ["Orthographic", "Perspective"], v => cam.Projection = v));
            panel.Children.Add(CreateFloatRow("Size / FOV", cam.FovOrSize, v => cam.FovOrSize = v));
            panel.Children.Add(CreateFloatRow("Near Clip", cam.NearPlane, v => cam.NearPlane = v));
            panel.Children.Add(CreateFloatRow("Far Clip", cam.FarPlane, v => cam.FarPlane = v));
        }
        else if (comp is AudioSourceComponent audio)
        {
            panel.Children.Add(CreateTextRow("Clip", audio.ClipPath, v => audio.ClipPath = v, "🎵"));
            panel.Children.Add(CreateFloatRow("Volume", audio.Volume, v => audio.Volume = v));
            panel.Children.Add(CreateBoolRow("Loop", audio.Loop, v => audio.Loop = v));
            panel.Children.Add(CreateBoolRow("Play On Awake", audio.PlayOnAwake, v => audio.PlayOnAwake = v));

            var audioBtns = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 4, 0, 4) };
            var btnPlay = new Button
            {
                Content = "▶ Test Play",
                Padding = new Thickness(8, 2, 8, 2),
                Margin = new Thickness(0, 0, 4, 0),
                Background = new SolidColorBrush(Color.FromRgb(30, 60, 40)),
                Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(16, 185, 129)),
                FontSize = 10
            };
            btnPlay.Click += (_, _) => GameEngine.Editor.Services.AudioPlayerService.Instance.Play(audio.ClipPath);

            var btnStop = new Button
            {
                Content = "⏹ Stop",
                Padding = new Thickness(8, 2, 8, 2),
                Background = new SolidColorBrush(Color.FromRgb(40, 40, 40)),
                Foreground = new SolidColorBrush(Color.FromRgb(200, 200, 200)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(70, 70, 70)),
                FontSize = 10
            };
            btnStop.Click += (_, _) => GameEngine.Editor.Services.AudioPlayerService.Instance.Stop();

            audioBtns.Children.Add(btnPlay);
            audioBtns.Children.Add(btnStop);
            panel.Children.Add(audioBtns);
        }
        else if (comp is TilemapComponent tilemap)
        {
            panel.Children.Add(CreateIntRow("Tile Count", tilemap.TileCount, _ => { }));
            var clearBtn = new Button
            {
                Content = "Clear All Tiles",
                Padding = new Thickness(6, 2, 6, 2),
                Margin = new Thickness(0, 4, 0, 4),
                FontSize = 10,
                Background = new SolidColorBrush(Color.FromRgb(40, 40, 45)),
                Foreground = new SolidColorBrush(Color.FromRgb(220, 220, 220)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(65, 65, 75))
            };
            clearBtn.Click += (_, _) => tilemap.ClearAllTiles();
            panel.Children.Add(clearBtn);
        }
        else if (comp is ScriptComponent script)
        {
            panel.Children.Add(CreateTextRow("Script", script.ScriptFile, v => script.ScriptFile = v, "📜"));
        }

        var removeBtn = new Button
        {
            Content = "✕ Remove Component",
            Background = new SolidColorBrush(Color.FromRgb(40, 25, 25)),
            Foreground = new SolidColorBrush(Color.FromRgb(248, 113, 113)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(80, 30, 30)),
            Padding = new Thickness(6, 3, 6, 3),
            Margin = new Thickness(0, 8, 0, 2)
        };
        removeBtn.Click += (_, _) => parent.Components.Remove(comp);
        panel.Children.Add(removeBtn);

        return panel;
    }

    private static Grid CreateTextRow(string label, string initial, Action<string> setter, string prefix = "Aa")
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        var textBlock = new TextBlock
        {
            Text = label,
            Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)),
            FontWeight = FontWeights.Medium,
            VerticalAlignment = VerticalAlignment.Center,
            FontSize = 10
        };
        grid.Children.Add(textBlock);

        var border = new Border
        {
            Background = new SolidColorBrush(Color.FromRgb(22, 22, 22)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(56, 56, 56)),
            BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(3),
            Padding = new Thickness(4, 2, 4, 2)
        };
        var dp = new DockPanel();
        var pfx = new TextBlock
        {
            Text = prefix,
            Foreground = new SolidColorBrush(Color.FromRgb(120, 120, 120)),
            FontSize = 9,
            FontWeight = FontWeights.Bold,
            Margin = new Thickness(0, 0, 4, 0),
            VerticalAlignment = VerticalAlignment.Center
        };
        DockPanel.SetDock(pfx, Dock.Left);
        dp.Children.Add(pfx);

        var tb = new TextBox
        {
            Text = initial,
            Background = Brushes.Transparent,
            Foreground = new SolidColorBrush(Color.FromRgb(240, 240, 240)),
            BorderThickness = new Thickness(0),
            Padding = new Thickness(0),
            FontSize = 10
        };
        tb.LostFocus += (_, _) => setter(tb.Text);
        dp.Children.Add(tb);
        border.Child = dp;

        Grid.SetColumn(border, 1);
        grid.Children.Add(border);
        return grid;
    }

    private static Grid CreateFloatRow(string label, float initial, Action<float> setter)
    {
        return CreateTextRow(label, initial.ToString("F2"), s => { if (float.TryParse(s, out float v)) setter(v); }, "#");
    }

    private static Grid CreateIntRow(string label, int initial, Action<int> setter)
    {
        return CreateTextRow(label, initial.ToString(), s => { if (int.TryParse(s, out int v)) setter(v); }, "#");
    }

    private static Grid CreateBoolRow(string label, bool initial, Action<bool> setter)
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        grid.Children.Add(new TextBlock
        {
            Text = label,
            Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)),
            FontWeight = FontWeights.Medium,
            VerticalAlignment = VerticalAlignment.Center,
            FontSize = 10
        });

        var cb = new CheckBox { IsChecked = initial, VerticalAlignment = VerticalAlignment.Center };
        Grid.SetColumn(cb, 1);
        cb.Checked += (_, _) => setter(true);
        cb.Unchecked += (_, _) => setter(false);
        grid.Children.Add(cb);
        return grid;
    }

    private static Grid CreateComboRow(string label, string initial, string[] options, Action<string> setter)
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        grid.Children.Add(new TextBlock
        {
            Text = label,
            Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)),
            FontWeight = FontWeights.Medium,
            VerticalAlignment = VerticalAlignment.Center,
            FontSize = 10
        });

        var combo = new ComboBox
        {
            Background = new SolidColorBrush(Color.FromRgb(22, 22, 22)),
            Foreground = new SolidColorBrush(Color.FromRgb(240, 240, 240)),
            FontSize = 10
        };
        foreach (var opt in options)
        {
            var item = new ComboBoxItem { Content = opt, IsSelected = (opt == initial) };
            combo.Items.Add(item);
        }
        Grid.SetColumn(combo, 1);
        combo.SelectionChanged += (_, _) =>
        {
            if (combo.SelectedItem is ComboBoxItem cbi && cbi.Content is string s) setter(s);
        };
        grid.Children.Add(combo);
        return grid;
    }
}
