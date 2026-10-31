using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Views;

public partial class AnimatorGraphView : UserControl
{
    private readonly AnimatorMachine _machine = AnimatorMachine.CreateDefault();
    private AnimatorState? _selectedState, _draggingState;
    private Point _dragStartMouse, _dragStartStatePos;
    private Entity? _boundEntity;
    private float _simSpeed, _lastPosX, _lastPosY;
    private bool _simGrounded = true, _suppressInspectorEvents;

    public AnimatorGraphView()
    {
        InitializeComponent();
        Loaded += (_, _) => { SyncFromEntity((DataContext as ViewModels.MainViewModel)?.SelectedEntity); RedrawGraph(); };
        SizeChanged += (_, _) => RedrawGraph();
        SelectState(_machine.States.FirstOrDefault(s => s.IsDefault));
    }

    public void RedrawGraph()
    {
        if (GraphCanvas == null) return;
        GraphCanvas.Children.Clear();
        DrawGridBackground();

        foreach (var trans in _machine.Transitions)
        {
            var src = _machine.States.FirstOrDefault(s => s.Name == trans.SourceName);
            var tgt = _machine.States.FirstOrDefault(s => s.Name == trans.TargetName);
            if (src != null && tgt != null) DrawTransitionArrow(src, tgt, trans);
        }

        foreach (var state in _machine.States) DrawStateCard(state);
    }

    private void DrawGridBackground()
    {
        var brush = new SolidColorBrush(Color.FromArgb(15, 255, 255, 255));
        for (double x = 0; x < 2000; x += 30)
            GraphCanvas.Children.Add(new Line { X1 = x, Y1 = 0, X2 = x, Y2 = 2000, Stroke = brush, StrokeThickness = 1 });
        for (double y = 0; y < 2000; y += 30)
            GraphCanvas.Children.Add(new Line { X1 = 0, Y1 = y, X2 = 2000, Y2 = y, Stroke = brush, StrokeThickness = 1 });
    }

