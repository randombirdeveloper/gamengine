using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class GameSimulationHudRenderer
{
    public static void RenderHeroAvatar(Canvas canvas, Entity hero, double cameraCenterX, double cameraCenterY)
    {
        double heroScreenX = cameraCenterX + hero.Transform.PositionX;
        double heroScreenY = cameraCenterY - hero.Transform.PositionY;

        var shadowEllipse = new Ellipse
        {
            Width = 32,
            Height = 8,
            Fill = new SolidColorBrush(Color.FromArgb(80, 0, 0, 0))
        };
        Canvas.SetLeft(shadowEllipse, heroScreenX - 16);
        Canvas.SetTop(shadowEllipse, heroScreenY + 12);
        canvas.Children.Add(shadowEllipse);

        var heroBorder = new Border
        {
            Width = 28,
            Height = 38,
            Background = new SolidColorBrush(Color.FromRgb(37, 99, 235)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(147, 197, 253)),
            BorderThickness = new Thickness(2),
            CornerRadius = new CornerRadius(8)
        };
        var visorBorder = new Border
        {
            Width = 16,
            Height = 6,
            Background = new SolidColorBrush(Color.FromRgb(224, 242, 254)),
            CornerRadius = new CornerRadius(2),
            Margin = new Thickness(0, 6, 0, 0),
            HorizontalAlignment = HorizontalAlignment.Center
        };
        heroBorder.Child = visorBorder;
        Canvas.SetLeft(heroBorder, heroScreenX - 14);
        Canvas.SetTop(heroBorder, heroScreenY - 20);
        canvas.Children.Add(heroBorder);
    }

    public static void RenderHud(
        Canvas canvas,
        Entity hero,
        int level,
        int heroHp,
        int heroMaxHp,
        int gold,
        int ammo,
        bool isDungeonScene)
    {
        var hudBorder = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(210, 15, 23, 42)),
            CornerRadius = new CornerRadius(6),
            Padding = new Thickness(12, 6, 12, 6),
            Margin = new Thickness(10)
        };
        var stackPanel = new StackPanel { Orientation = Orientation.Horizontal };

        if (isDungeonScene)
        {
            AddHudBadge(stackPanel, "FLOOR", $"{level}/20", Brushes.Cyan);
            AddHudBadge(stackPanel, "HP", $"{heroHp}/{heroMaxHp}", Brushes.Crimson);
            AddHudBadge(stackPanel, "GOLD", $"{gold}", Brushes.Gold);
            AddHudBadge(stackPanel, "ARROWS", $"{ammo}", Brushes.LightGreen);
            AddHudBadge(stackPanel, "ARMOR", hero?.GetComponent<ArmorComponent>()?.ArmorType ?? "Iron", Brushes.LightSteelBlue);
        }
        else
        {
            AddHudBadge(stackPanel, "STATUS", "LIVE GAMEPLAY", Brushes.Cyan);
            AddHudBadge(stackPanel, "FPS", "60", Brushes.LimeGreen);
            AddHudBadge(stackPanel, "HERO", $"({hero.Transform.PositionX:F0}, {hero.Transform.PositionY:F0})", Brushes.LightSkyBlue);
            AddHudBadge(stackPanel, "CONTROLS", "A/D: Move | Space: Jump", Brushes.Gold);
        }

        hudBorder.Child = stackPanel;
        Canvas.SetLeft(hudBorder, 10);
        Canvas.SetTop(hudBorder, 10);
        canvas.Children.Add(hudBorder);
    }

    private static void AddHudBadge(StackPanel panel, string label, string valueText, Brush colorBrush)
    {
        panel.Children.Add(new TextBlock
        {
            Text = $"{label}: ",
            Foreground = Brushes.Silver,
            FontSize = 11,
            FontWeight = FontWeights.Bold
        });
        panel.Children.Add(new TextBlock
        {
            Text = $"{valueText}  |  ",
            Foreground = colorBrush,
            FontSize = 11,
            FontWeight = FontWeights.Bold
        });
    }
}
