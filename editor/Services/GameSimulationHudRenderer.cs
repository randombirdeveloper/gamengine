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

        var shadow = new Ellipse { Width = 32, Height = 8, Fill = new SolidColorBrush(Color.FromArgb(90, 0, 0, 0)) };
        Canvas.SetLeft(shadow, heroScreenX - 16);
        Canvas.SetTop(shadow, heroScreenY + 12);
        canvas.Children.Add(shadow);

        var body = new Border
        {
            Width = 26,
            Height = 34,
            Background = new SolidColorBrush(Color.FromRgb(37, 99, 235)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(147, 197, 253)),
            BorderThickness = new Thickness(2),
            CornerRadius = new CornerRadius(6)
        };
        var visor = new Border
        {
            Width = 14,
            Height = 5,
            Background = new SolidColorBrush(Color.FromRgb(240, 249, 255)),
            CornerRadius = new CornerRadius(1),
            Margin = new Thickness(0, 4, 0, 0),
            HorizontalAlignment = HorizontalAlignment.Center
        };
        body.Child = visor;
        Canvas.SetLeft(body, heroScreenX - 13);
        Canvas.SetTop(body, heroScreenY - 17);
        canvas.Children.Add(body);

        var shield = new Border
        {
            Width = 10,
            Height = 16,
            Background = new SolidColorBrush(Color.FromRgb(30, 64, 175)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(217, 119, 6)),
            BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(3)
        };
        Canvas.SetLeft(shield, heroScreenX - 22);
        Canvas.SetTop(shield, heroScreenY - 6);
        canvas.Children.Add(shield);

        var sword = new Border
        {
            Width = 4,
            Height = 22,
            Background = new SolidColorBrush(Color.FromRgb(226, 232, 240)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(245, 158, 11)),
            BorderThickness = new Thickness(1)
        };
        Canvas.SetLeft(sword, heroScreenX + 13);
        Canvas.SetTop(sword, heroScreenY - 8);
        canvas.Children.Add(sword);
    }

    public static void RenderHud(
        Canvas canvas,
        Entity hero,
        int level,
        int heroHp,
        int heroMaxHp,
        int gold,
        int ammo,
        int potions,
        int weaponTier,
        bool isDungeonScene,
        double screenWidth,
        double screenHeight)
    {
        if (isDungeonScene)
        {
            RenderDungeonTopLeft(canvas, level, heroHp, heroMaxHp, gold);
            RenderDungeonMinimap(canvas, hero, screenWidth);
            RenderDungeonWeaponCard(canvas, weaponTier);
            RenderDungeonPotionCard(canvas, potions, screenWidth);
        }
        else
        {
            RenderPlatformerHud(canvas, hero);
        }
    }

    private static void RenderDungeonTopLeft(Canvas canvas, int level, int heroHp, int heroMaxHp, int gold)
    {
        var container = new StackPanel { Orientation = Orientation.Vertical, Margin = new Thickness(16, 14, 0, 0) };

        var hpFrame = new Border
        {
            Width = 160,
            Height = 20,
            Background = new SolidColorBrush(Color.FromRgb(58, 16, 16)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(142, 109, 62)),
            BorderThickness = new Thickness(2),
            CornerRadius = new CornerRadius(3)
        };
        var hpGrid = new Grid();
        double fillRatio = Math.Clamp((double)heroHp / Math.Max(1, heroMaxHp), 0.0, 1.0);
        var hpBar = new Rectangle
        {
            Fill = new SolidColorBrush(Color.FromRgb(46, 204, 113)),
            HorizontalAlignment = HorizontalAlignment.Left,
            Width = Math.Max(0.0, 156 * fillRatio),
            Height = 16
        };
        var hpText = new TextBlock
        {
            Text = $"HP: {heroHp} / {heroMaxHp}",
            Foreground = Brushes.White,
            FontWeight = FontWeights.Bold,
            FontSize = 10,
            HorizontalAlignment = HorizontalAlignment.Center,
            VerticalAlignment = VerticalAlignment.Center
        };
        hpGrid.Children.Add(hpBar);
        hpGrid.Children.Add(hpText);
        hpFrame.Child = hpGrid;
        container.Children.Add(hpFrame);

        var goldPanel = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(0, 6, 0, 0) };
        var coin = new Ellipse { Width = 10, Height = 10, Fill = new SolidColorBrush(Color.FromRgb(241, 196, 15)), Margin = new Thickness(0, 2, 6, 0) };
        var goldText = new TextBlock { Text = $"ALTIN: {gold}", Foreground = new SolidColorBrush(Color.FromRgb(241, 196, 15)), FontWeight = FontWeights.Bold, FontSize = 12 };
        goldPanel.Children.Add(coin);
        goldPanel.Children.Add(goldText);
        container.Children.Add(goldPanel);

        string biome = ((level - 1) / 4) switch { 0 => "ZİNDAN MEZARLIĞI", 1 => "CEHENNEM ÇUKURU", 2 => "BUZUL HİSARI", 3 => "ZEHİRLİ LAĞIM", _ => "BOŞLUK KRİPTİ" };
        var floorText = new TextBlock { Text = $"KAT: {level} / 20  [{biome}]", Foreground = new SolidColorBrush(Color.FromRgb(56, 189, 248)), FontWeight = FontWeights.Bold, FontSize = 11, Margin = new Thickness(0, 4, 0, 0) };
        container.Children.Add(floorText);

        Canvas.SetLeft(container, 16);
        Canvas.SetTop(container, 14);
        canvas.Children.Add(container);
    }

    private static void RenderDungeonMinimap(Canvas canvas, Entity hero, double screenWidth)
    {
        var minimapBorder = new Border
        {
            Width = 84,
            Height = 84,
            Background = new SolidColorBrush(Color.FromRgb(22, 19, 28)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(142, 109, 62)),
            BorderThickness = new Thickness(2),
            CornerRadius = new CornerRadius(4)
        };
        var mapCanvas = new Canvas { Width = 80, Height = 80, ClipToBounds = true };
        var room1 = new Rectangle { Width = 28, Height = 24, Fill = new SolidColorBrush(Color.FromRgb(45, 55, 72)) };
        Canvas.SetLeft(room1, 26);
        Canvas.SetTop(room1, 28);
        mapCanvas.Children.Add(room1);

        double dotX = 40.0 + (hero.Transform.PositionX * 0.12);
        double dotY = 40.0 - (hero.Transform.PositionY * 0.12);
        var heroDot = new Ellipse { Width = 6, Height = 6, Fill = new SolidColorBrush(Color.FromRgb(231, 76, 60)) };
        Canvas.SetLeft(heroDot, Math.Clamp(dotX - 3, 2, 72));
        Canvas.SetTop(heroDot, Math.Clamp(dotY - 3, 2, 72));
        mapCanvas.Children.Add(heroDot);

        minimapBorder.Child = mapCanvas;
        Canvas.SetLeft(minimapBorder, screenWidth - 100);
        Canvas.SetTop(minimapBorder, 14);
        canvas.Children.Add(minimapBorder);
    }

    private static void RenderDungeonWeaponCard(Canvas canvas, int weaponTier)
    {
        var card = new Border
        {
            Width = 210,
            Height = 62,
            Background = new SolidColorBrush(Color.FromRgb(22, 19, 28)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(142, 109, 62)),
            BorderThickness = new Thickness(2),
            CornerRadius = new CornerRadius(4),
            Padding = new Thickness(8, 4, 8, 4)
        };
        var stack = new StackPanel { Orientation = Orientation.Vertical };
        string wName = weaponTier < DungeonSimulationHandler.WeaponNames.Length ? DungeonSimulationHandler.WeaponNames[weaponTier] : "BIÇAK";
        int wDmg = weaponTier < DungeonSimulationHandler.WeaponDamages.Length ? DungeonSimulationHandler.WeaponDamages[weaponTier] : 15;
        string upgradeStr = weaponTier < 4 ? $"[E] GELİŞTİR ({DungeonSimulationHandler.WeaponUpgradeCosts[weaponTier]} ALTIN)" : "[SON SEVİYE]";

        stack.Children.Add(new TextBlock { Text = $"SİLAH: {wName}", Foreground = new SolidColorBrush(Color.FromRgb(236, 240, 241)), FontWeight = FontWeights.Bold, FontSize = 12 });
        stack.Children.Add(new TextBlock { Text = $"HASAR: {wDmg}", Foreground = new SolidColorBrush(Color.FromRgb(149, 165, 166)), FontSize = 10, Margin = new Thickness(0, 1, 0, 1) });
        stack.Children.Add(new TextBlock { Text = upgradeStr, Foreground = new SolidColorBrush(Color.FromRgb(241, 196, 15)), FontWeight = FontWeights.Bold, FontSize = 10 });

        card.Child = stack;
        Canvas.SetLeft(card, 16);
        Canvas.SetBottom(card, 16);
        canvas.Children.Add(card);
    }

    private static void RenderDungeonPotionCard(Canvas canvas, int potions, double screenWidth)
    {
        var card = new Border
        {
            Width = 230,
            Height = 62,
            Background = new SolidColorBrush(Color.FromRgb(22, 19, 28)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(142, 109, 62)),
            BorderThickness = new Thickness(2),
            CornerRadius = new CornerRadius(4),
            Padding = new Thickness(8, 4, 8, 4)
        };
        var stack = new StackPanel { Orientation = Orientation.Vertical };
        stack.Children.Add(new TextBlock { Text = $"[1] İKSİR: {potions} ADET (+35 HP)", Foreground = new SolidColorBrush(Color.FromRgb(46, 204, 113)), FontWeight = FontWeights.Bold, FontSize = 12 });
        stack.Children.Add(new TextBlock { Text = "[BOŞLUK] SALDIRI | [E] ETKİLEŞİM", Foreground = new SolidColorBrush(Color.FromRgb(189, 195, 199)), FontSize = 10, Margin = new Thickness(0, 1, 0, 1) });
        stack.Children.Add(new TextBlock { Text = "[WASD] HAREKET | [SAĞ TIK] OK", Foreground = new SolidColorBrush(Color.FromRgb(149, 165, 166)), FontSize = 9 });

        card.Child = stack;
        Canvas.SetLeft(card, 236);
        Canvas.SetBottom(card, 16);
        canvas.Children.Add(card);
    }

    private static void RenderPlatformerHud(Canvas canvas, Entity hero)
    {
        var hudBorder = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(210, 15, 23, 42)),
            CornerRadius = new CornerRadius(6),
            Padding = new Thickness(12, 6, 12, 6),
            Margin = new Thickness(10)
        };
        var stackPanel = new StackPanel { Orientation = Orientation.Horizontal };
        stackPanel.Children.Add(new TextBlock { Text = "CANLI PLATFORMER: ", Foreground = Brushes.Silver, FontSize = 11, FontWeight = FontWeights.Bold });
        stackPanel.Children.Add(new TextBlock { Text = $"({hero.Transform.PositionX:F0}, {hero.Transform.PositionY:F0}) | A/D: Hareket | Boşluk: Zıpla", Foreground = Brushes.Gold, FontSize = 11 });
        hudBorder.Child = stackPanel;
        Canvas.SetLeft(hudBorder, 10);
        Canvas.SetTop(hudBorder, 10);
        canvas.Children.Add(hudBorder);
    }
}
