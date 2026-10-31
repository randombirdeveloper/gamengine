using System.IO;
using System.Text.Json;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Views;

public partial class NodeGraphView : UserControl
{
    private sealed class NodeModel
    {
        public string Title { get; set; } = "Node";
        public Color HeaderColor { get; set; } = Color.FromRgb(40, 40, 40);
        public double X { get; set; }
        public double Y { get; set; }
        public List<string> Inputs { get; set; } = [];
        public List<string> Outputs { get; set; } = [];
        public Border? Element { get; set; }
    }

    private readonly List<NodeModel> _nodes = [];
    private readonly List<(NodeModel From, int OutPin, NodeModel To, int InPin)> _wires = [];
    private NodeModel? _draggedNode;
    private NodeModel? _pendingWireSource;
    private int _pendingWirePin;
    private Point _dragOffset;
    private bool _dragMoved;

    public NodeGraphView()
    {
        InitializeComponent();
        Loaded += (_, _) => SyncFromEntity((DataContext as ViewModels.MainViewModel)?.SelectedEntity);
    }

    private void AddNode(string title, Color headerCol, double x, double y, List<string> inputs, List<string> outputs) =>
        _nodes.Add(new NodeModel { Title = title, HeaderColor = headerCol, X = x, Y = y, Inputs = inputs, Outputs = outputs });

    private static (Color Col, List<string> Ins, List<string> Outs) GetNodeDefaults(string title)
    {
        if (title.Equals("OnStart", StringComparison.OrdinalIgnoreCase)) return (Color.FromRgb(16, 185, 129), [], ["ExecOut"]);
        if (title.Equals("OnUpdate", StringComparison.OrdinalIgnoreCase)) return (Color.FromRgb(59, 130, 246), [], ["ExecOut", "DeltaTime"]);
        if (title.StartsWith("MoveEntity", StringComparison.OrdinalIgnoreCase)) return (Color.FromRgb(99, 102, 241), ["ExecIn", "Speed"], ["ExecOut"]);
        if (title.StartsWith("PlayAudio", StringComparison.OrdinalIgnoreCase)) return (Color.FromRgb(245, 158, 11), ["ExecIn", "Clip"], ["Done"]);
        if (title.StartsWith("Branch", StringComparison.OrdinalIgnoreCase)) return (Color.FromRgb(236, 72, 153), ["ExecIn", "Condition"], ["True", "False"]);
        if (title.StartsWith("DestroySelf", StringComparison.OrdinalIgnoreCase)) return (Color.FromRgb(239, 68, 68), ["ExecIn"], []);
        return (Color.FromRgb(168, 85, 247), ["ExecIn", "Value"], ["ExecOut"]);
    }

    private void RenderAll()
    {
        if (GraphCanvas == null) return;
        GraphCanvas.Children.Clear();
        GraphCanvas.Children.Add(WireLayer);
        foreach (var node in _nodes)
        {
            var nodeView = CreateNodeElement(node);
            node.Element = nodeView;
            Canvas.SetLeft(nodeView, node.X);
            Canvas.SetTop(nodeView, node.Y);
            GraphCanvas.Children.Add(nodeView);
        }
        RedrawWires();
    }

    private Border CreateNodeElement(NodeModel node)
    {
        var root = new Border
        {
            Width = 150,
            Background = new SolidColorBrush(Color.FromRgb(30, 30, 32)),
            BorderBrush = new SolidColorBrush(Color.FromRgb(55, 55, 60)),
            BorderThickness = new Thickness(1),
            CornerRadius = new CornerRadius(5),
            Tag = node
        };

        var stack = new StackPanel();
        var header = new Border
        {
            Background = new SolidColorBrush(node.HeaderColor),
            Padding = new Thickness(8, 4, 8, 4),
            CornerRadius = new CornerRadius(4, 4, 0, 0),
            Cursor = Cursors.SizeAll,
            Child = new TextBlock { Text = node.Title, FontWeight = FontWeights.Bold, FontSize = 10, Foreground = Brushes.White }
        };
        header.MouseLeftButtonDown += (_, e) => { _draggedNode = node; _dragMoved = false; _dragOffset = e.GetPosition(root); header.CaptureMouse(); e.Handled = true; };
        header.MouseLeftButtonUp += (_, _) => { bool wasMoved = _dragMoved; _draggedNode = null; _dragMoved = false; header.ReleaseMouseCapture(); if (wasMoved) SyncToSelectedScript(false); };
        header.MouseRightButtonUp += (_, e) => { _wires.RemoveAll(w => w.From == node || w.To == node); _nodes.Remove(node); RenderAll(); SyncToSelectedScript(true); e.Handled = true; };
        stack.Children.Add(header);

        var body = new Grid { Margin = new Thickness(6, 4, 6, 6) };
        body.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        body.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        var inStack = new StackPanel { HorizontalAlignment = HorizontalAlignment.Left };
        for (int i = 0; i < node.Inputs.Count; i++)
        {
            int pinIdx = i;
            var tb = new TextBlock { Text = $"▷ {node.Inputs[i]}", FontSize = 9, Foreground = new SolidColorBrush(Color.FromRgb(200, 200, 200)), Margin = new Thickness(0, 2, 0, 2), Cursor = Cursors.Hand };
            tb.MouseLeftButtonDown += (_, ev) =>
            {
                if (_pendingWireSource != null && _pendingWireSource != node) { _wires.Add((_pendingWireSource, _pendingWirePin, node, pinIdx)); _pendingWireSource = null; RedrawWires(); SyncToSelectedScript(true); }
                ev.Handled = true;
            };
            inStack.Children.Add(tb);
        }
        Grid.SetColumn(inStack, 0);
        body.Children.Add(inStack);

        var outStack = new StackPanel { HorizontalAlignment = HorizontalAlignment.Right };
        for (int i = 0; i < node.Outputs.Count; i++)
        {
            int pinIdx = i;
            var tb = new TextBlock { Text = $"{node.Outputs[i]} ▷", FontSize = 9, Foreground = new SolidColorBrush(Color.FromRgb(56, 189, 248)), Margin = new Thickness(0, 2, 0, 2), Cursor = Cursors.Hand };
            tb.MouseLeftButtonDown += (_, ev) => { _pendingWireSource = node; _pendingWirePin = pinIdx; ev.Handled = true; };
            outStack.Children.Add(tb);
        }
        Grid.SetColumn(outStack, 1);
        body.Children.Add(outStack);

        stack.Children.Add(body);
        root.Child = stack;
        return root;
    }

