using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class GameSimulationRenderer
{
    public static void Render(Canvas canvas, Scene scene, Entity hero, List<SimArrow> arrows, List<SimFloatText> texts, float pulseTime, int level, int heroHp, int heroMaxHp, int gold, int ammo)
    {
        canvas.Children.Clear();
        double w = canvas.ActualWidth, h = canvas.ActualHeight;
        if (w <= 0 || h <= 0) return;

        double cx = w / 2.0 - hero.Transform.PositionX, cy = h / 2.0 + hero.Transform.PositionY;
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive) continue;
            double ex = cx + ent.Transform.PositionX, ey = cy - ent.Transform.PositionY;
            var wall = ent.GetComponent<DestructibleWallComponent>();
            if (wall != null && wall.Health > 0)
            {
                byte glow = (byte)(160 + MathF.Sin(pulseTime) * 80);
                var wb = new Border { Width = 32, Height = 32, Background = new SolidColorBrush(Color.FromArgb(glow, 234, 179, 8)), BorderBrush = Brushes.Gold, BorderThickness = new Thickness(2), CornerRadius = new CornerRadius(2) };
                Canvas.SetLeft(wb, ex - 16); Canvas.SetTop(wb, ey - 16); canvas.Children.Add(wb);
            }
            var chest = ent.GetComponent<ChestComponent>();
            if (chest != null)
            {
                var cb = new Border { Width = 26, Height = 20, Background = chest.IsOpened ? Brushes.Gray : Brushes.Goldenrod, BorderBrush = Brushes.White, BorderThickness = new Thickness(1) };
                Canvas.SetLeft(cb, ex - 13); Canvas.SetTop(cb, ey - 10); canvas.Children.Add(cb);
            }
            var enemy = ent.GetComponent<EnemyComponent>();
            if (enemy != null && enemy.Health > 0)
            {
                var eb = new Ellipse { Width = 28, Height = 28, Fill = Brushes.Crimson, Stroke = Brushes.Black, StrokeThickness = 1.5 };
                Canvas.SetLeft(eb, ex - 14); Canvas.SetTop(eb, ey - 14); canvas.Children.Add(eb);
            }
        }

        double hx = cx + hero.Transform.PositionX, hy = cy - hero.Transform.PositionY;
        var heroEl = new Ellipse { Width = 30, Height = 30, Fill = Brushes.DodgerBlue, Stroke = Brushes.White, StrokeThickness = 2 };
        Canvas.SetLeft(heroEl, hx - 15); Canvas.SetTop(heroEl, hy - 15); canvas.Children.Add(heroEl);

        foreach (var a in arrows)
        {
            var arr = new Ellipse { Width = 6, Height = 6, Fill = Brushes.Yellow };
            Canvas.SetLeft(arr, cx + a.X - 3); Canvas.SetTop(arr, cy - a.Y - 3); canvas.Children.Add(arr);
        }
        foreach (var t in texts)
        {
            var tb = new TextBlock { Text = t.Text, Foreground = t.Color, FontWeight = FontWeights.Bold, FontSize = 11 };
            Canvas.SetLeft(tb, cx + t.X - 20); Canvas.SetTop(tb, cy - t.Y); canvas.Children.Add(tb);
        }

        var hud = new Border { Background = new SolidColorBrush(Color.FromArgb(200, 15, 23, 42)), CornerRadius = new CornerRadius(6), Padding = new Thickness(12, 6, 12, 6), Margin = new Thickness(10) };
        var sp = new StackPanel { Orientation = Orientation.Horizontal };
        void AddBadge(string label, string val, Brush col) { sp.Children.Add(new TextBlock { Text = $"{label}: ", Foreground = Brushes.Silver, FontSize = 11, FontWeight = FontWeights.Bold }); sp.Children.Add(new TextBlock { Text = $"{val}  |  ", Foreground = col, FontSize = 11, FontWeight = FontWeights.Bold }); }
        AddBadge("FLOOR", $"{level}/20", Brushes.Cyan);
        AddBadge("HP", $"{heroHp}/{heroMaxHp}", Brushes.Crimson);
        AddBadge("GOLD", $"{gold}", Brushes.Gold);
        AddBadge("ARROWS", $"{ammo}", Brushes.LightGreen);
        AddBadge("ARMOR", hero?.GetComponent<ArmorComponent>()?.ArmorType ?? "Iron", Brushes.LightSteelBlue);
        hud.Child = sp;
        Canvas.SetLeft(hud, 10); Canvas.SetTop(hud, 10);
        canvas.Children.Add(hud);
    }
}
