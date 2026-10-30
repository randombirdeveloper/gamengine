using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;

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
    private NodeModel? _draggedNode;
    private Point _dragOffset;

    public NodeGraphView()
    {
        InitializeComponent();
        Loaded += (_, _) => SetupInitialGraph();
    }

    private void SetupInitialGraph()
    {
        if (_nodes.Count > 0) return;

        AddNode("OnStart", Color.FromRgb(16, 185, 129), 40, 50, [], ["ExecOut"]);
        AddNode("MoveEntity", Color.FromRgb(99, 102, 241), 220, 50, ["ExecIn", "Speed"], ["ExecOut"]);
        AddNode("PlayAudio", Color.FromRgb(245, 158, 11), 420, 80, ["ExecIn", "Clip"], ["Done"]);
        AddNode("OnUpdate", Color.FromRgb(59, 130, 246), 40, 180, [], ["ExecOut", "DeltaTime"]);

        RenderAll();
    }

    private void AddNode(string title, Color headerCol, double x, double y, List<string> inputs, List<string> outputs)
    {
        var model = new NodeModel
        {
            Title = title,
            HeaderColor = headerCol,
            X = x,
            Y = y,
            Inputs = inputs,
            Outputs = outputs
        };
        _nodes.Add(model);
    }

    private void RenderAll()
    {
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
            Cursor = Cursors.SizeAll
        };
        header.MouseLeftButtonDown += (s, e) =>
        {
            _draggedNode = node;
            _dragOffset = e.GetPosition(root);
            header.CaptureMouse();
            e.Handled = true;
        };
        header.MouseLeftButtonUp += (s, e) =>
        {
            _draggedNode = null;
            header.ReleaseMouseCapture();
        };

        header.Child = new TextBlock
        {
            Text = node.Title,
            FontWeight = FontWeights.Bold,
            FontSize = 10,
            Foreground = Brushes.White
        };
        stack.Children.Add(header);

        var body = new Grid { Margin = new Thickness(6, 4, 6, 6) };
        body.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });
        body.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1, GridUnitType.Star) });

        var inStack = new StackPanel { HorizontalAlignment = HorizontalAlignment.Left };
        foreach (var pin in node.Inputs)
        {
            inStack.Children.Add(new TextBlock { Text = $"▷ {pin}", FontSize = 9, Foreground = new SolidColorBrush(Color.FromRgb(200, 200, 200)), Margin = new Thickness(0, 2, 0, 2) });
        }
        Grid.SetColumn(inStack, 0);
        body.Children.Add(inStack);

        var outStack = new StackPanel { HorizontalAlignment = HorizontalAlignment.Right };
        foreach (var pin in node.Outputs)
        {
            outStack.Children.Add(new TextBlock { Text = $"{pin} ▷", FontSize = 9, Foreground = new SolidColorBrush(Color.FromRgb(56, 189, 248)), Margin = new Thickness(0, 2, 0, 2) });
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
            Canvas.SetLeft(_draggedNode.Element, _draggedNode.X);
            Canvas.SetTop(_draggedNode.Element, _draggedNode.Y);
            RedrawWires();
        }
    }

    private void OnCanvasMouseUp(object sender, MouseButtonEventArgs e)
    {
        _draggedNode = null;
    }

    private void RedrawWires()
    {
        var geom = new PathGeometry();
        if (_nodes.Count >= 2)
        {
            DrawBezier(geom, new Point(_nodes[0].X + 150, _nodes[0].Y + 16), new Point(_nodes[1].X, _nodes[1].Y + 16));
        }
        if (_nodes.Count >= 3)
        {
            DrawBezier(geom, new Point(_nodes[1].X + 150, _nodes[1].Y + 16), new Point(_nodes[2].X, _nodes[2].Y + 16));
        }
        WireLayer.Data = geom;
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
        AddNode("CustomAction", Color.FromRgb(168, 85, 247), 180, 160, ["In"], ["Out"]);
        RenderAll();
    }

    private void OnAutoLayoutClick(object sender, RoutedEventArgs e)
    {
        double x = 40;
        foreach (var node in _nodes)
        {
            node.X = x;
            node.Y = 60;
            if (node.Element != null)
            {
                Canvas.SetLeft(node.Element, node.X);
                Canvas.SetTop(node.Element, node.Y);
            }
            x += 180;
        }
        RedrawWires();
    }

    private void OnClearGraphClick(object sender, RoutedEventArgs e)
    {
        _nodes.Clear();
        RenderAll();
    }
}
