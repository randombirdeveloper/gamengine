using System.ComponentModel;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using GameEngine.Editor.Models;
using GameEngine.Editor.ViewModels;
using Component = GameEngine.Editor.Models.Component;

namespace GameEngine.Editor.Views;

public partial class InspectorView : UserControl
{
    private MainViewModel? ViewModel => DataContext as MainViewModel;
    private Entity? _subscribedEntity;

    public InspectorView()
    {
        InitializeComponent();
        DataContextChanged += (_, _) => OnEntityChanged();
    }

    public static bool TryParseFloatInvariant(string? text, out float value)
    {
        value = 0f;
        if (string.IsNullOrWhiteSpace(text)) return false;
        string normalized = text.Trim().Replace(',', '.');
        if (normalized is "-" or "." or "-.") return false;
        return float.TryParse(normalized, System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out value);
    }

    private void NotifyTransformChanged()
    {
        if (ViewModel != null)
        {
            ViewModel.ActiveScene.IsDirty = true;
            if (ViewModel.SelectedEntity != null)
            {
                Services.HostSyncService.SyncTransform(ViewModel.Host, ViewModel.SelectedEntity);
                ViewModel.LiveSync.SendTransform(ViewModel.SelectedEntity);
            }
            if (Application.Current?.MainWindow is MainWindow mw)
            {
                mw.ViewportPanel.Redraw();
            }
        }
    }

    private void OnSelectedEntityPropChanged(object? sender, PropertyChangedEventArgs e)
    {
        if (ViewModel?.IsPlayingInEditor == true) return;
        NotifyTransformChanged();
    }

    public void OnEntityChanged()
    {
        if (_subscribedEntity != null)
        {
            _subscribedEntity.PropertyChanged -= OnSelectedEntityPropChanged;
            _subscribedEntity = null;
        }
        TransformPanel.Children.Clear();
        DynamicComponentsPanel.Children.Clear();
        if (ViewModel?.SelectedEntity == null)
        {
            EmptyInspectorBorder.Visibility = Visibility.Visible;
            ContentScrollViewer.Visibility = Visibility.Collapsed;
            return;
        }

        _subscribedEntity = ViewModel.SelectedEntity;
        _subscribedEntity.PropertyChanged += OnSelectedEntityPropChanged;

        EmptyInspectorBorder.Visibility = Visibility.Collapsed;
        ContentScrollViewer.Visibility = Visibility.Visible;

        var t = ViewModel.SelectedEntity.Transform;
        TransformPanel.Children.Add(CreateVector3Row("Position", t,
            nameof(t.PositionX), () => t.PositionX, v => t.PositionX = v,
            nameof(t.PositionY), () => t.PositionY, v => t.PositionY = v,
            nameof(t.PositionZ), () => t.PositionZ, v => t.PositionZ = v));
        TransformPanel.Children.Add(CreateVector3Row("Rotation", t,
            nameof(t.RotationX), () => t.RotationX, v => t.RotationX = v,
            nameof(t.RotationY), () => t.RotationY, v => t.RotationY = v,
            nameof(t.RotationZ), () => t.RotationZ, v => t.RotationZ = v));
        TransformPanel.Children.Add(CreateVector3Row("Scale", t,
            nameof(t.ScaleX), () => t.ScaleX, v => t.ScaleX = v,
            nameof(t.ScaleY), () => t.ScaleY, v => t.ScaleY = v,
            nameof(t.ScaleZ), () => t.ScaleZ, v => t.ScaleZ = v));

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

    private Grid CreateVector3Row(string label, TransformComponent t,
        string propX, Func<float> getX, Action<float> setX,
        string propY, Func<float> getY, Action<float> setY,
        string propZ, Func<float> getZ, Action<float> setZ)
    {
        var grid = new Grid { Margin = new Thickness(0, 2, 0, 2) };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(56) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        var lbl = new TextBlock { Text = label, Foreground = new SolidColorBrush(Color.FromRgb(190, 190, 190)), VerticalAlignment = VerticalAlignment.Center, FontSize = 10 };
        Grid.SetColumn(lbl, 0);
        grid.Children.Add(lbl);

        var pX = CreateAxisBox("X", Color.FromRgb(248, 113, 113), getX, setX, t, propX);
        Grid.SetColumn(pX, 1);
        grid.Children.Add(pX);

        var pY = CreateAxisBox("Y", Color.FromRgb(52, 211, 153), getY, setY, t, propY);
        Grid.SetColumn(pY, 2);
        grid.Children.Add(pY);

        var pZ = CreateAxisBox("Z", Color.FromRgb(96, 165, 250), getZ, setZ, t, propZ);
        Grid.SetColumn(pZ, 3);
        grid.Children.Add(pZ);

        return grid;
    }

    private Border CreateAxisBox(string axis, Color axisCol, Func<float> getter, Action<float> setter, INotifyPropertyChanged source, string propName)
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
            Text = getter().ToString("0.##", System.Globalization.CultureInfo.InvariantCulture),
            Background = Brushes.Transparent,
            Foreground = Brushes.White,
            BorderThickness = new Thickness(0),
            TextAlignment = TextAlignment.Right,
            Padding = new Thickness(2, 1, 3, 1),
            FontSize = 10
        };
        bool suppress = false;
        PropertyChangedEventHandler syncHandler = (_, pe) =>
        {
            if (pe.PropertyName == propName && !tb.IsKeyboardFocused && ViewModel?.IsPlayingInEditor != true)
            {
                float raw = getter();
                string txt = (MathF.Abs(raw) < 0.0005f ? 0f : raw).ToString("0.##", System.Globalization.CultureInfo.InvariantCulture);
                if (tb.Text != txt) { suppress = true; tb.Text = txt; suppress = false; }
            }
        };
        source.PropertyChanged += syncHandler;
        tb.Unloaded += (_, _) => source.PropertyChanged -= syncHandler;

        Action apply = () =>
        {
            if (suppress) return;
            if (TryParseFloatInvariant(tb.Text, out float val))
            {
                setter(val);
                NotifyTransformChanged();
            }
        };
        tb.TextChanged += (_, _) => apply();
        tb.LostFocus += (_, _) =>
        {
            apply();
            suppress = true;
            tb.Text = getter().ToString("0.##", System.Globalization.CultureInfo.InvariantCulture);
            suppress = false;
        };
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
    private void OnAddTilemapClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new TilemapComponent());
    private void OnAddCameraFollowClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new CameraFollowComponent());
    private void OnAddEnemyClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new EnemyComponent());
    private void OnAddChestClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new ChestComponent());
    private void OnAddDestructibleWallClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new DestructibleWallComponent());
    private void OnAddGoldPickupClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new GoldPickupComponent());
    private void OnAddBowClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new BowComponent());
    private void OnAddArmorClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new ArmorComponent());
    private void OnAddMesh3DClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new Mesh3DComponent());
    private void OnAddMaterial3DClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new Material3DComponent());
    private void OnAddIkClick(object sender, RoutedEventArgs e) => AddComponentIfMissing(() => new InverseKinematicsComponent());
}