    private void DrawTransitionArrow(AnimatorState src, AnimatorState tgt, AnimatorTransition trans)
    {
        double x1 = src.X + 70, y1 = src.Y + 30, x2 = tgt.X + 70, y2 = tgt.Y + 30;
        double mx = (x1 + x2) / 2.0, my = (y1 + y2) / 2.0;
        var geom = new PathGeometry();
        var fig = new PathFigure { StartPoint = new Point(x1, y1) };
        fig.Segments.Add(new QuadraticBezierSegment(new Point(mx, my - 20), new Point(x2, y2), true));
        geom.Figures.Add(fig);

        GraphCanvas.Children.Add(new System.Windows.Shapes.Path
        {
            Data = geom,
            Stroke = new SolidColorBrush(Color.FromRgb(100, 116, 139)),
            StrokeThickness = 2,
            IsHitTestVisible = false
        });

        var badge = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(220, 20, 20, 20)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(51, 65, 85)),
            BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(3),
            Padding = new Thickness(4, 1, 4, 1),
            Child = new TextBlock { Text = $"{trans.ParamName} {trans.Operator} {trans.Value:F1}", FontSize = 9, Foreground = new SolidColorBrush(Color.FromRgb(148, 163, 184)) },
            IsHitTestVisible = false
        };
        Canvas.SetLeft(badge, mx - 30);
        Canvas.SetTop(badge, my - 25);
        GraphCanvas.Children.Add(badge);
    }

    private void DrawStateCard(AnimatorState state)
    {
        bool isSel = (state == _selectedState);
        var border = new Border
        {
            Width = 140,
            Height = 60,
            Background = state.IsActive ? new SolidColorBrush(Color.FromRgb(30, 58, 138)) : new SolidColorBrush(Color.FromRgb(35, 35, 38)),
            BorderBrush = isSel ? new SolidColorBrush(Color.FromRgb(56, 189, 248)) : (state.IsDefault ? new SolidColorBrush(Color.FromRgb(245, 158, 11)) : new SolidColorBrush(Color.FromRgb(55, 65, 81))),
            BorderThickness = new Thickness(isSel ? 2 : 1),
            CornerRadius = new CornerRadius(4),
            Cursor = Cursors.Hand
        };

        var sp = new StackPanel { Margin = new Thickness(8, 6, 8, 6) };
        var titleRow = new Grid();
        titleRow.Children.Add(new TextBlock { Text = state.Name, FontWeight = FontWeights.Bold, Foreground = Brushes.White, FontSize = 12 });
        if (state.IsDefault)
            titleRow.Children.Add(new TextBlock { Text = "ENTRY", Foreground = new SolidColorBrush(Color.FromRgb(245, 158, 11)), FontWeight = FontWeights.Bold, FontSize = 9, HorizontalAlignment = HorizontalAlignment.Right });
        sp.Children.Add(titleRow);
        sp.Children.Add(new TextBlock { Text = state.ClipName, Foreground = new SolidColorBrush(Color.FromRgb(156, 163, 175)), FontSize = 10, Margin = new Thickness(0, 4, 0, 0) });
        border.Child = sp;

        border.MouseLeftButtonDown += (_, e) =>
        {
            _draggingState = state;
            _dragStartMouse = e.GetPosition(GraphCanvas);
            _dragStartStatePos = new Point(state.X, state.Y);
            SelectState(state);
            e.Handled = true;
        };

        Canvas.SetLeft(border, state.X);
        Canvas.SetTop(border, state.Y);
        GraphCanvas.Children.Add(border);
    }

    private void SelectState(AnimatorState? state)
    {
        _selectedState = state;
        if (state == null || TxtStateName == null) { RedrawGraph(); return; }
        _suppressInspectorEvents = true;
        TxtStateName.Text = state.Name;
        TxtStateClip.Text = state.ClipName;
        TxtStateSpeed.Text = state.Speed.ToString("F2");
        ChkStateLoop.IsChecked = state.IsLooping;
        ChkStateDefault.IsChecked = state.IsDefault;
        _suppressInspectorEvents = false;
        RedrawGraph();
    }

    private void OnCanvasMouseMove(object sender, MouseEventArgs e)
    {
        if (_draggingState != null && e.LeftButton == MouseButtonState.Pressed)
        {
            Point cur = e.GetPosition(GraphCanvas);
            _draggingState.X = Math.Max(0, _dragStartStatePos.X + (cur.X - _dragStartMouse.X));
            _draggingState.Y = Math.Max(0, _dragStartStatePos.Y + (cur.Y - _dragStartMouse.Y));
            RedrawGraph();
        }
    }

    private void OnCanvasMouseUp(object sender, MouseButtonEventArgs e)
    {
        if (_draggingState != null) { _draggingState = null; PersistMachine(); }
    }

    private void OnAddStateClick(object sender, RoutedEventArgs e)
    {
        int count = _machine.States.Count;
        var newState = new AnimatorState { Name = $"State_{count}", ClipName = "anim.clip", X = 200 + count * 20, Y = 100 + count * 20 };
        _machine.States.Add(newState);
        SelectState(newState);
        PersistMachine();
    }

    private void OnTriggerAttackClick(object sender, RoutedEventArgs e)
    {
        SetActiveState("Attack"); TxtParamAttack.Text = "True";
        _ = Task.Run(async () => { await Task.Delay(800); Dispatcher.Invoke(() => { TxtParamAttack.Text = "False"; SetActiveState(_simSpeed > 0.1f ? "Walk" : "Idle"); }); });
    }

    private void OnToggleWalkClick(object sender, RoutedEventArgs e)
    {
        _simSpeed = (_simSpeed > 0.1f) ? 0.0f : 1.0f; TxtParamSpeed.Text = _simSpeed.ToString("F2");
        if (_simGrounded) SetActiveState(_simSpeed > 0.1f ? "Walk" : "Idle");
    }

    private void OnTriggerJumpClick(object sender, RoutedEventArgs e)
    {
        _simGrounded = false; TxtParamGrounded.Text = "False"; SetActiveState("Jump");
        _ = Task.Run(async () => { await Task.Delay(1000); Dispatcher.Invoke(() => { _simGrounded = true; TxtParamGrounded.Text = "True"; SetActiveState(_simSpeed > 0.1f ? "Walk" : "Idle"); }); });
    }

    private void SetActiveState(string name)
    {
        foreach (var s in _machine.States) s.IsActive = (s.Name == name);
        if (_machine.States.FirstOrDefault(s => s.IsActive) is { } active && DataContext is ViewModels.MainViewModel vm && vm.SelectedEntity?.GetComponent<AnimationComponent>() is AnimationComponent anim)
        {
            anim.ClipName = active.ClipName; anim.PlaybackSpeed = active.Speed; anim.Loop = active.IsLooping;
            vm.ActiveScene.IsDirty = true; Services.HostSyncService.SyncTransform(vm.Host, vm.SelectedEntity);
        }
        PersistMachine(); RedrawGraph();
    }

    public void SyncFromEntity(Entity? entity)
    {
        if (_boundEntity != null) _boundEntity.Transform.PropertyChanged -= OnEntityTransformChanged;
        _boundEntity = entity;
        if (_boundEntity != null)
        {
            _lastPosX = _boundEntity.Transform.PositionX; _lastPosY = _boundEntity.Transform.PositionY;
            _boundEntity.Transform.PropertyChanged += OnEntityTransformChanged;
        }
        if (DataContext is ViewModels.MainViewModel vm) _machine.LoadForEntity(vm.WorkspaceRoot, entity?.Name);

        float spd = entity?.GetComponent<EnemyComponent>()?.MoveSpeed ?? (entity?.GetComponent<AnimationComponent>()?.PlaybackSpeed ?? 0.0f);
        _simSpeed = spd > 10.0f ? 1.0f : Math.Clamp(spd, 0.0f, 5.0f);
        if (TxtParamSpeed != null) TxtParamSpeed.Text = _simSpeed.ToString("F2");

        if (entity?.GetComponent<AnimationComponent>() is AnimationComponent anim)
        {
            var matched = _machine.States.FirstOrDefault(s => s.ClipName == anim.ClipName || s.Name.Equals(anim.ClipName, StringComparison.OrdinalIgnoreCase))
                ?? _machine.States.FirstOrDefault(s => s.IsDefault) ?? _machine.States.FirstOrDefault();
            if (matched != null)
            {
                matched.ClipName = anim.ClipName; matched.Speed = anim.PlaybackSpeed; matched.IsLooping = anim.Loop;
                foreach (var s in _machine.States) s.IsActive = (s == matched);
                SelectState(matched); return;
            }
        }
        else if (entity != null)
        {
            string target = _simSpeed > 0.1f ? "Walk" : "Idle";
            foreach (var s in _machine.States) s.IsActive = s.Name.Equals(target, StringComparison.OrdinalIgnoreCase);
            SelectState(_machine.States.FirstOrDefault(s => s.IsActive) ?? _machine.States.FirstOrDefault()); return;
        }
        foreach (var s in _machine.States) s.IsActive = s.IsDefault;
        SelectState(_machine.States.FirstOrDefault(s => s.IsDefault));
    }

    private void OnEntityTransformChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (!IsVisible || _boundEntity == null || (DataContext as ViewModels.MainViewModel)?.IsPlayingInEditor != true) return;
        float dx = MathF.Abs(_boundEntity.Transform.PositionX - _lastPosX), dy = MathF.Abs(_boundEntity.Transform.PositionY - _lastPosY);
        _lastPosX = _boundEntity.Transform.PositionX; _lastPosY = _boundEntity.Transform.PositionY;
        _simSpeed = Math.Clamp(dx * 15.0f, 0.0f, 5.0f); _simGrounded = dy < 0.25f;
        if (TxtParamSpeed != null) TxtParamSpeed.Text = _simSpeed.ToString("F2");
        if (TxtParamGrounded != null) TxtParamGrounded.Text = _simGrounded ? "True" : "False";
        string target = !_simGrounded ? "Jump" : (_simSpeed > 0.1f ? "Walk" : "Idle");
        foreach (var s in _machine.States) s.IsActive = s.Name.Equals(target, StringComparison.OrdinalIgnoreCase);
        RedrawGraph();
    }

    private void SyncSelectedStateToEntity()
    {
        if (_suppressInspectorEvents || _selectedState == null) return;
        if (DataContext is ViewModels.MainViewModel vm && vm.SelectedEntity?.GetComponent<AnimationComponent>() is AnimationComponent anim)
        {
            anim.ClipName = _selectedState.ClipName; anim.PlaybackSpeed = _selectedState.Speed; anim.Loop = _selectedState.IsLooping;
            vm.ActiveScene.IsDirty = true; Services.HostSyncService.SyncTransform(vm.Host, vm.SelectedEntity);
        }
        PersistMachine();
    }

    private void PersistMachine() { if (DataContext is ViewModels.MainViewModel vm) { _machine.SaveForEntity(vm.WorkspaceRoot, vm.SelectedEntity?.Name); vm.ActiveScene.IsDirty = true; } }
    private void OnStateNameChanged(object sender, TextChangedEventArgs e) { if (!_suppressInspectorEvents && _selectedState != null) { _selectedState.Name = TxtStateName.Text; PersistMachine(); RedrawGraph(); } }
    private void OnStateClipChanged(object sender, TextChangedEventArgs e) { if (!_suppressInspectorEvents && _selectedState != null) { _selectedState.ClipName = TxtStateClip.Text; SyncSelectedStateToEntity(); RedrawGraph(); } }
    private void OnStateSpeedChanged(object sender, TextChangedEventArgs e) { if (!_suppressInspectorEvents && _selectedState != null && float.TryParse(TxtStateSpeed.Text, out float sp)) { _selectedState.Speed = sp; SyncSelectedStateToEntity(); } }
    private void OnStateLoopChanged(object sender, RoutedEventArgs e) { if (!_suppressInspectorEvents && _selectedState != null) { _selectedState.IsLooping = (ChkStateLoop.IsChecked == true); SyncSelectedStateToEntity(); } }
    private void OnStateDefaultChanged(object sender, RoutedEventArgs e) { if (!_suppressInspectorEvents && _selectedState != null) { foreach (var s in _machine.States) s.IsDefault = (s == _selectedState && ChkStateDefault.IsChecked == true); PersistMachine(); RedrawGraph(); } }
}
