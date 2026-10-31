namespace GameEngine.Editor.Models;

public sealed class NavGridComponent : Component
{
    public override string TypeName => "NavGrid";

    public int Width { get; set; } = 32;
    public int Height { get; set; } = 32;
    public float CellSize { get; set; } = 32.0f;
    public HashSet<long> BlockedCells { get; } = [];
    public float TargetX { get; set; } = 200.0f;
    public float TargetY { get; set; } = 100.0f;

    public bool IsBlocked(int x, int y) => BlockedCells.Contains(((long)x << 32) | (uint)y);

    public void SetBlocked(int x, int y, bool blocked)
    {
        long key = ((long)x << 32) | (uint)y;
        if (blocked) BlockedCells.Add(key);
        else BlockedCells.Remove(key);
    }
}

public static class PathfindingService
{
    private sealed class Node
    {
        public int X { get; set; }
        public int Y { get; set; }
        public float G { get; set; }
        public float H { get; set; }
        public float F => G + H;
        public Node? Parent { get; set; }
    }

    public static List<(int X, int Y)> FindPath(NavGridComponent grid, int startX, int startY, int goalX, int goalY)
    {
        var openList = new List<Node>();
        var closedSet = new HashSet<long>();

        var startNode = new Node { X = startX, Y = startY, G = 0, H = Distance(startX, startY, goalX, goalY) };
        openList.Add(startNode);

        int[][] dirs = [[0, 1], [1, 0], [0, -1], [-1, 0], [1, 1], [-1, 1], [1, -1], [-1, -1]];

        while (openList.Count > 0)
        {
            openList.Sort((a, b) => a.F.CompareTo(b.F));
            var current = openList[0];
            openList.RemoveAt(0);

            long curKey = ((long)current.X << 32) | (uint)current.Y;
            closedSet.Add(curKey);

            if (current.X == goalX && current.Y == goalY)
            {
                var path = new List<(int X, int Y)>();
                for (var cur = current; cur != null; cur = cur.Parent)
                {
                    path.Add((cur.X, cur.Y));
                }
                path.Reverse();
                return path;
            }

            foreach (var d in dirs)
            {
                int nx = current.X + d[0];
                int ny = current.Y + d[1];

                if (nx < -grid.Width || ny < -grid.Height || nx >= grid.Width || ny >= grid.Height) continue;
                if (grid.IsBlocked(nx, ny)) continue;

                long nKey = ((long)nx << 32) | (uint)ny;
                if (closedSet.Contains(nKey)) continue;

                float stepCost = (d[0] != 0 && d[1] != 0) ? 1.414f : 1.0f;
                float newG = current.G + stepCost;

                var existing = openList.FirstOrDefault(n => n.X == nx && n.Y == ny);
                if (existing == null)
                {
                    openList.Add(new Node
                    {
                        X = nx,
                        Y = ny,
                        G = newG,
                        H = Distance(nx, ny, goalX, goalY),
                        Parent = current
                    });
                }
                else if (newG < existing.G)
                {
                    existing.G = newG;
                    existing.Parent = current;
                }
            }
        }

        return [];
    }

    private static float Distance(int x1, int y1, int x2, int y2)
    {
        return MathF.Sqrt((x1 - x2) * (x1 - x2) + (y1 - y2) * (y1 - y2));
    }
}