    private void OnCanvasMouseMove(object sender, MouseEventArgs e)
    {
        if (_draggedNode != null && _draggedNode.Element != null)
        {
            var pos = e.GetPosition(GraphCanvas);
            _draggedNode.X = Math.Max(10, pos.X - _dragOffset.X);
            _draggedNode.Y = Math.Max(10, pos.Y - _dragOffset.Y);
            _dragMoved = true;
            Canvas.SetLeft(_draggedNode.Element, _draggedNode.X);
            Canvas.SetTop(_draggedNode.Element, _draggedNode.Y);
            RedrawWires();
        }
    }

    private void OnCanvasMouseUp(object sender, MouseButtonEventArgs e)
    {
        bool wasMoved = _dragMoved;
        _draggedNode = null;
        _dragMoved = false;
        if (wasMoved) SyncToSelectedScript(false);
    }

    private void RedrawWires()
    {
        if (WireLayer == null) return;
        var geom = new PathGeometry();
        foreach (var w in _wires)
        {
            if (_nodes.Contains(w.From) && _nodes.Contains(w.To))
                DrawBezier(geom, new Point(w.From.X + 150, w.From.Y + 26 + w.OutPin * 14), new Point(w.To.X, w.To.Y + 26 + w.InPin * 14));
        }
        WireLayer.Data = geom;
    }

    public void SyncFromEntity(Models.Entity? entity)
    {
        _nodes.Clear();
        _wires.Clear();
        if (entity?.GetComponent<Models.ScriptComponent>() is not { } sc || DataContext is not ViewModels.MainViewModel vm || string.IsNullOrWhiteSpace(sc.ScriptFile))
        {
            RenderAll();
            return;
        }
        string rel = sc.ScriptFile.Replace("@scripts://", "").Replace("@assets://scripts/", "").TrimStart('/', '\\');
        string p1 = Path.Combine(vm.WorkspaceRoot, "data", "scripts", rel);
        string p2 = Path.Combine(vm.WorkspaceRoot, "data", "assets", "scripts", rel);
        string path = File.Exists(p1) ? p1 : p2;
        if (!File.Exists(path) || !path.EndsWith(".bp", StringComparison.OrdinalIgnoreCase))
        {
            RenderAll();
            return;
        }
        try
        {
            using var doc = JsonDocument.Parse(File.ReadAllText(path));
            if (doc.RootElement.TryGetProperty("nodes", out var nArr) && nArr.ValueKind == JsonValueKind.Array)
            {
                foreach (var el in nArr.EnumerateArray())
                {
                    string title = el.TryGetProperty("title", out var tEl) ? (tEl.GetString() ?? "Node") : "Node";
                    double nx = el.TryGetProperty("x", out var xEl) ? xEl.GetDouble() : 80.0;
                    double ny = el.TryGetProperty("y", out var yEl) ? yEl.GetDouble() : 80.0;
                    var (defCol, defIns, defOuts) = GetNodeDefaults(title);
                    Color col = defCol;
                    if (el.TryGetProperty("color", out var cEl) && cEl.GetString() is { } cStr && !string.IsNullOrWhiteSpace(cStr))
                    {
                        try { col = (Color)ColorConverter.ConvertFromString(cStr); } catch { }
                    }
                    List<string> ins = el.TryGetProperty("inputs", out var iArr) && iArr.ValueKind == JsonValueKind.Array
                        ? iArr.EnumerateArray().Select(x => x.GetString() ?? "In").ToList() : [.. defIns];
                    List<string> outs = el.TryGetProperty("outputs", out var oArr) && oArr.ValueKind == JsonValueKind.Array
                        ? oArr.EnumerateArray().Select(x => x.GetString() ?? "Out").ToList() : [.. defOuts];
                    AddNode(title, col, nx, ny, ins, outs);
                }
            }
            if (doc.RootElement.TryGetProperty("wires", out var wArr) && wArr.ValueKind == JsonValueKind.Array)
            {
                foreach (var w in wArr.EnumerateArray())
                {
                    int f = w.TryGetProperty("from", out var fEl) ? fEl.GetInt32() : -1;
                    int op = w.TryGetProperty("outPin", out var oEl) ? oEl.GetInt32() : 0;
                    int t = w.TryGetProperty("to", out var tEl2) ? tEl2.GetInt32() : -1;
                    int ip = w.TryGetProperty("inPin", out var iEl) ? iEl.GetInt32() : 0;
                    if (f >= 0 && f < _nodes.Count && t >= 0 && t < _nodes.Count) _wires.Add((_nodes[f], op, _nodes[t], ip));
                }
            }
        }
        catch { }
        RenderAll();
    }

