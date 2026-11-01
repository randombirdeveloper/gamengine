using System.Windows;
using System.Windows.Media;

namespace GameEngine.Editor.Views;

public sealed class FpsViewportSurface : FrameworkElement
{
    private readonly DrawingVisual _visual = new();

    public FpsViewportSurface()
    {
        AddVisualChild(_visual);
        AddLogicalChild(_visual);
        Focusable = true;
        ClipToBounds = true;
    }

    protected override int VisualChildrenCount => 1;

    protected override Visual GetVisualChild(int index) => _visual;

    public DrawingContext RenderOpen() => _visual.RenderOpen();

    public void Clear()
    {
        using var dc = _visual.RenderOpen();
    }
}
