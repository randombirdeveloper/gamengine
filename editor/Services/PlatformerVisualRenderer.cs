using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class PlatformerVisualRenderer
{
    public static void RenderHero(Canvas canvas, Entity hero, double hx, double hy)
    {
        var shadow = new Ellipse { Width = 28, Height = 8, Fill = new SolidColorBrush(Color.FromArgb(100, 0, 0, 0)) };
        Canvas.SetLeft(shadow, hx - 14);
        Canvas.SetTop(shadow, hy + 16);
        canvas.Children.Add(shadow);

        var sprite = hero.GetComponent<SpriteRendererComponent>();
        bool isMario = hero.Name.Contains("Mario", StringComparison.OrdinalIgnoreCase)
            || (sprite?.TexturePath?.Contains("mario", StringComparison.OrdinalIgnoreCase) ?? false);
        if (!isMario)
        {
            Color bodyColor = Color.FromRgb(56, 189, 248);
            if (sprite != null && !string.IsNullOrEmpty(sprite.ColorHex) && !string.Equals(sprite.ColorHex, "#FFFFFF", StringComparison.OrdinalIgnoreCase))
            {
                try { bodyColor = (Color)ColorConverter.ConvertFromString(sprite.ColorHex); } catch { }
            }
            var body = new Border
            {
                Width = 28 * Math.Max(0.2, hero.Transform.ScaleX),
                Height = 32 * Math.Max(0.2, hero.Transform.ScaleY),
                Background = new SolidColorBrush(bodyColor),
                BorderBrush = Brushes.White,
                BorderThickness = new Thickness(2),
                CornerRadius = new CornerRadius(5)
            };
            Canvas.SetLeft(body, hx - body.Width / 2.0);
            Canvas.SetTop(body, hy - body.Height / 2.0);
            canvas.Children.Add(body);
            return;
        }

        var marioRoot = new Canvas { Width = 28, Height = 36 };

        var cap = new Rectangle { Width = 22, Height = 7, Fill = new SolidColorBrush(Color.FromRgb(239, 68, 68)) };
        Canvas.SetLeft(cap, 3);
        Canvas.SetTop(cap, 2);
        marioRoot.Children.Add(cap);

        var face = new Rectangle { Width = 18, Height = 9, Fill = new SolidColorBrush(Color.FromRgb(254, 215, 170)) };
        Canvas.SetLeft(face, 5);
        Canvas.SetTop(face, 9);
        marioRoot.Children.Add(face);

        var mustache = new Rectangle { Width = 12, Height = 3, Fill = new SolidColorBrush(Color.FromRgb(69, 26, 3)) };
        Canvas.SetLeft(mustache, 8);
        Canvas.SetTop(mustache, 15);
        marioRoot.Children.Add(mustache);

        var shirt = new Rectangle { Width = 20, Height = 8, Fill = new SolidColorBrush(Color.FromRgb(239, 68, 68)) };
        Canvas.SetLeft(shirt, 4);
        Canvas.SetTop(shirt, 18);
        marioRoot.Children.Add(shirt);

        var overalls = new Rectangle { Width = 18, Height = 10, Fill = new SolidColorBrush(Color.FromRgb(37, 99, 235)) };
        Canvas.SetLeft(overalls, 5);
        Canvas.SetTop(overalls, 23);
        marioRoot.Children.Add(overalls);

        var buttonL = new Rectangle { Width = 2, Height = 2, Fill = Brushes.Yellow };
        Canvas.SetLeft(buttonL, 7);
        Canvas.SetTop(buttonL, 24);
        marioRoot.Children.Add(buttonL);

        var buttonR = new Rectangle { Width = 2, Height = 2, Fill = Brushes.Yellow };
        Canvas.SetLeft(buttonR, 19);
        Canvas.SetTop(buttonR, 24);
        marioRoot.Children.Add(buttonR);

        var shoes = new Rectangle { Width = 22, Height = 4, Fill = new SolidColorBrush(Color.FromRgb(120, 53, 15)) };
        Canvas.SetLeft(shoes, 3);
        Canvas.SetTop(shoes, 32);
        marioRoot.Children.Add(shoes);

        Canvas.SetLeft(marioRoot, hx - 14);
        Canvas.SetTop(marioRoot, hy - 18);
        canvas.Children.Add(marioRoot);
    }

    public static void RenderPipe(Canvas canvas, double sx, double sy, float w, float h)
    {
        var pipeRoot = new Canvas { Width = w, Height = h };
        var rim = new Rectangle
        {
            Width = w + 4,
            Height = 16,
            Fill = new SolidColorBrush(Color.FromRgb(34, 197, 94)),
            Stroke = new SolidColorBrush(Color.FromRgb(21, 128, 61)),
            StrokeThickness = 2
        };
        Canvas.SetLeft(rim, -2);
        Canvas.SetTop(rim, 0);
        pipeRoot.Children.Add(rim);

        var body = new Rectangle
        {
            Width = w,
            Height = Math.Max(4, h - 14),
            Fill = new SolidColorBrush(Color.FromRgb(22, 163, 74)),
            Stroke = new SolidColorBrush(Color.FromRgb(21, 128, 61)),
            StrokeThickness = 2
        };
        Canvas.SetLeft(body, 0);
        Canvas.SetTop(body, 14);
        pipeRoot.Children.Add(body);

        Canvas.SetLeft(pipeRoot, sx - w / 2.0);
        Canvas.SetTop(pipeRoot, sy - h / 2.0);
        canvas.Children.Add(pipeRoot);
    }

    public static void RenderQuestionBlock(Canvas canvas, double sx, double sy, float size)
    {
        var block = new Border
        {
            Width = size,
            Height = size,
            Background = new SolidColorBrush(Color.FromRgb(245, 158, 11)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(180, 83, 9)),
            BorderThickness = new Thickness(2),
            CornerRadius = new CornerRadius(3)
        };
        block.Child = new TextBlock
        {
            Text = "?",
            Foreground = Brushes.White,
            FontWeight = FontWeights.Bold,
            FontSize = size * 0.6,
            HorizontalAlignment = HorizontalAlignment.Center,
            VerticalAlignment = VerticalAlignment.Center
        };
        Canvas.SetLeft(block, sx - size / 2.0);
        Canvas.SetTop(block, sy - size / 2.0);
        canvas.Children.Add(block);
    }

    public static void RenderBrickBlock(Canvas canvas, double sx, double sy, float size)
    {
        var block = new Border
        {
            Width = size,
            Height = size,
            Background = new SolidColorBrush(Color.FromRgb(180, 83, 9)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(120, 53, 15)),
            BorderThickness = new Thickness(2)
        };
        Canvas.SetLeft(block, sx - size / 2.0);
        Canvas.SetTop(block, sy - size / 2.0);
        canvas.Children.Add(block);
    }

    public static void RenderCoin(Canvas canvas, double sx, double sy)
    {
        var coin = new Ellipse
        {
            Width = 16,
            Height = 22,
            Fill = new SolidColorBrush(Color.FromRgb(251, 191, 36)),
            Stroke = new SolidColorBrush(Color.FromRgb(217, 119, 6)),
            StrokeThickness = 2
        };
        Canvas.SetLeft(coin, sx - 8);
        Canvas.SetTop(coin, sy - 11);
        canvas.Children.Add(coin);
    }

    public static void RenderGround(Canvas canvas, double sx, double sy, float w, float h)
    {
        var ground = new Canvas { Width = w, Height = h };
        var dirt = new Rectangle { Width = w, Height = h, Fill = new SolidColorBrush(Color.FromRgb(146, 64, 14)) };
        Canvas.SetLeft(dirt, 0);
        Canvas.SetTop(dirt, 0);
        ground.Children.Add(dirt);

        var grass = new Rectangle { Width = w, Height = 6, Fill = new SolidColorBrush(Color.FromRgb(34, 197, 94)) };
        Canvas.SetLeft(grass, 0);
        Canvas.SetTop(grass, 0);
        ground.Children.Add(grass);

        Canvas.SetLeft(ground, sx - w / 2.0);
        Canvas.SetTop(ground, sy - h / 2.0);
        canvas.Children.Add(ground);
    }

    public static void RenderGoomba(Canvas canvas, double sx, double sy)
    {
        var goomba = new Canvas { Width = 26, Height = 26 };
        var head = new Ellipse { Width = 26, Height = 20, Fill = new SolidColorBrush(Color.FromRgb(120, 53, 15)) };
        Canvas.SetLeft(head, 0);
        Canvas.SetTop(head, 0);
        goomba.Children.Add(head);

        var eyeL = new Rectangle { Width = 3, Height = 6, Fill = Brushes.White };
        Canvas.SetLeft(eyeL, 6);
        Canvas.SetTop(eyeL, 6);
        goomba.Children.Add(eyeL);

        var eyeR = new Rectangle { Width = 3, Height = 6, Fill = Brushes.White };
        Canvas.SetLeft(eyeR, 17);
        Canvas.SetTop(eyeR, 6);
        goomba.Children.Add(eyeR);

        Canvas.SetLeft(goomba, sx - 13);
        Canvas.SetTop(goomba, sy - 13);
        canvas.Children.Add(goomba);
    }
}