    private void SyncToSelectedScript(bool explicitGraphEdit)
    {
        if (DataContext is not ViewModels.MainViewModel vm || vm.SelectedEntity is not { } entity) return;
        if (entity.GetComponent<Models.ScriptComponent>() is not { } script) return;
        bool isAlreadyBp = !string.IsNullOrWhiteSpace(script.ScriptFile) && script.ScriptFile.EndsWith(".bp", StringComparison.OrdinalIgnoreCase);
        if (!isAlreadyBp && !string.IsNullOrWhiteSpace(script.ScriptFile) && (!explicitGraphEdit || _nodes.Count == 0)) return;

        string safeEntity = string.Concat(entity.Name.ToLowerInvariant().Select(c => char.IsLetterOrDigit(c) ? c : '_'));
        string bpName = isAlreadyBp ? Path.GetFileName(script.ScriptFile.Replace("@scripts://", "").TrimStart('/', '\\')) : $"blueprint_{safeEntity}.bp";
        script.ScriptFile = $"@scripts://{bpName}";
        try
        {
            string dir = Path.Combine(vm.WorkspaceRoot, "data", "scripts");
            Directory.CreateDirectory(dir);
            var wireList = _wires.Select(w => new { from = _nodes.IndexOf(w.From), outPin = w.OutPin, to = _nodes.IndexOf(w.To), inPin = w.InPin }).Where(w => w.from >= 0 && w.to >= 0).ToList();
            var nodeList = _nodes.Select(n => new { title = n.Title, x = n.X, y = n.Y, color = $"#{n.HeaderColor.R:X2}{n.HeaderColor.G:X2}{n.HeaderColor.B:X2}", inputs = n.Inputs, outputs = n.Outputs }).ToList();
            File.WriteAllText(Path.Combine(dir, bpName), JsonSerializer.Serialize(new { entity = entity.Name, nodes = nodeList, wires = wireList, wireCount = wireList.Count }));
            vm.ActiveScene.IsDirty = true;
        }
        catch { }
        HostSyncService.SyncTransform(vm.Host, entity);
    }

    private static void DrawBezier(PathGeometry geom, Point start, Point end)
    {
        var fig = new PathFigure { StartPoint = start, IsClosed = false };
        double dx = Math.Abs(end.X - start.X) * 0.5;
        fig.Segments.Add(new BezierSegment(new Point(start.X + dx, start.Y), new Point(end.X - dx, end.Y), end, true));
        geom.Figures.Add(fig);
    }

    private void OnAddNodeClick(object sender, RoutedEventArgs e)
    {
        string[] palette = ["OnUpdate", "MoveEntity", "PlayAudio", "HealEntity", "AddGold", "Branch", "DestroySelf"];
        string title = _nodes.Count < palette.Length ? palette[_nodes.Count] : $"Action_{_nodes.Count + 1}";
        var (col, ins, outs) = GetNodeDefaults(title);
        AddNode(title, col, 40 + (_nodes.Count * 170) % 510, 60 + (_nodes.Count / 3) * 90, ins, outs);
        if (_nodes.Count >= 2 && _nodes[^2].Outputs.Count > 0 && _nodes[^1].Inputs.Count > 0)
            _wires.Add((_nodes[^2], 0, _nodes[^1], 0));
        RenderAll();
        SyncToSelectedScript(true);
    }

    private void OnAutoLayoutClick(object sender, RoutedEventArgs e)
    {
        double x = 40;
        foreach (var node in _nodes)
        {
            node.X = x; node.Y = 60;
            if (node.Element != null) { Canvas.SetLeft(node.Element, node.X); Canvas.SetTop(node.Element, node.Y); }
            x += 180;
        }
        RedrawWires();
        SyncToSelectedScript(false);
    }

    private void OnClearGraphClick(object sender, RoutedEventArgs e)
    {
        _wires.Clear();
        _nodes.Clear();
        RenderAll();
        SyncToSelectedScript(true);
    }
}
