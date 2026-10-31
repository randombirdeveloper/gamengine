using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Views;

public partial class AiStateMachineView : UserControl
{
    private readonly AiStateMachine _stateMachine = AiStateMachine.CreateDungeonDefault();
    private string _currentActive = "Idle";
    private EnemyComponent? _boundEnemy;
    private string _boundEntityName = "";
    private AiStateNode? _draggingNode;
    private Point _dragStartMouse;
    private Point _dragStartNodePos;

    public AiStateMachineView()
    {
        InitializeComponent();
        Loaded += (_, _) => RedrawGraph();
        SizeChanged += (_, _) => RedrawGraph();
        MouseMove += OnCanvasMouseMove;
        MouseLeftButtonUp += (_, _) => _draggingNode = null;
    }

    public void SyncFromEntity(Entity? entity)
    {
        if (_boundEnemy != null) _boundEnemy.PropertyChanged -= OnBoundEnemyPropertyChanged;
        _boundEnemy = entity?.GetComponent<EnemyComponent>();
        _boundEntityName = entity?.Name ?? "";
        if (_boundEnemy != null)
        {
            _boundEnemy.PropertyChanged += OnBoundEnemyPropertyChanged;
            _currentActive = !string.IsNullOrWhiteSpace(_boundEnemy.AiState)
                ? _boundEnemy.AiState
                : (_boundEnemy.MoveSpeed >= 100.0f ? "Chase" : (_boundEnemy.MoveSpeed >= 50.0f ? "Alert" : (_boundEnemy.MoveSpeed > 0.0f ? "Attack" : "Idle")));
            TxtActiveState.Text = $"Active State: {_currentActive} ({_boundEntityName})";
            foreach (var s in _stateMachine.States) s.IsActive = (s.Name == _currentActive);
            RedrawGraph();
        }
        else
        {
            _currentActive = "None";
            TxtActiveState.Text = entity != null ? $"No Enemy AI ({entity.Name})" : "Active State: None (No Enemy Selected)";
            foreach (var s in _stateMachine.States) s.IsActive = false;
            RedrawGraph();
        }
    }

