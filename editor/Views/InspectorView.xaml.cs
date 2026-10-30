using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;

namespace GameEngine.Editor.Views;

public partial class InspectorView : UserControl
{
    private MainViewModel? ViewModel => DataContext as MainViewModel;

    public InspectorView()
    {
        InitializeComponent();
        DataContextChanged += (_, _) => OnEntityChanged();
    }

    private void NotifyTransformChanged()
    {
        if (ViewModel != null)
        {
            ViewModel.ActiveScene.IsDirty = true;
            if (ViewModel.SelectedEntity != null)
            {
                ViewModel.LiveSync.SendTransform(ViewModel.SelectedEntity);
            }
            if (Application.Current?.MainWindow is MainWindow mw)
            {
                mw.ViewportPanel.Redraw();
            }
        }
    }

    public void OnEntityChanged()
    {
        TransformPanel.Children.Clear();
        DynamicComponentsPanel.Children.Clear();
        if (ViewModel?.SelectedEntity == null)
        {
            EmptyInspectorBorder.Visibility = Visibility.Visible;
            ContentScrollViewer.Visibility = Visibility.Collapsed;
            return;
        }

        EmptyInspectorBorder.Visibility = Visibility.Collapsed;
        ContentScrollViewer.Visibility = Visibility.Visible;

        var t = ViewModel.SelectedEntity.Transform;
        TransformPanel.Children.Add(CreateVector3Row("Position", () => t.PositionX, v => t.PositionX = v,
            () => t.PositionY, v => t.PositionY = v, () => t.PositionZ, v => t.PositionZ = v));
        TransformPanel.Children.Add(CreateVector3Row("Rotation", () => t.RotationX, v => t.RotationX = v,
            () => t.RotationY, v => t.RotationY = v, () => t.RotationZ, v => t.RotationZ = v));
        TransformPanel.Children.Add(CreateVector3Row("Scale", () => t.ScaleX, v => t.ScaleX = v,
            () => t.ScaleY, v => t.ScaleY = v, () => t.ScaleZ, v => t.ScaleZ = v));

        foreach (var c in ViewModel.SelectedEntity.Components)
        {
            if (c is TransformComponent) continue;
            var box = new Border
            {
                Background = new SolidColorBrush(Color.FromRgb(36, 36, 36)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(51, 51, 51)),
                BorderThickness = new Thickness(1),
                CornerRadius = new CornerRadius(4),
                Margin = new Thickness(0, 0, 0, 8)
            };
            var headerGrid = new Grid { Background = new SolidColorBrush(Color.FromRgb(32, 32, 32)), Height = 24 };
            var title = new TextBlock { Text = c.TypeName, FontWeight = FontWeights.SemiBold, Foreground = Brushes.White, Margin = new Thickness(6, 4, 0, 0) };
            headerGrid.Children.Add(title);

            var sp = new StackPanel();
            sp.Children.Add(headerGrid);
            sp.Children.Add(ComponentEditorBuilder.BuildEditor(c, ViewModel.SelectedEntity,
                onRemoved: () =>
                {
                    OnEntityChanged();
                    NotifyTransformChanged();
                },
                onModified: () =>
                {
                    NotifyTransformChanged();
                }));
            box.Child = sp;

            DynamicComponentsPanel.Children.Add(box);
        }
    }

    private Grid CreateVector3Row(string label, Func<float> getX, Action<float> setX,
        Func<float> getY, Action<float> setY, Func<float> getZ, Action<float> setZ)
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(56) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        var lbl = new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(190, 190, 190)), VerticalAlignment = VerticalAlignment.Center, FontSize = 10 };
        Grid.SetColumn(lbl, 0);
        grid.Children.Add(lbl);

        var pX = CreateAxisBox("X", Color.FromRgb(248, 113, 113), getX(), setX);
        Grid.SetColumn(pX, 1);
        grid.Children.Add(pX);

        var pY = CreateAxisBox("Y", Color.FromRgb(52, 211, 153), getY(), setY);
        Grid.SetColumn(pY, 2);
        grid.Children.Add(pY);

        var pZ = CreateAxisBox("Z", Color.FromRgb(96, 165, 250), getZ(), setZ);
        Grid.SetColumn(pZ, 3);
        grid.Children.Add(pZ);

        return grid;
    }

    private Border CreateAxisBox(string axis, Color axisCol, float initial, Action<float> setter)
    {
        var border = new Border
        {
            Background = new SolidColorBrush(Color.FromRgb(24, 24, 24)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(56, 56, 56)),
            BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(3),
            Margin = new Thickness(1, 0, 1, 0)
        };
        var g = new Grid();
        g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(16) });
        g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        var axText = new TextBlock
        {
            Text = axis,
            Foreground = new SolidColorBrush(axisCol),
            FontWeight = FontWeights.Bold,
            FontSize = 9,
            HorizontalAlignment = HorizontalAlignment.Center,
            VerticalAlignment = VerticalAlignment.Center
        };
        Grid.SetColumn(axText, 0);
        g.Children.Add(axText);

        var tb = new TextBox
        {
            Text = initial.ToString("F2"),
            Background = Brushes.Transparent,
            Foreground = Brushes.White,
            BorderThickness = new Thickness(0),
            TextAlignment = TextAlignment.Right,
            Padding = new Thickness(2, 1, 3, 1),
            FontSize = 10
        };
        Action apply = () =>
        {
            if (float.TryParse(tb.Text, out float val))
            {
                setter(val);
                NotifyTransformChanged();
            }
        };
        tb.LostFocus += (_, _) => apply();
        tb.KeyDown += (_, ke) =>
        {
            if (ke.Key == Key.Enter)
            {
                apply();
                tb.MoveFocus(new TraversalRequest(FocusNavigationDirection.Next));
            }
        };
        Grid.SetColumn(tb, 1);
        g.Children.Add(tb);

        border.Child = g;
        return border;
    }

    private void OnResetTransformClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null)
        {
            var t = ViewModel.SelectedEntity.Transform;
            t.PositionX = 0; t.PositionY = 0; t.PositionZ = 0;
            t.RotationX = 0; t.RotationY = 0; t.RotationZ = 0;
            t.ScaleX = 1; t.ScaleY = 1; t.ScaleZ = 1;
            OnEntityChanged();
            NotifyTransformChanged();
        }
    }

    private void OnAddComponentClick(object sender, RoutedEventArgs e)
    {
        if (sender is Button btn && btn.ContextMenu != null)
        {
            btn.ContextMenu.PlacementTarget = btn;
            btn.ContextMenu.IsOpen = true;
        }
    }

    private void AddComponentIfMissing<T>(Func<T> factory) where T : Component
    {
        if (ViewModel?.SelectedEntity != null && !ViewModel.SelectedEntity.HasComponent<T>())
        {
            ViewModel.SelectedEntity.Components.Add(factory());
            OnEntityChanged();
            NotifyTransformChanged();
        }
    }

    private void OnAddSpriteRendererClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new SpriteRendererComponent());
    private void OnAddColliderClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new ColliderComponent());
    private void OnAddRigidbodyClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new RigidbodyComponent());
    private void OnAddLightClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new LightComponent());
    private void OnAddCameraClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new CameraComponent());
    private void OnAddAudioClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new AudioSourceComponent());
    private void OnAddScriptClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new ScriptComponent());
    private void OnAddAnimationClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new AnimationComponent());
    private void OnAddParticleClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new ParticleComponent());
    private void OnAddMaterialClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new MaterialComponent());
    private void OnAddNavGridClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new NavGridComponent());
}
