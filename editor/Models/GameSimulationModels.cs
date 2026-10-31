using System.Windows.Media;

namespace GameEngine.Editor.Models;

public sealed class SimArrow
{
    public float X { get; set; }
    public float Y { get; set; }
    public float Vx { get; set; }
    public float Vy { get; set; }
    public float Life { get; set; } = 2.0f;
    public int Damage { get; set; } = 20;
    public bool IsPlayer { get; set; }
}

public sealed class SimFloatText
{
    public float X { get; set; }
    public float Y { get; set; }
    public float Life { get; set; } = 1.0f;
    public string Text { get; set; } = "";
    public Brush Color { get; set; } = Brushes.White;
}
