using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class TilePaletteView : UserControl
{
    public int ActiveTileId { get; private set; } = 1;
    public bool IsEraseMode => RbErase != null && RbErase.IsChecked == true;

    private readonly record struct TileDef(int Id, string Name, Color Color, string Icon);
    private readonly List<TileDef> _definitions =
    [
        new(1, "Floor", Color.FromRgb(34, 197, 94), "🟩"),
        new(2, "Wall", Color.FromRgb(100, 116, 139), "🧱"),
        new(3, "Water", Color.FromRgb(2, 132, 199), "🌊"),
        new(4, "Lava", Color.FromRgb(234, 88, 12), "🔥"),
        new(5, "Platform", Color.FromRgb(217, 119, 6), "🪵"),
        new(6, "Trap", Color.FromRgb(220, 38, 38), "⚡"),
        new(7, "Coin", Color.FromRgb(234, 179, 8), "🪙")
    ];

    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public TilePaletteView()
    {
        InitializeComponent();
        BuildTileCards();
    }

    private void BuildTileCards()
    {
        TilesPanel.Children.Clear();
        foreach (var def in _definitions)
        {
            var btn = new Button
            {
                Width = 72, Height = 72,
                Margin = new Thickness(4),
                Background = new SolidColorBrush(Color.FromRgb(34, 34, 34)),
                BorderBrush = def.Id == ActiveTileId ? new SolidColorBrush(Color.FromRgb(33, 150, 243)) : new SolidColorBrush(Color.FromRgb(51, 51, 51)),
                BorderThickness = new Thickness(def.Id == ActiveTileId ? 2 : 1),
                Tag = def.Id
            };

            var sp = new StackPanel { VerticalAlignment = VerticalAlignment.Center };
            var swatch = new Border
            {
                Width = 28, Height = 28,
                Background = new SolidColorBrush(def.Color),
                CornerRadius = new CornerRadius(3),
                HorizontalAlignment = HorizontalAlignment.Center,
                Margin = new Thickness(0, 0, 0, 4),
                Child = new TextBlock { Text = def.Icon, FontSize = 12, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Center }
            };
            var label = new TextBlock
            {
                Text = def.Name,
                FontSize = 10,
                Foreground = Brushes.White,
                HorizontalAlignment = HorizontalAlignment.Center
            };
            sp.Children.Add(swatch);
            sp.Children.Add(label);
            btn.Content = sp;

            btn.Click += (_, _) => SelectTile(def);
            TilesPanel.Children.Add(btn);
        }
    }

    private void SelectTile(TileDef def)
    {
        ActiveTileId = def.Id;
        ActiveTileLabel.Text = $"Active: {def.Name}";
        BuildTileCards();
    }

    private void OnToolModeChanged(object sender, RoutedEventArgs e)
    {
        if (ActiveTileLabel == null) return;
        ActiveTileLabel.Text = IsEraseMode ? "Mode: Eraser" : $"Active: {GetActiveTileName()}";
    }

    private string GetActiveTileName() => _definitions.FirstOrDefault(d => d.Id == ActiveTileId).Name ?? "Tile";

    private void OnClearTilemapClick(object sender, RoutedEventArgs e)
    {
        var tilemap = ViewModel?.ActiveScene.RootEntities.FirstOrDefault(ent => ent.HasComponent<TilemapComponent>())?.GetComponent<TilemapComponent>();
        if (tilemap != null)
        {
            tilemap.ClearAllTiles();
            if (Application.Current?.MainWindow is MainWindow mw) mw.ViewportPanel.Redraw();
            ViewModel?.AddLog("[TILEMAP] Cleared all tiles in active tilemap.");
        }
    }
}
