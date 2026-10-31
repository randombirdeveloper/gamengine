using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Views;

public static class ComponentEditorBuilder
{
    public static FrameworkElement BuildEditor(Component comp, Entity parent, Action? onRemoved = null, Action? onModified = null)
    {
        var panel = new StackPanel { Margin = new Thickness(6) };

        if (AdvancedComponentBuilder.TryBuildAdvanced(panel, comp, parent, onModified)) { }
        else if (comp is SpriteRendererComponent sprite)
        {
            panel.Children.Add(CreateTextRow("Texture", sprite.TexturePath, v => { sprite.TexturePath = v; onModified?.Invoke(); }, "📁"));
            panel.Children.Add(CreateTextRow("Color", sprite.ColorHex, v => { sprite.ColorHex = v; onModified?.Invoke(); }, "🎨"));
            panel.Children.Add(CreateIntRow("Order", sprite.SortingOrder, v => { sprite.SortingOrder = v; onModified?.Invoke(); }));
        }
        else if (comp is ColliderComponent col)
        {
            panel.Children.Add(CreateComboRow("Shape", col.ShapeType, ["Box2D", "Circle2D", "Capsule2D"], v => { col.ShapeType = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Size X", col.SizeX, v => { col.SizeX = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Size Y", col.SizeY, v => { col.SizeY = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateBoolRow("Is Trigger", col.IsTrigger, v => { col.IsTrigger = v; onModified?.Invoke(); }));
        }
        else if (comp is RigidbodyComponent rb)
        {
            panel.Children.Add(CreateComboRow("Body Type", rb.BodyType, ["Dynamic", "Static", "Kinematic"], v => { rb.BodyType = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Mass", rb.Mass, v => { rb.Mass = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Gravity Scale", rb.GravityScale, v => { rb.GravityScale = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateBoolRow("Use Gravity", rb.UseGravity, v => { rb.UseGravity = v; onModified?.Invoke(); }));
        }
        else if (comp is LightComponent light)
        {
            panel.Children.Add(CreateComboRow("Type", light.LightType, ["Point", "Directional", "Spot"], v => { light.LightType = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateTextRow("Color", light.ColorHex, v => { light.ColorHex = v; onModified?.Invoke(); }, "🎨"));
            panel.Children.Add(CreateFloatRow("Intensity", light.Intensity, v => { light.Intensity = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Range", light.Range, v => { light.Range = v; onModified?.Invoke(); }));
        }
        else if (comp is CameraComponent cam)
        {
            panel.Children.Add(CreateComboRow("Projection", cam.Projection, ["Orthographic", "Perspective"], v => { cam.Projection = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Size / FOV", cam.FovOrSize, v => { cam.FovOrSize = v; onModified?.Invoke(); }));
        }
        else if (comp is DestructibleWallComponent wall)
        {
            panel.Children.Add(CreateIntRow("Health", wall.Health, v => { wall.Health = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateIntRow("Max Health", wall.MaxHealth, v => { wall.MaxHealth = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateBoolRow("Is Secret", wall.IsSecret, v => { wall.IsSecret = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateTextRow("Reveal Room", wall.RevealRoomName, v => { wall.RevealRoomName = v; onModified?.Invoke(); }));
        }
        else if (comp is ChestComponent chest)
        {
            panel.Children.Add(CreateComboRow("Chest Type", chest.ChestType, ["Wooden", "Iron", "Golden", "Mystic"], v => { chest.ChestType = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateIntRow("Gold Reward", chest.GoldReward, v => { chest.GoldReward = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateTextRow("Item Reward", chest.ItemReward, v => { chest.ItemReward = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateBoolRow("Requires Key", chest.RequiresKey, v => { chest.RequiresKey = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateBoolRow("Is Opened", chest.IsOpened, v => { chest.IsOpened = v; onModified?.Invoke(); }));
        }
        else if (comp is ArmorComponent armor)
        {
            panel.Children.Add(CreateComboRow("Armor Type", armor.ArmorType, ["None", "Leather", "Chainmail", "Iron Plate", "Mythril", "Dragon Scale"], v => { armor.ArmorType = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateIntRow("Defense", armor.Defense, v => { armor.Defense = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateIntRow("Durability", armor.Durability, v => { armor.Durability = v; onModified?.Invoke(); }));
        }
        else if (comp is EnemyComponent enemy)
        {
            panel.Children.Add(CreateComboRow("Enemy Type", enemy.EnemyType, ["Skeleton", "Goblin", "Orc", "Archer", "Necromancer", "Boss"], v => { enemy.EnemyType = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateComboRow("AI State", enemy.AiState, ["Idle", "Patrol", "Alert", "Chase", "Attack", "Flee"], v => { enemy.AiState = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateIntRow("Health", enemy.Health, v => { enemy.Health = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateIntRow("Damage", enemy.AttackDamage, v => { enemy.AttackDamage = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateIntRow("Gold Drop", enemy.GoldDrop, v => { enemy.GoldDrop = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Speed", enemy.MoveSpeed, v => { enemy.MoveSpeed = v; onModified?.Invoke(); }));
        }
        else if (comp is BowComponent bow)
        {
            panel.Children.Add(CreateIntRow("Ammo", bow.Ammo, v => { bow.Ammo = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateIntRow("Damage", bow.Damage, v => { bow.Damage = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Speed", bow.ArrowSpeed, v => { bow.ArrowSpeed = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateFloatRow("Fire Rate", bow.FireRate, v => { bow.FireRate = v; onModified?.Invoke(); }));
        }
        else if (comp is GoldPickupComponent gold)
        {
            panel.Children.Add(CreateIntRow("Amount", gold.Amount, v => { gold.Amount = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateBoolRow("Collected", gold.IsCollected, v => { gold.IsCollected = v; onModified?.Invoke(); }));
        }
        else if (comp is AudioSourceComponent audio)
        {
            panel.Children.Add(CreateTextRow("Clip", audio.ClipPath, v => { audio.ClipPath = v; onModified?.Invoke(); }, "🎵"));
            panel.Children.Add(CreateFloatRow("Volume", audio.Volume, v => { audio.Volume = v; onModified?.Invoke(); }));
            panel.Children.Add(CreateBoolRow("Loop", audio.Loop, v => { audio.Loop = v; onModified?.Invoke(); }));
            var playBtn = new Button { Content = "▶ Preview / Stop Audio", Background = new SolidColorBrush(Color.FromRgb(30, 50, 40)), Foreground = new SolidColorBrush(Color.FromRgb(52, 211, 153)), BorderBrush = new SolidColorBrush(Color.FromRgb(16, 185, 129)), Padding = new Thickness(6, 2, 6, 2), Margin = new Thickness(0, 4, 0, 2), FontSize = 10 };
            playBtn.Click += (_, _) =>
            {
                if (Services.AudioPlayerService.Instance.IsPlaying) { Services.AudioPlayerService.Instance.Stop(); return; }
                string root = (Application.Current?.MainWindow as MainWindow)?.ViewModel.WorkspaceRoot ?? "";
                string rel = audio.ClipPath.Replace("@assets://", "data/assets/").Replace('/', System.IO.Path.DirectorySeparatorChar);
                Services.AudioPlayerService.Instance.Play(System.IO.Path.Combine(root, rel));
            };
            panel.Children.Add(playBtn);
        }
        else if (comp is ScriptComponent script)
        {
            panel.Children.Add(CreateTextRow("Script", script.ScriptFile, v => { script.ScriptFile = v; onModified?.Invoke(); }, "📜"));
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
        removeBtn.Click += (_, _) =>
        {
            parent.Components.Remove(comp);
            onRemoved?.Invoke();
        };
        panel.Children.Add(removeBtn);
        return panel;
    }

    private static Grid CreateTextRow(string label, string initial, Action<string> setter, string prefix = "Aa")
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        grid.Children.Add(new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)), FontWeight = FontWeights.Medium, VerticalAlignment = VerticalAlignment.Center, FontSize = 10 });
        var border = new Border { Background = new SolidColorBrush(Color.FromRgb(22, 22, 22)), BorderBrush = new SolidColorBrush(Color.FromRgb(56, 56, 56)), BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(3), Padding = new Thickness(4, 2, 4, 2) };
        var dp = new DockPanel();
        var pfx = new TextBlock { Text = prefix, Foreground = new SolidColorBrush(Color.FromRgb(120, 120, 120)), FontSize = 9, FontWeight = FontWeights.Bold, Margin = new Thickness(0, 0, 4, 0), VerticalAlignment = VerticalAlignment.Center };
        DockPanel.SetDock(pfx, Dock.Left);
        dp.Children.Add(pfx);
        var tb = new TextBox { Text = initial, Background = Brushes.Transparent, Foreground = new SolidColorBrush(Color.FromRgb(240, 240, 240)), BorderThickness = new Thickness(0), Padding = new Thickness(0), FontSize = 10 };
        tb.TextChanged += (_, _) => setter(tb.Text);
        tb.LostFocus += (_, _) => setter(tb.Text);
        tb.KeyDown += (_, e) => { if (e.Key == Key.Enter) { setter(tb.Text); Keyboard.ClearFocus(); } };
        dp.Children.Add(tb);
        border.Child = dp;
        Grid.SetColumn(border, 1);
        grid.Children.Add(border);
        return grid;
    }

    private static Grid CreateFloatRow(string label, float initial, Action<float> setter) =>
        CreateTextRow(label, initial.ToString("0.##", System.Globalization.CultureInfo.InvariantCulture), s => { if (InspectorView.TryParseFloatInvariant(s, out float v)) setter(v); }, "#");

    private static Grid CreateIntRow(string label, int initial, Action<int> setter) =>
        CreateTextRow(label, initial.ToString(), s => { if (int.TryParse(s, out int v)) setter(v); }, "#");

    private static Grid CreateBoolRow(string label, bool initial, Action<bool> setter)
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(80) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        grid.Children.Add(new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)), FontWeight = FontWeights.Medium, VerticalAlignment = VerticalAlignment.Center, FontSize = 10 });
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
        grid.Children.Add(new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(212, 212, 216)), FontWeight = FontWeights.Medium, VerticalAlignment = VerticalAlignment.Center, FontSize = 10 });
        var combo = new ComboBox { Background = new SolidColorBrush(Color.FromRgb(22, 22, 22)), Foreground = new SolidColorBrush(Color.FromRgb(240, 240, 240)), FontSize = 10 };
        foreach (var opt in options) combo.Items.Add(new ComboBoxItem { Content = opt, IsSelected = (opt == initial) });
        Grid.SetColumn(combo, 1);
        combo.SelectionChanged += (_, _) => { if (combo.SelectedItem is ComboBoxItem cbi && cbi.Content is string s) setter(s); };
        grid.Children.Add(combo);
        return grid;
    }
}
