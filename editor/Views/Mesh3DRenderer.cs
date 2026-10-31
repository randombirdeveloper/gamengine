using System.Numerics;
using System.Runtime.CompilerServices;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Views;

public static class Mesh3DRenderer
{
    private sealed class CanvasShapePool
    {
        public readonly List<Polygon> Polygons = new(512);
        public readonly List<Line> Lines = new(128);
        public int PolyIndex, LineIndex;
    }

    private static readonly ConditionalWeakTable<Canvas, CanvasShapePool> ShapePools = new();
    private static readonly Dictionary<uint, SolidColorBrush> BrushCache = new();
    private static readonly List<ProjectedTriangle> ReusableTriangles = new(512);
    private static readonly List<(float depth, Point p0, Point p1, Point p2, Color col)> ReusableWeaponTris = new(128);
    private static readonly SolidColorBrush GridBrush = GetBrush(40, 148, 163, 184);
    private static readonly SolidColorBrush FrustumBrush = GetBrush(120, 56, 189, 248);
    private static readonly SolidColorBrush SelectedStrokeBrush = GetBrush(150, 56, 189, 248);
    private static readonly SolidColorBrush WeaponStrokeBrush = GetBrush(180, 56, 189, 248);
    private static readonly MeshData LowPolyPlaneMesh = CreateLowPolyPlane();

    public static SolidColorBrush GetBrush(Color c)
    {
        uint key = ((uint)c.A << 24) | ((uint)c.R << 16) | ((uint)c.G << 8) | c.B;
        if (!BrushCache.TryGetValue(key, out var brush)) { brush = new SolidColorBrush(c); brush.Freeze(); BrushCache[key] = brush; }
        return brush;
    }

    public static SolidColorBrush GetBrush(byte a, byte r, byte g, byte b) => GetBrush(Color.FromArgb(a, r, g, b));
    public static SolidColorBrush GetBrush(byte r, byte g, byte b) => GetBrush(Color.FromArgb(255, r, g, b));

    public static Line RentLine(Canvas canvas, double x1, double y1, double x2, double y2, Brush stroke, double thickness)
    {
        var pool = ShapePools.GetOrCreateValue(canvas);
        Line line;
        if (pool.LineIndex < pool.Lines.Count) line = pool.Lines[pool.LineIndex];
        else { line = new Line { IsHitTestVisible = false }; pool.Lines.Add(line); }
        pool.LineIndex++;
        line.X1 = x1; line.Y1 = y1; line.X2 = x2; line.Y2 = y2; line.Stroke = stroke; line.StrokeThickness = thickness;
        canvas.Children.Add(line);
        return line;
    }

    public static Polygon RentPolygon(Canvas canvas, Point p0, Point p1, Point p2, Brush fill, Brush? stroke, double thickness, object? tag = null)
    {
        var pool = ShapePools.GetOrCreateValue(canvas);
        Polygon poly;
        if (pool.PolyIndex < pool.Polygons.Count) { poly = pool.Polygons[pool.PolyIndex]; var pts = poly.Points; pts[0] = p0; pts[1] = p1; pts[2] = p2; }
        else { poly = new Polygon { Points = new PointCollection(3) { p0, p1, p2 }, IsHitTestVisible = false }; pool.Polygons.Add(poly); }
        pool.PolyIndex++;
        poly.Fill = fill; poly.Stroke = stroke; poly.StrokeThickness = thickness; poly.Tag = tag;
        canvas.Children.Add(poly);
        return poly;
    }

    private static MeshData CreateLowPolyPlane()
    {
        var m = new MeshData { Name = "Plane" };
        for (int z = 0; z <= 2; z++) for (int x = 0; x <= 2; x++) m.Vertices.Add(new MeshVertex(-5.0f + (x * 5.0f), 0.0f, -5.0f + (z * 5.0f)));
        for (int z = 0; z < 2; z++)
            for (int x = 0; x < 2; x++)
            {
                int r0 = z * 3, r1 = (z + 1) * 3;
                m.Faces.Add(new MeshFace(r0 + x, r1 + x + 1, r0 + x + 1) { NormalY = 1.0f });
                m.Faces.Add(new MeshFace(r0 + x, r1 + x, r1 + x + 1) { NormalY = 1.0f });
            }
        return m;
    }

    public static Vector3 GetSceneCamera3DPosition(float camX, float camY, float camZoom, float yawDeg, float pitchDeg) =>
        new Vector3(camX, camY + 2.0f, 0.0f) - (GetCameraForward(yawDeg, pitchDeg) * (10.0f / Math.Clamp(camZoom, 0.25f, 4.0f)));

