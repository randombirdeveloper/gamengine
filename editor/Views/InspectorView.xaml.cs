using System.Windows;
using System.Windows.Controls;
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

    public void OnEntityChanged()
    {
        TransformPanel.Children.Clear();
        DynamicComponentsPanel.Children.Clear();
        if (ViewModel?.SelectedEntity == null) return;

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
            var exp = new Expander
            {
                Header = c.TypeName,
                IsExpanded = true,
                Background = new SolidColorBrush(Color.FromRgb(45, 45, 48)),
                Foreground = new SolidColorBrush(Color.FromRgb(206, 145, 120)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(63, 63, 70)),
                Margin = new Thickness(0, 0, 0, 8),
                Content = ComponentEditorBuilder.BuildEditor(c, ViewModel.SelectedEntity)
            };
            DynamicComponentsPanel.Children.Add(exp);
        }
    }

    private static Grid CreateVector3Row(string label, Func<float> getX, Action<float> setX,
        Func<float> getY, Action<float> setY, Func<float> getZ, Action<float> setZ)
    {
        var grid = new Grid { Margin = new Thickness(6, 3, 6, 3) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(60) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        var lbl = new TextBlock { Text = label, Foreground = Brushes.Gray, VerticalAlignment = VerticalAlignment.Center };
        Grid.SetColumn(lbl, 0);
        grid.Children.Add(lbl);

        var tbX = CreateFloatBox(getX(), setX, Brushes.IndianRed);
        Grid.SetColumn(tbX, 1);
        grid.Children.Add(tbX);

        var tbY = CreateFloatBox(getY(), setY, Brushes.LightGreen);
        Grid.SetColumn(tbY, 2);
        grid.Children.Add(tbY);

        var tbZ = CreateFloatBox(getZ(), setZ, Brushes.LightSkyBlue);
        Grid.SetColumn(tbZ, 3);
        grid.Children.Add(tbZ);

        return grid;
    }

    private static TextBox CreateFloatBox(float initial, Action<float> setter, Brush borderBrush)
    {
        var tb = new TextBox
        {
            Text = initial.ToString("F2"),
            Background = new SolidColorBrush(Color.FromRgb(30, 30, 30)),
            Foreground = Brushes.White,
            BorderBrush = borderBrush,
            Padding = new Thickness(4, 2, 4, 2),
            Margin = new Thickness(2, 0, 2, 0)
        };
        tb.LostFocus += (_, _) => { if (float.TryParse(tb.Text, out float val)) setter(val); };
        return tb;
    }

    private void OnAddComponentClick(object sender, RoutedEventArgs e)
    {
        if (sender is Button btn && btn.ContextMenu != null)
        {
            btn.ContextMenu.PlacementTarget = btn;
            btn.ContextMenu.IsOpen = true;
        }
    }

    private void OnAddSpriteRendererClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null && !ViewModel.SelectedEntity.HasComponent<SpriteRendererComponent>())
        {
            ViewModel.SelectedEntity.Components.Add(new SpriteRendererComponent());
            OnEntityChanged();
        }
    }

    private void OnAddColliderClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null && !ViewModel.SelectedEntity.HasComponent<ColliderComponent>())
        {
            ViewModel.SelectedEntity.Components.Add(new ColliderComponent());
            OnEntityChanged();
        }
    }

    private void OnAddRigidbodyClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null && !ViewModel.SelectedEntity.HasComponent<RigidbodyComponent>())
        {
            ViewModel.SelectedEntity.Components.Add(new RigidbodyComponent());
            OnEntityChanged();
        }
    }

    private void OnAddLightClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null && !ViewModel.SelectedEntity.HasComponent<LightComponent>())
        {
            ViewModel.SelectedEntity.Components.Add(new LightComponent());
            OnEntityChanged();
        }
    }

    private void OnAddCameraClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null && !ViewModel.SelectedEntity.HasComponent<CameraComponent>())
        {
            ViewModel.SelectedEntity.Components.Add(new CameraComponent());
            OnEntityChanged();
        }
    }

    private void OnAddAudioClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null && !ViewModel.SelectedEntity.HasComponent<AudioSourceComponent>())
        {
            ViewModel.SelectedEntity.Components.Add(new AudioSourceComponent());
            OnEntityChanged();
        }
    }

    private void OnAddScriptClick(object sender, RoutedEventArgs e)
    {
        if (ViewModel?.SelectedEntity != null && !ViewModel.SelectedEntity.HasComponent<ScriptComponent>())
        {
            ViewModel.SelectedEntity.Components.Add(new ScriptComponent());
            OnEntityChanged();
        }
    }
}