    private void OnBoundEnemyPropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (_boundEnemy == null || e.PropertyName != nameof(EnemyComponent.AiState)) return;
        Dispatcher.Invoke(() =>
        {
            if (_boundEnemy == null || _currentActive == _boundEnemy.AiState) return;
            _currentActive = _boundEnemy.AiState;
            TxtActiveState.Text = $"Active State: {_currentActive} ({_boundEntityName})";
            foreach (var s in _stateMachine.States) s.IsActive = (s.Name == _currentActive);
            RedrawGraph();
        });
    }

    public void SetActiveState(string stateName)
    {
        _currentActive = stateName;
        foreach (var s in _stateMachine.States) s.IsActive = (s.Name == _currentActive);
        if (DataContext is ViewModels.MainViewModel vm)
        {
            var enemy = _boundEnemy ?? vm.SelectedEntity?.GetComponent<EnemyComponent>() ?? vm.ActiveScene.RootEntities.FirstOrDefault(e => e.HasComponent<EnemyComponent>())?.GetComponent<EnemyComponent>();
            if (enemy != null)
            {
                enemy.AiState = _currentActive;
                enemy.MoveSpeed = _currentActive switch { "Chase" => 120.0f, "Flee" => 110.0f, "Patrol" => 75.0f, "Alert" => 60.0f, "Attack" => 40.0f, _ => 0.0f };
                TxtActiveState.Text = $"Active State: {_currentActive} ({(vm.SelectedEntity?.Name ?? _boundEntityName)})";
            }
            else TxtActiveState.Text = $"Active State: {_currentActive}";
            vm.ActiveScene.IsDirty = true;
            Services.HostSyncService.SyncFullScene(vm.Host, vm.ActiveScene);
            vm.AddLog($"[AI FSM] State transitioned to '{_currentActive}'.");
        }
        else TxtActiveState.Text = $"Active State: {_currentActive}";
        RedrawGraph();
    }

    private void OnCanvasMouseMove(object sender, System.Windows.Input.MouseEventArgs e)
    {
        if (_draggingNode != null && e.LeftButton == System.Windows.Input.MouseButtonState.Pressed)
        {
            Point cur = e.GetPosition(GraphCanvas);
            _draggingNode.X = Math.Max(0, _dragStartNodePos.X + (cur.X - _dragStartMouse.X));
            _draggingNode.Y = Math.Max(0, _dragStartNodePos.Y + (cur.Y - _dragStartMouse.Y));
            RedrawGraph();
        }
    }

    public void RedrawGraph()
    {
        if (ActualWidth <= 0 || ActualHeight <= 0) return;
        GraphCanvas.Children.Clear();

        foreach (var tr in _stateMachine.Transitions)
        {
            var sFrom = _stateMachine.States.FirstOrDefault(s => s.Name == tr.From);
            var sTo = _stateMachine.States.FirstOrDefault(s => s.Name == tr.To);
            if (sFrom == null || sTo == null) continue;

            double x1 = sFrom.X + 60, y1 = sFrom.Y + 30;
            double x2 = sTo.X + 60, y2 = sTo.Y + 30;

            var line = new Line
            {
                X1 = x1, Y1 = y1, X2 = x2, Y2 = y2,
                Stroke = (sFrom.Name == _currentActive) ? new SolidColorBrush(Color.FromRgb(245, 158, 11)) : new SolidColorBrush(Color.FromRgb(55, 65, 81)),
                StrokeThickness = (sFrom.Name == _currentActive) ? 2 : 1,
                StrokeDashArray = [4, 2]
            };
            GraphCanvas.Children.Add(line);

            double mx = (x1 + x2) * 0.5, my = (y1 + y2) * 0.5;
            var badge = new Border
            {
                Background = new SolidColorBrush(Color.FromArgb(220, 20, 20, 24)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(45, 45, 50)),
                BorderThickness = new Thickness(1),
                CornerRadius = new CornerRadius(2),
                Padding = new Thickness(4, 1, 4, 1),
                Child = new TextBlock { Text = tr.Trigger, FontSize = 8, Foreground = new SolidColorBrush(Color.FromRgb(156, 163, 175)) }
            };
            Canvas.SetLeft(badge, mx - 20); Canvas.SetTop(badge, my - 8);
            GraphCanvas.Children.Add(badge);
        }

        foreach (var node in _stateMachine.States)
        {
            bool isActive = node.Name == _currentActive;
            Color nodeCol = (Color)ColorConverter.ConvertFromString(node.ColorHex);

            var border = new Border
            {
                Width = 120, Height = 60,
                CornerRadius = new CornerRadius(4),
                Background = new SolidColorBrush(Color.FromRgb(28, 28, 32)),
                BorderBrush = isActive ? new SolidColorBrush(Color.FromRgb(245, 158, 11)) : new SolidColorBrush(nodeCol),
                BorderThickness = new Thickness(isActive ? 2.5 : 1.2)
            };

            var sp = new StackPanel { Margin = new Thickness(6, 4, 6, 4) };
            var header = new TextBlock { Text = node.Name.ToUpperInvariant(), FontWeight = FontWeights.Bold, FontSize = 10, Foreground = new SolidColorBrush(nodeCol) };
            var desc = new TextBlock { Text = node.Description, FontSize = 8, Foreground = new SolidColorBrush(Color.FromRgb(156, 163, 175)), TextWrapping = TextWrapping.Wrap, Margin = new Thickness(0, 2, 0, 0) };
            sp.Children.Add(header);
            sp.Children.Add(desc);
            border.Child = sp;
            border.Cursor = System.Windows.Input.Cursors.Hand;
            border.MouseLeftButtonDown += (_, ev) =>
            {
                _draggingNode = node;
                _dragStartMouse = ev.GetPosition(GraphCanvas);
                _dragStartNodePos = new Point(node.X, node.Y);
                SetActiveState(node.Name);
                ev.Handled = true;
            };

            Canvas.SetLeft(border, node.X);
            Canvas.SetTop(border, node.Y);
            GraphCanvas.Children.Add(border);
        }
    }

    private void OnTestAlertClick(object sender, RoutedEventArgs e) => SetActiveState("Alert");
    private void OnTestChaseClick(object sender, RoutedEventArgs e) => SetActiveState("Chase");
    private void OnResetAiClick(object sender, RoutedEventArgs e) => SetActiveState("Idle");
}
