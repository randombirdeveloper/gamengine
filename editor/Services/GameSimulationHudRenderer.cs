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
        double hx = cameraCenterX + hero.Transform.PositionX;
        double hy = cameraCenterY - hero.Transform.PositionY;

        var shadow = new Ellipse { Width = 32, Height = 10, Fill = new SolidColorBrush(Color.FromArgb(120, 0, 0, 0)) };
        Canvas.SetLeft(shadow, hx - 16);
        Canvas.SetTop(shadow, hy + 10);
        canvas.Children.Add(shadow);

        var knightRoot = new Canvas { Width = 32, Height = 32 };

        var cape = new Rectangle { Width = 14, Height = 16, Fill = new SolidColorBrush(Color.FromRgb(15, 23, 42)) };
        Canvas.SetLeft(cape, 9);
        Canvas.SetTop(cape, 10);
        knightRoot.Children.Add(cape);

        var body = new Rectangle { Width = 14, Height = 12, Fill = new SolidColorBrush(Color.FromRgb(37, 99, 235)) };
        Canvas.SetLeft(body, 9);
        Canvas.SetTop(body, 12);
        knightRoot.Children.Add(body);

        var belt = new Rectangle { Width = 14, Height = 3, Fill = new SolidColorBrush(Color.FromRgb(245, 158, 11)) };
        Canvas.SetLeft(belt, 9);
        Canvas.SetTop(belt, 18);
        knightRoot.Children.Add(belt);

        var helm = new Rectangle { Width = 14, Height = 10, Fill = new SolidColorBrush(Color.FromRgb(156, 163, 175)) };
        Canvas.SetLeft(helm, 9);
        Canvas.SetTop(helm, 3);
        knightRoot.Children.Add(helm);

        var plume = new Rectangle { Width = 6, Height = 4, Fill = new SolidColorBrush(Color.FromRgb(56, 189, 248)) };
        Canvas.SetLeft(plume, 13);
        Canvas.SetTop(plume, 0);
        knightRoot.Children.Add(plume);

        var visor = new Rectangle { Width = 10, Height = 3, Fill = new SolidColorBrush(Color.FromRgb(17, 24, 39)) };
        Canvas.SetLeft(visor, 11);
        Canvas.SetTop(visor, 6);
        knightRoot.Children.Add(visor);

        var eyeGleam = new Rectangle { Width = 2, Height = 2, Fill = Brushes.White };
        Canvas.SetLeft(eyeGleam, 17);
        Canvas.SetTop(eyeGleam, 6);
        knightRoot.Children.Add(eyeGleam);

        var shield = new Border
        {
            Width = 6,
            Height = 14,
            Background = new SolidColorBrush(Color.FromRgb(30, 64, 175)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(245, 158, 11)),
            BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(2)
        };
        Canvas.SetLeft(shield, 4);
        Canvas.SetTop(shield, 11);
        knightRoot.Children.Add(shield);

        var swordBlade = new Rectangle { Width = 3, Height = 16, Fill = new SolidColorBrush(Color.FromRgb(226, 232, 240)) };
        Canvas.SetLeft(swordBlade, 24);
        Canvas.SetTop(swordBlade, 8);
        knightRoot.Children.Add(swordBlade);

        var swordHilt = new Rectangle { Width = 7, Height = 3, Fill = new SolidColorBrush(Color.FromRgb(245, 158, 11)) };
        Canvas.SetLeft(swordHilt, 22);
        Canvas.SetTop(swordHilt, 16);
        knightRoot.Children.Add(swordHilt);

        Canvas.SetLeft(knightRoot, hx - 16);
        Canvas.SetTop(knightRoot, hy - 16);
        canvas.Children.Add(knightRoot);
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
            RenderPlatformerHud(canvas, hero, level, heroHp, heroMaxHp, gold, ammo, potions);
        }
    }

    private static void RenderDungeonTopLeft(Canvas canvas, int level, int heroHp, int heroMaxHp, int gold)
    {
        var root = new StackPanel { Orientation = Orientation.Vertical };

        var hpFrame = new Border
        {
            Width = 190,
            Height = 24,
            Background = Brushes.Black,
            BorderBrush = new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            BorderThickness = new Thickness(2),
            CornerRadius = new CornerRadius(2),
            Padding = new Thickness(2)
        };
        var hpGrid = new Grid();
        double ratio = Math.Clamp((double)heroHp / Math.Max(1, heroMaxHp), 0.0, 1.0);
        var hpBar = new Rectangle
        {
            Fill = new SolidColorBrush(Color.FromRgb(34, 197, 94)),
            HorizontalAlignment = HorizontalAlignment.Left,
            Width = Math.Max(0.0, 182 * ratio),
            Height = 16
        };
        var hpShine = new Rectangle
        {
            Fill = new SolidColorBrush(Color.FromRgb(167, 243, 208)),
            HorizontalAlignment = HorizontalAlignment.Left,
            VerticalAlignment = VerticalAlignment.Top,
            Width = Math.Max(0.0, 182 * ratio),
            Height = 3
        };
        var hpText = new TextBlock
        {
            Text = $"HP:   {heroHp}   /   {heroMaxHp}",
            Foreground = Brushes.White,
            FontWeight = FontWeights.Bold,
            FontSize = 10,
            HorizontalAlignment = HorizontalAlignment.Center,
            VerticalAlignment = VerticalAlignment.Center
        };
        hpGrid.Children.Add(hpBar);
        hpGrid.Children.Add(hpShine);
        hpGrid.Children.Add(hpText);
        hpFrame.Child = hpGrid;
        root.Children.Add(hpFrame);

        var goldPanel = new StackPanel { Orientation = Orientation.Horizontal, Margin = new Thickness(2, 6, 0, 0) };
        var coin = new Ellipse { Width = 11, Height = 11, Fill = new SolidColorBrush(Color.FromRgb(241, 196, 15)), Margin = new Thickness(0, 1, 6, 0) };
        var goldText = new TextBlock { Text = $"ALTIN:   {gold}", Foreground = new SolidColorBrush(Color.FromRgb(241, 196, 15)), FontWeight = FontWeights.Bold, FontSize = 12 };
        goldPanel.Children.Add(coin);
        goldPanel.Children.Add(goldText);
        root.Children.Add(goldPanel);

        string biome = ((level - 1) / 4) switch { 0 => "ZİNDAN MEZARLIĞI", 1 => "CEHENNEM ÇUKURU", 2 => "BUZUL HİSARI", 3 => "ZEHİRLİ LAĞIM", _ => "BOŞLUK KRİPTİ" };
        var floorText = new TextBlock { Text = $"KAT: {level} / 20  [{biome}]", Foreground = new SolidColorBrush(Color.FromRgb(147, 197, 253)), FontWeight = FontWeights.Bold, FontSize = 10, Margin = new Thickness(2, 3, 0, 0) };
        root.Children.Add(floorText);

        Canvas.SetLeft(root, 18);
        Canvas.SetTop(root, 16);
        canvas.Children.Add(root);
    }

    private static void RenderDungeonMinimap(Canvas canvas, Entity hero, double screenWidth)
    {
        var minimap = new Border
        {
            Width = 90,
            Height = 90,
            Background = new SolidColorBrush(Color.FromRgb(15, 13, 20)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(212, 175, 55)),
            BorderThickness = new Thickness(3),
            CornerRadius = new CornerRadius(3)
        };
        var mapCanvas = new Canvas { Width = 84, Height = 84, ClipToBounds = true };
        var room = new Rectangle { Width = 34, Height = 28, Fill = new SolidColorBrush(Color.FromRgb(140, 46, 34)) };
        Canvas.SetLeft(room, 25);
        Canvas.SetTop(room, 28);
        mapCanvas.Children.Add(room);

        double dotX = 42.0 + (hero.Transform.PositionX * 0.12);
        double dotY = 42.0 - (hero.Transform.PositionY * 0.12);
        var heroDot = new Ellipse { Width = 6, Height = 6, Fill = new SolidColorBrush(Color.FromRgb(56, 189, 248)) };
        Canvas.SetLeft(heroDot, Math.Clamp(dotX - 3, 4, 74));
        Canvas.SetTop(heroDot, Math.Clamp(dotY - 3, 4, 74));
        mapCanvas.Children.Add(heroDot);

        minimap.Child = mapCanvas;
        Canvas.SetLeft(minimap, screenWidth - 108);
        Canvas.SetTop(minimap, 16);
        canvas.Children.Add(minimap);
    }

    private static void RenderDungeonWeaponCard(Canvas canvas, int weaponTier)
    {
        var card = new Border
        {
            Width = 240,
            Height = 64,
            Background = new SolidColorBrush(Color.FromRgb(22, 19, 28)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(212, 175, 55)),
            BorderThickness = new Thickness(3),
            CornerRadius = new CornerRadius(2),
            Padding = new Thickness(8, 6, 8, 6)
        };
        var grid = new Grid();
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(40) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        var slot = new Border { Width = 32, Height = 32, Background = new SolidColorBrush(Color.FromRgb(100, 116, 139)), BorderBrush = Brushes.White, BorderThickness = new Thickness(1), HorizontalAlignment = HorizontalAlignment.Left, VerticalAlignment = VerticalAlignment.Center };
        Grid.SetColumn(slot, 0);
        grid.Children.Add(slot);

        var stack = new StackPanel { Orientation = Orientation.Vertical, Margin = new Thickness(6, 0, 0, 0), VerticalAlignment = VerticalAlignment.Center };
        string wName = weaponTier < DungeonSimulationHandler.WeaponNames.Length ? DungeonSimulationHandler.WeaponNames[weaponTier] : "BIÇAK";
        int wDmg = weaponTier < DungeonSimulationHandler.WeaponDamages.Length ? DungeonSimulationHandler.WeaponDamages[weaponTier] : 15;
        string upgradeStr = weaponTier < 4 ? $"[E] GELİŞTİR ({DungeonSimulationHandler.WeaponUpgradeCosts[weaponTier]} ALTIN)" : "[SON SEVİYE]";

        stack.Children.Add(new TextBlock { Text = $"SILAH:   {wName}", Foreground = Brushes.White, FontWeight = FontWeights.Bold, FontSize = 12 });
        stack.Children.Add(new TextBlock { Text = $"HASAR:   {wDmg}", Foreground = new SolidColorBrush(Color.FromRgb(156, 163, 175)), FontSize = 11 });
        stack.Children.Add(new TextBlock { Text = upgradeStr, Foreground = new SolidColorBrush(Color.FromRgb(241, 196, 15)), FontWeight = FontWeights.Bold, FontSize = 10 });
        Grid.SetColumn(stack, 1);
        grid.Children.Add(stack);

        card.Child = grid;
        Canvas.SetLeft(card, 18);
        Canvas.SetBottom(card, 18);
        canvas.Children.Add(card);
    }

    private static void RenderDungeonPotionCard(Canvas canvas, int potions, double screenWidth)
    {
        var card = new Border
        {
            Width = 230,
            Height = 44,
            Background = new SolidColorBrush(Color.FromRgb(22, 19, 28)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(212, 175, 55)),
            BorderThickness = new Thickness(3),
            CornerRadius = new CornerRadius(2),
            Padding = new Thickness(8, 4, 8, 4)
        };
        var stack = new StackPanel { Orientation = Orientation.Vertical, VerticalAlignment = VerticalAlignment.Center };
        stack.Children.Add(new TextBlock { Text = $"[1]   IKSIR:   {potions}   ADET", Foreground = new SolidColorBrush(Color.FromRgb(241, 196, 15)), FontWeight = FontWeights.Bold, FontSize = 12, HorizontalAlignment = HorizontalAlignment.Center });
        stack.Children.Add(new TextBlock { Text = "[BOŞLUK] SALDIRI  |  [WASD] HAREKET", Foreground = new SolidColorBrush(Color.FromRgb(156, 163, 175)), FontSize = 9, HorizontalAlignment = HorizontalAlignment.Center });

        card.Child = stack;
        Canvas.SetLeft(card, (screenWidth - 230) / 2.0);
        Canvas.SetBottom(card, 18);
        canvas.Children.Add(card);
    }

    private static void RenderPlatformerHud(Canvas canvas, Entity hero, int level, int heroHp, int heroMaxHp, int gold, int ammo, int potions)
    {
        var hudBorder = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(220, 15, 23, 42)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(56, 189, 248)),
            BorderThickness = new Thickness(1.5),
            CornerRadius = new CornerRadius(6),
            Padding = new Thickness(12, 6, 12, 6)
        };
        var stack = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center };
        double hpRatio = Math.Clamp((double)heroHp / Math.Max(1, heroMaxHp), 0.0, 1.0);
        var hpBg = new Border { Width = 110, Height = 14, Background = new SolidColorBrush(Color.FromRgb(30, 41, 59)), BorderBrush = Brushes.White, BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(3), Margin = new Thickness(0, 0, 8, 0) };
        hpBg.Child = new Rectangle { Width = Math.Max(0, 106 * hpRatio), Height = 10, Fill = new SolidColorBrush(Color.FromRgb(34, 197, 94)), HorizontalAlignment = HorizontalAlignment.Left };
        stack.Children.Add(hpBg);
        stack.Children.Add(new TextBlock { Text = $"CAN: {heroHp}/{heroMaxHp}  |  ALTIN: {gold}  |  MERMİ: {ammo}  |  İKSİR [1]: {potions}  |  SEVİYE: {level}  |  A/D: Hareket  Space: Zıpla  Sol Tık/F: Ateş  F11: Tam Ekran", Foreground = Brushes.Gold, FontSize = 11, FontWeight = FontWeights.SemiBold });
        hudBorder.Child = stack;
        Canvas.SetLeft(hudBorder, 12);
        Canvas.SetTop(hudBorder, 10);
        canvas.Children.Add(hudBorder);
    }
}