    public static void Render3DScene(Canvas canvas, Scene scene, Vector3 cameraPosition, float cameraYawDegrees, float cameraPitchDegrees, float fieldOfViewDegrees, double screenWidth, double screenHeight, Entity? selectedEntity, bool forceWireframe = false)
    {
        var pool = ShapePools.GetOrCreateValue(canvas);
        pool.PolyIndex = 0; pool.LineIndex = 0;
        canvas.Children.Clear();
        if (screenWidth <= 0 || screenHeight <= 0) return;
        Vector3 camForward = GetCameraForward(cameraYawDegrees, cameraPitchDegrees);
        var viewProjection = ComputeViewMatrix(cameraPosition, cameraYawDegrees, cameraPitchDegrees) * ComputeProjectionMatrix(fieldOfViewDegrees, (float)(screenWidth / screenHeight), 0.1f, 1000.0f);
        DrawPerspectiveGrid(canvas, cameraPosition, camForward, viewProjection, screenWidth, screenHeight);

        ReusableTriangles.Clear();
        Vector3 sunDirection = Vector3.Normalize(new Vector3(0.45f, 1.0f, -0.55f));
        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || !entity.IsVisible) continue;
            if (entity.GetComponent<Mesh3DComponent>() is Mesh3DComponent meshComponent)
            {
                bool isWire = meshComponent.IsWireframe || forceWireframe;
                var meshData = (!isWire && meshComponent.PrimitiveType.Equals("Plane", StringComparison.OrdinalIgnoreCase)) ? LowPolyPlaneMesh : ModelLoaderService.GetOrLoadMesh(meshComponent.MeshPath, meshComponent.PrimitiveType);
                Color baseColor = ParseColorHex(entity.GetComponent<Material3DComponent>()?.AlbedoColorHex ?? meshComponent.TintColorHex);
                CollectMeshTriangles(ReusableTriangles, entity, meshData, baseColor, isWire, cameraPosition, camForward, viewProjection, screenWidth, screenHeight, sunDirection);
            }
            else if (entity.GetComponent<CameraComponent>() is CameraComponent)
                DrawCameraFrustum(canvas, entity, viewProjection, screenWidth, screenHeight, entity == selectedEntity);
        }

        ReusableTriangles.Sort((first, second) => second.DepthZ.CompareTo(first.DepthZ));
        foreach (var triangle in ReusableTriangles)
        {
            bool isSel = triangle.SourceEntity == selectedEntity;
            var fillBrush = triangle.IsWireframe ? Brushes.Transparent : GetBrush(triangle.ShadedColor);
            Brush? strokeBrush = triangle.IsWireframe ? GetBrush(triangle.ShadedColor) : (isSel ? SelectedStrokeBrush : null);
            RentPolygon(canvas, triangle.ScreenPointA, triangle.ScreenPointB, triangle.ScreenPointC, fillBrush, strokeBrush, triangle.IsWireframe ? 1.1 : (isSel ? 1.0 : 0.0), triangle.SourceEntity);
        }

        foreach (var entity in scene.RootEntities)
            if (entity.IsActive && entity.IsVisible)
                DrawEntity3DOverlay(canvas, entity, viewProjection, screenWidth, screenHeight, entity == selectedEntity);
    }

    private static void DrawEntity3DOverlay(Canvas canvas, Entity entity, Matrix4x4 vp, double sw, double sh, bool isSelected)
    {
        Vector3 pos = new(entity.Transform.PositionX, entity.Transform.PositionY, entity.Transform.PositionZ);
        if (entity.GetComponent<EnemyComponent>() is { Health: > 0 } enemy &&
            ProjectToScreen(pos + new Vector3(0, Math.Max(1.2f, entity.Transform.ScaleY * 1.1f), 0), vp, sw, sh, out Point hpPt, out _) &&
            hpPt.X >= -60 && hpPt.X <= sw + 60 && hpPt.Y >= -40 && hpPt.Y <= sh + 40)
        {
            double w = 46.0, ratio = Math.Clamp((double)enemy.Health / Math.Max(1, enemy.MaxHealth), 0.0, 1.0);
            var bar = new Border { Width = w, Height = 6, Background = GetBrush(200, 15, 23, 42), BorderBrush = GetBrush(71, 85, 105), BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(2), IsHitTestVisible = false, Child = new Border { Width = Math.Max(0, (w - 2) * ratio), HorizontalAlignment = HorizontalAlignment.Left, Background = ratio > 0.4 ? GetBrush(239, 68, 68) : GetBrush(245, 158, 11) } };
            Canvas.SetLeft(bar, hpPt.X - w / 2.0); Canvas.SetTop(bar, hpPt.Y - 10); canvas.Children.Add(bar);
        }
        if (isSelected && ProjectToScreen(pos, vp, sw, sh, out Point centerPt, out _) && centerPt.X >= -100 && centerPt.X <= sw + 100 && centerPt.Y >= -100 && centerPt.Y <= sh + 100)
        {
            Vector3 fwdTip = Vector3.TransformNormal(new Vector3(0, 0, 1.4f), ComputeWorldMatrix(entity.Transform)) + pos;
            if (ProjectToScreen(fwdTip, vp, sw, sh, out Point fwdPt, out _)) RentLine(canvas, centerPt.X, centerPt.Y, fwdPt.X, fwdPt.Y, GetBrush(250, 204, 21), 2.5);
            var lbl = new Border { Background = GetBrush(220, 15, 23, 42), BorderBrush = GetBrush(56, 189, 248), BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(3), Padding = new Thickness(6, 2, 6, 2), IsHitTestVisible = false, Child = new TextBlock { Text = $"{entity.Name} (Y:{entity.Transform.RotationY:0.#}° Z:{entity.Transform.RotationZ:0.#}°)", Foreground = Brushes.White, FontSize = 10, FontWeight = FontWeights.SemiBold } };
            Canvas.SetLeft(lbl, centerPt.X - 45); Canvas.SetTop(lbl, centerPt.Y + 14); canvas.Children.Add(lbl);
        }
    }

    private static void CollectMeshTriangles(List<ProjectedTriangle> triangleList, Entity entity, MeshData mesh, Color baseColor, bool isWireframe, Vector3 cameraPosition, Vector3 camForward, Matrix4x4 viewProjectionMatrix, double screenWidth, double screenHeight, Vector3 sunDirection)
    {
        var worldMatrix = ComputeWorldMatrix(entity.Transform);
        bool cullBackfaces = !isWireframe && !mesh.Name.Equals("Plane", StringComparison.OrdinalIgnoreCase);
        Span<Vector3> clipped = stackalloc Vector3[4];

        foreach (var face in mesh.Faces)
        {
            if (face.VertexIndexA >= mesh.Vertices.Count || face.VertexIndexB >= mesh.Vertices.Count || face.VertexIndexC >= mesh.Vertices.Count) continue;
            var va = mesh.Vertices[face.VertexIndexA]; var vb = mesh.Vertices[face.VertexIndexB]; var vc = mesh.Vertices[face.VertexIndexC];
            Vector3 worldPosA = Vector3.Transform(new Vector3(va.PositionX, va.PositionY, va.PositionZ), worldMatrix);
            Vector3 worldPosB = Vector3.Transform(new Vector3(vb.PositionX, vb.PositionY, vb.PositionZ), worldMatrix);
            Vector3 worldPosC = Vector3.Transform(new Vector3(vc.PositionX, vc.PositionY, vc.PositionZ), worldMatrix);

            Vector3 faceNormal = Vector3.TransformNormal(new Vector3(face.NormalX, face.NormalY, face.NormalZ), worldMatrix);
            if (faceNormal.LengthSquared() < 0.000001f) faceNormal = Vector3.Cross(worldPosC - worldPosA, worldPosB - worldPosA);
            if (faceNormal.LengthSquared() < 0.000001f) continue;
            faceNormal = Vector3.Normalize(faceNormal);

            Vector3 toCamera = cameraPosition - ((worldPosA + worldPosB + worldPosC) * (1.0f / 3.0f));
            if (cullBackfaces) { if (Vector3.Dot(faceNormal, toCamera) <= 0.0f) continue; }
            else if (Vector3.Dot(faceNormal, toCamera) < 0.0f) faceNormal = -faceNormal;

            int clipCount = ClipTriangleNearPlane(worldPosA, worldPosB, worldPosC, cameraPosition, camForward, 0.15f, clipped);
            if (clipCount < 3) continue;

            float lightIntensity = Math.Clamp(0.32f + (0.68f * MathF.Max(0.0f, Vector3.Dot(faceNormal, sunDirection))), 0.18f, 1.0f);
            Color shadedColor = Color.FromRgb((byte)Math.Clamp((int)(baseColor.R * lightIntensity), 0, 255), (byte)Math.Clamp((int)(baseColor.G * lightIntensity), 0, 255), (byte)Math.Clamp((int)(baseColor.B * lightIntensity), 0, 255));

            for (int t = 0; t < clipCount - 2; t++)
            {
                Vector3 p0 = clipped[0], p1 = clipped[t + 1], p2 = clipped[t + 2];
                if (!ProjectToScreen(p0, viewProjectionMatrix, screenWidth, screenHeight, out Point sA, out _) || !ProjectToScreen(p1, viewProjectionMatrix, screenWidth, screenHeight, out Point sB, out _) || !ProjectToScreen(p2, viewProjectionMatrix, screenWidth, screenHeight, out Point sC, out _)) continue;
                if (Math.Max(sA.X, Math.Max(sB.X, sC.X)) < 0 || Math.Min(sA.X, Math.Min(sB.X, sC.X)) > screenWidth || Math.Max(sA.Y, Math.Max(sB.Y, sC.Y)) < 0 || Math.Min(sA.Y, Math.Min(sB.Y, sC.Y)) > screenHeight) continue;
                triangleList.Add(new ProjectedTriangle { ScreenPointA = sA, ScreenPointB = sB, ScreenPointC = sC, DepthZ = Vector3.DistanceSquared(cameraPosition, (p0 + p1 + p2) * (1.0f / 3.0f)), ShadedColor = shadedColor, IsWireframe = isWireframe, SourceEntity = entity });
            }
        }
    }

    private static int ClipTriangleNearPlane(Vector3 a, Vector3 b, Vector3 c, Vector3 camPos, Vector3 camFwd, float nearDist, Span<Vector3> outPts)
    {
        Span<Vector3> inPts = [a, b, c];
        Span<float> d = [Vector3.Dot(a - camPos, camFwd) - nearDist, Vector3.Dot(b - camPos, camFwd) - nearDist, Vector3.Dot(c - camPos, camFwd) - nearDist];
        if (d[0] < 0.0f && d[1] < 0.0f && d[2] < 0.0f) return 0;
        if (d[0] >= 0.0f && d[1] >= 0.0f && d[2] >= 0.0f) { outPts[0] = a; outPts[1] = b; outPts[2] = c; return 3; }
        int count = 0;
        for (int i = 0; i < 3; i++)
        {
            int next = (i + 1) % 3;
            if (d[i] >= 0.0f) { outPts[count++] = inPts[i]; if (d[next] < 0.0f) outPts[count++] = Vector3.Lerp(inPts[i], inPts[next], d[i] / (d[i] - d[next])); }
            else if (d[next] >= 0.0f) outPts[count++] = Vector3.Lerp(inPts[i], inPts[next], d[i] / (d[i] - d[next]));
        }
        return count;
    }

    public static bool ProjectToScreen(Vector3 worldPoint, Matrix4x4 viewProjectionMatrix, double screenWidth, double screenHeight, out Point screenPoint, out float clipDepth)
    {
        screenPoint = new Point(0, 0); clipDepth = 0.0f;
        Vector4 clip = Vector4.Transform(new Vector4(worldPoint, 1.0f), viewProjectionMatrix);
        if (clip.W <= 0.05f) return false;
        float normalizedX = -clip.X / clip.W, normalizedY = clip.Y / clip.W;
        clipDepth = clip.Z / clip.W;
        if (clipDepth < -0.1f || clipDepth > 1.0f) return false;
        screenPoint = new Point(Math.Clamp(((normalizedX + 1.0) * 0.5) * screenWidth, -screenWidth * 4.0, screenWidth * 5.0), Math.Clamp(((1.0 - normalizedY) * 0.5) * screenHeight, -screenHeight * 4.0, screenHeight * 5.0));
        return true;
    }

    public static Vector3 GetCameraForward(float yawDegrees, float pitchDegrees)
    {
        float rad = MathF.PI / 180.0f, p = pitchDegrees * rad, y = yawDegrees * rad;
        return Vector3.Normalize(new Vector3(MathF.Sin(y) * MathF.Cos(p), -MathF.Sin(p), MathF.Cos(y) * MathF.Cos(p)));
    }

    public static Matrix4x4 ComputeWorldMatrix(TransformComponent transform)
    {
        float rad = MathF.PI / 180.0f;
        var q = Quaternion.CreateFromYawPitchRoll(transform.RotationY * rad, transform.RotationX * rad, transform.RotationZ * rad);
        return Matrix4x4.CreateScale(transform.ScaleX, transform.ScaleY, transform.ScaleZ) * Matrix4x4.CreateFromQuaternion(q) * Matrix4x4.CreateTranslation(transform.PositionX, transform.PositionY, transform.PositionZ);
    }

    public static Matrix4x4 ComputeViewMatrix(Vector3 cameraPosition, float yawDegrees, float pitchDegrees) => Matrix4x4.CreateLookAt(cameraPosition, cameraPosition + GetCameraForward(yawDegrees, pitchDegrees), Vector3.UnitY);
    public static Matrix4x4 ComputeProjectionMatrix(float fieldOfViewDegrees, float aspectRatio, float nearPlane, float farPlane) => Matrix4x4.CreatePerspectiveFieldOfView(fieldOfViewDegrees * (MathF.PI / 180.0f), MathF.Max(0.1f, aspectRatio), nearPlane, farPlane);

    private static void DrawPerspectiveGrid(Canvas canvas, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, double sw, double sh)
    {
        const int gridExtent = 10; const float gridSpacing = 2.0f;
        for (int i = -gridExtent; i <= gridExtent; i++)
        {
            AddClippedGridLine(canvas, new(-gridExtent * gridSpacing, 0.0f, i * gridSpacing), new(gridExtent * gridSpacing, 0.0f, i * gridSpacing), camPos, camFwd, vp, sw, sh, i == 0 ? 1.5 : 0.8);
            AddClippedGridLine(canvas, new(i * gridSpacing, 0.0f, -gridExtent * gridSpacing), new(i * gridSpacing, 0.0f, gridExtent * gridSpacing), camPos, camFwd, vp, sw, sh, i == 0 ? 1.5 : 0.8);
        }
    }

    private static void AddClippedGridLine(Canvas canvas, Vector3 a, Vector3 b, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, double sw, double sh, double thickness)
    {
        float da = Vector3.Dot(a - camPos, camFwd) - 0.15f, db = Vector3.Dot(b - camPos, camFwd) - 0.15f;
        if (da < 0.0f && db < 0.0f) return;
        if (da < 0.0f) a = Vector3.Lerp(a, b, da / (da - db)); else if (db < 0.0f) b = Vector3.Lerp(a, b, da / (da - db));
        if (ProjectToScreen(a, vp, sw, sh, out Point pa, out _) && ProjectToScreen(b, vp, sw, sh, out Point pb, out _)) RentLine(canvas, pa.X, pa.Y, pb.X, pb.Y, GridBrush, thickness);
    }

    private static void DrawCameraFrustum(Canvas canvas, Entity cameraEntity, Matrix4x4 vp, double screenWidth, double screenHeight, bool isSelected)
    {
        Vector3 camPos = new(cameraEntity.Transform.PositionX, cameraEntity.Transform.PositionY, cameraEntity.Transform.PositionZ);
        if (!ProjectToScreen(camPos, vp, screenWidth, screenHeight, out Point screenApex, out _)) return;
        float rad = MathF.PI / 180.0f;
        var rot = Quaternion.CreateFromYawPitchRoll(cameraEntity.Transform.RotationY * rad, cameraEntity.Transform.RotationX * rad, cameraEntity.Transform.RotationZ * rad);
        Vector3 fwd = Vector3.Transform(Vector3.UnitZ, rot), up = Vector3.Transform(Vector3.UnitY, rot), right = Vector3.Normalize(Vector3.Cross(up, fwd)), far = camPos + (fwd * 4.0f);
        Vector3[] corners = [far + (up * 1.2f) - (right * 2.0f), far + (up * 1.2f) + (right * 2.0f), far - (up * 1.2f) + (right * 2.0f), far - (up * 1.2f) - (right * 2.0f)];
        Point[] sc = new Point[4];
        for (int i = 0; i < 4; i++) if (!ProjectToScreen(corners[i], vp, screenWidth, screenHeight, out sc[i], out _)) return;
        var stroke = isSelected ? SelectedStrokeBrush : FrustumBrush;
        for (int i = 0; i < 4; i++) { int next = (i + 1) % 4; RentLine(canvas, screenApex.X, screenApex.Y, sc[i].X, sc[i].Y, stroke, 1.0); RentLine(canvas, sc[i].X, sc[i].Y, sc[next].X, sc[next].Y, stroke, 1.0); }
    }

    public static void RenderFirstPersonWeapon3D(Canvas canvas, bool isAds, float recoilKick, float reloadTimer, float muzzleFlashTimer, double sw, double sh)
    {
        var mesh = ModelLoaderService.GetOrLoadMesh("@assets://models/assault_rifle.obj", "Custom");
        Matrix4x4 proj = ComputeProjectionMatrix(55.0f, (float)(sw / Math.Max(1.0, sh)), 0.05f, 10.0f);
        float rad = MathF.PI / 180.0f, rx = (-recoilKick * 12.0f + (reloadTimer > 0.0f ? 26.0f : 0.0f)) * rad, ry = (isAds ? 0.0f : -5.0f) * rad;
        Vector3 gunPos = new(isAds ? 0.0f : 0.28f, (isAds ? -0.15f : -0.24f) - recoilKick * 0.03f - (reloadTimer > 0.0f ? 0.12f : 0.0f), (isAds ? 0.48f : 0.65f) - recoilKick * 0.06f);
        Matrix4x4 world = Matrix4x4.CreateScale(0.24f, 0.24f, 0.32f) * Matrix4x4.CreateFromYawPitchRoll(ry, rx, 0.0f) * Matrix4x4.CreateTranslation(gunPos), mvp = world * proj;
        if (muzzleFlashTimer > 0.0f && ProjectToScreen(Vector3.Transform(new Vector3(0.0f, 0.08f, 1.35f), world), proj, sw, sh, out Point fp, out _))
        {
            var flash = new Ellipse { Width = 44, Height = 44, Fill = GetBrush(225, 250, 204, 21), Stroke = Brushes.OrangeRed, StrokeThickness = 2, IsHitTestVisible = false };
            Canvas.SetLeft(flash, fp.X - 22); Canvas.SetTop(flash, fp.Y - 22); canvas.Children.Add(flash);
        }
        ReusableWeaponTris.Clear();
        Vector3 lightDir = Vector3.Normalize(new Vector3(-0.3f, 0.8f, 0.5f));
        foreach (var face in mesh.Faces)
        {
            if (face.VertexIndexA >= mesh.Vertices.Count || face.VertexIndexB >= mesh.Vertices.Count || face.VertexIndexC >= mesh.Vertices.Count) continue;
            var va = mesh.Vertices[face.VertexIndexA]; var vb = mesh.Vertices[face.VertexIndexB]; var vc = mesh.Vertices[face.VertexIndexC];
            Vector3 pA = new(va.PositionX, va.PositionY, va.PositionZ), pB = new(vb.PositionX, vb.PositionY, vb.PositionZ), pC = new(vc.PositionX, vc.PositionY, vc.PositionZ);
            Vector3 v0 = Vector3.Transform(pA, world), v1 = Vector3.Transform(pB, world), v2 = Vector3.Transform(pC, world);
            Vector3 n = Vector3.TransformNormal(new Vector3(face.NormalX, face.NormalY, face.NormalZ), world);
            if (Vector3.Dot(n, -(v0 + v1 + v2) * (1.0f / 3.0f)) <= 0.0f) continue;
            if (!ProjectToScreen(pA, mvp, sw, sh, out Point s0, out float d0) || !ProjectToScreen(pB, mvp, sw, sh, out Point s1, out float d1) || !ProjectToScreen(pC, mvp, sw, sh, out Point s2, out float d2)) continue;
            float diff = Math.Clamp(0.35f + (0.65f * MathF.Max(0.0f, Vector3.Dot(Vector3.Normalize(n), lightDir))), 0.35f, 1.0f);
            ReusableWeaponTris.Add(((d0 + d1 + d2) / 3.0f, s0, s1, s2, Color.FromRgb((byte)(56 * diff), (byte)(72 * diff), (byte)(94 * diff))));
        }
        ReusableWeaponTris.Sort((a, b) => b.depth.CompareTo(a.depth));
        foreach (var t in ReusableWeaponTris) RentPolygon(canvas, t.p0, t.p1, t.p2, GetBrush(t.col), WeaponStrokeBrush, 0.5);
    }

    private static Color ParseColorHex(string hex)
    {
        if (string.IsNullOrEmpty(hex)) return Color.FromRgb(180, 180, 180);
        string c = hex.Trim().TrimStart('#');
        if (c.Length == 6 && byte.TryParse(c[..2], System.Globalization.NumberStyles.HexNumber, null, out byte r) && byte.TryParse(c.Substring(2, 2), System.Globalization.NumberStyles.HexNumber, null, out byte g) && byte.TryParse(c.Substring(4, 2), System.Globalization.NumberStyles.HexNumber, null, out byte b))
            return Color.FromRgb(r, g, b);
        return Color.FromRgb(180, 180, 180);
    }
}
