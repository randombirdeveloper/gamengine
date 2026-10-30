using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public static class ParticleRenderer
{
    public static void DrawParticles(Canvas canvas, MainViewModel vm, double width, double height)
    {
        double cx = width / 2.0 - vm.CameraX * vm.CameraZoom;
        double cy = height / 2.0 + vm.CameraY * vm.CameraZoom;

        foreach (var ent in vm.ActiveScene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible) continue;
            var part = ent.GetComponent<ParticleComponent>();
            if (part == null) continue;

            part.StepSimulation(0.016f);

            double rootX = cx + ent.Transform.PositionX * vm.CameraZoom;
            double rootY = cy - ent.Transform.PositionY * vm.CameraZoom;

            var brush = new SolidColorBrush(Color.FromRgb(249, 115, 22));

            foreach (var p in part.Particles)
            {
                double px = rootX + p.X * vm.CameraZoom;
                double py = rootY - p.Y * vm.CameraZoom;
                double sz = Math.Max(2.0, p.Size * vm.CameraZoom);

                var el = new Ellipse
                {
                    Width = sz,
                    Height = sz,
                    Fill = brush,
                    IsHitTestVisible = false
                };
                Canvas.SetLeft(el, px - sz / 2.0);
                Canvas.SetTop(el, py - sz / 2.0);
                canvas.Children.Add(el);
            }
        }
    }
}
