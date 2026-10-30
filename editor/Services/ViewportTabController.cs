using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;

namespace GameEngine.Editor.Services;

public static class ViewportTabController
{
    private static readonly SolidColorBrush ActiveBg = new(Color.FromRgb(44, 44, 48));
    private static readonly SolidColorBrush ActiveBorder = new(Color.FromRgb(33, 150, 243));
    private static readonly SolidColorBrush InactiveText = new(Color.FromRgb(160, 160, 160));
    private static readonly Thickness ActiveThickness = new(0, 2, 0, 0);
    private static readonly Thickness ZeroThickness = new(0);

    public static void ApplyTabStyle(Button sceneButton, Button gameButton, bool isScene)
    {
        StyleButton(sceneButton, isScene);
        StyleButton(gameButton, !isScene);
    }

    private static void StyleButton(Button button, bool isActive)
    {
        button.Background = isActive ? ActiveBg : Brushes.Transparent;
        button.Foreground = isActive ? Brushes.White : InactiveText;
        button.FontWeight = isActive ? FontWeights.SemiBold : FontWeights.Normal;
        button.BorderBrush = isActive ? ActiveBorder : Brushes.Transparent;
        button.BorderThickness = isActive ? ActiveThickness : ZeroThickness;
    }
}
