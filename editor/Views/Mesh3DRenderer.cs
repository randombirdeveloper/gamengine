using System.Numerics;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Shapes;
using GameEngine.Editor.Models;
using GameEngine.Editor.Services;

namespace GameEngine.Editor.Views;

public static class Mesh3DRenderer
{
    private static readonly Brush GridBrush = new SolidColorBrush(Color.FromArgb(40, 148, 163, 184));
    private static readonly Brush FrustumBrush = new SolidColorBrush(Color.FromArgb(120, 56, 189, 248));

    public static void Render3DScene(
        Canvas canvas,
        Scene scene,
        Vector3 cameraPosition,
        float cameraYawDegrees,
        float cameraPitchDegrees,
        float fieldOfViewDegrees,
        double screenWidth,
        double screenHeight,
        Entity? selectedEntity,
        bool forceWireframe = false)
    {
        canvas.Children.Clear();
        if (screenWidth <= 0 || screenHeight <= 0) return;

        DrawPerspectiveGrid(canvas, cameraPosition, cameraYawDegrees, cameraPitchDegrees, fieldOfViewDegrees, screenWidth, screenHeight);

        var projectedTriangles = new List<ProjectedTriangle>();
        Vector3 sunDirection = Vector3.Normalize(new Vector3(0.45f, 1.0f, -0.55f));
        var viewProjection = ComputeViewMatrix(cameraPosition, cameraYawDegrees, cameraPitchDegrees)
            * ComputeProjectionMatrix(fieldOfViewDegrees, (float)(screenWidth / screenHeight), 0.1f, 1000.0f);

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || !entity.IsVisible) continue;

            if (entity.GetComponent<Mesh3DComponent>() is Mesh3DComponent meshComponent)
            {
                var meshData = ModelLoaderService.GetOrLoadMesh(meshComponent.MeshPath, meshComponent.PrimitiveType);
                var material = entity.GetComponent<Material3DComponent>();
                Color baseColor = ParseColorHex(material?.AlbedoColorHex ?? meshComponent.TintColorHex);

                CollectMeshTriangles(
                    projectedTriangles, entity, meshData, baseColor,
                    meshComponent.IsWireframe || forceWireframe,
                    cameraPosition, viewProjection, screenWidth, screenHeight, sunDirection);
            }
            else if (entity.GetComponent<CameraComponent>() is CameraComponent)
            {
                DrawCameraFrustum(canvas, entity, cameraPosition, cameraYawDegrees, cameraPitchDegrees, fieldOfViewDegrees, screenWidth, screenHeight, entity == selectedEntity);
            }
        }

        projectedTriangles.Sort((first, second) => second.DepthZ.CompareTo(first.DepthZ));

        foreach (var triangle in projectedTriangles)
        {
            bool isSel = triangle.SourceEntity == selectedEntity;
            var polygon = new Polygon
            {
                Points = [triangle.ScreenPointA, triangle.ScreenPointB, triangle.ScreenPointC],
                Fill = triangle.IsWireframe ? Brushes.Transparent : new SolidColorBrush(triangle.ShadedColor),
                Stroke = triangle.IsWireframe
                    ? new SolidColorBrush(triangle.ShadedColor)
                    : (isSel ? new SolidColorBrush(Color.FromArgb(150, 56, 189, 248)) : new SolidColorBrush(Color.FromArgb(35, 15, 23, 42))),
                StrokeThickness = triangle.IsWireframe ? 1.1 : (isSel ? 1.0 : 0.5),
                Tag = triangle.SourceEntity
            };
            canvas.Children.Add(polygon);
        }

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || !entity.IsVisible) continue;
            DrawEntity3DOverlay(canvas, entity, viewProjection, screenWidth, screenHeight, entity == selectedEntity);
        }
    }

    private static void DrawEntity3DOverlay(Canvas canvas, Entity entity, Matrix4x4 vp, double sw, double sh, bool isSelected)
    {
        Vector3 pos = new(entity.Transform.PositionX, entity.Transform.PositionY, entity.Transform.PositionZ);
        if (entity.GetComponent<EnemyComponent>() is { Health: > 0 } enemy &&
            ProjectToScreen(pos + new Vector3(0, Math.Max(1.2f, entity.Transform.ScaleY * 1.1f), 0), vp, sw, sh, out Point hpPt, out _))
        {
            double w = 46.0, ratio = Math.Clamp((double)enemy.Health / Math.Max(1, enemy.MaxHealth), 0.0, 1.0);
            var bar = new Border
            {
                Width = w, Height = 6, Background = new SolidColorBrush(Color.FromArgb(200, 15, 23, 42)),
                BorderBrush = new SolidColorBrush(Color.FromRgb(71, 85, 105)), BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(2),
                Child = new Border { Width = Math.Max(0, (w - 2) * ratio), HorizontalAlignment = HorizontalAlignment.Left, Background = new SolidColorBrush(ratio > 0.4 ? Color.FromRgb(239, 68, 68) : Color.FromRgb(245, 158, 11)) },
                IsHitTestVisible = false
            };
            Canvas.SetLeft(bar, hpPt.X - w / 2.0); Canvas.SetTop(bar, hpPt.Y - 10);
            canvas.Children.Add(bar);
        }

        if (isSelected && ProjectToScreen(pos, vp, sw, sh, out Point centerPt, out _))
        {
            var worldMat = ComputeWorldMatrix(entity.Transform);
            Vector3 fwdTip = Vector3.TransformNormal(new Vector3(0, 0, 1.4f), worldMat) + pos;
            if (ProjectToScreen(fwdTip, vp, sw, sh, out Point fwdPt, out _))
            {
                canvas.Children.Add(new Line { X1 = centerPt.X, Y1 = centerPt.Y, X2 = fwdPt.X, Y2 = fwdPt.Y, Stroke = new SolidColorBrush(Color.FromRgb(250, 204, 21)), StrokeThickness = 2.5, IsHitTestVisible = false });
            }
            var lbl = new Border
            {
                Background = new SolidColorBrush(Color.FromArgb(220, 15, 23, 42)), BorderBrush = new SolidColorBrush(Color.FromRgb(56, 189, 248)),
                BorderThickness = new Thickness(1), CornerRadius = new CornerRadius(3), Padding = new Thickness(6, 2, 6, 2), IsHitTestVisible = false,
                Child = new TextBlock { Text = $"{entity.Name} (Y:{entity.Transform.RotationY:0.#}° Z:{entity.Transform.RotationZ:0.#}°)", Foreground = Brushes.White, FontSize = 10, FontWeight = FontWeights.SemiBold }
            };
            Canvas.SetLeft(lbl, centerPt.X - 45); Canvas.SetTop(lbl, centerPt.Y + 14);
            canvas.Children.Add(lbl);
        }
    }

    private static void CollectMeshTriangles(
        List<ProjectedTriangle> triangleList,
        Entity entity,
        MeshData mesh,
        Color baseColor,
        bool isWireframe,
        Vector3 cameraPosition,
        Matrix4x4 viewProjectionMatrix,
        double screenWidth,
        double screenHeight,
        Vector3 sunDirection)
    {
        var worldMatrix = ComputeWorldMatrix(entity.Transform);

        foreach (var face in mesh.Faces)
        {
            if (face.VertexIndexA >= mesh.Vertices.Count ||
                face.VertexIndexB >= mesh.Vertices.Count ||
                face.VertexIndexC >= mesh.Vertices.Count) continue;

            var localVertA = mesh.Vertices[face.VertexIndexA];
            var localVertB = mesh.Vertices[face.VertexIndexB];
            var localVertC = mesh.Vertices[face.VertexIndexC];

            Vector3 worldPosA = Vector3.Transform(new Vector3(localVertA.PositionX, localVertA.PositionY, localVertA.PositionZ), worldMatrix);
            Vector3 worldPosB = Vector3.Transform(new Vector3(localVertB.PositionX, localVertB.PositionY, localVertB.PositionZ), worldMatrix);
            Vector3 worldPosC = Vector3.Transform(new Vector3(localVertC.PositionX, localVertC.PositionY, localVertC.PositionZ), worldMatrix);

            Vector3 cross = Vector3.Cross(worldPosB - worldPosA, worldPosC - worldPosA);
            if (cross.LengthSquared() < 0.000001f) continue;
            Vector3 faceNormal = Vector3.Normalize(cross);
            Vector3 viewVector = Vector3.Normalize(cameraPosition - ((worldPosA + worldPosB + worldPosC) / 3.0f));
            if (Vector3.Dot(faceNormal, viewVector) < 0.0f) faceNormal = -faceNormal;

            if (!ProjectToScreen(worldPosA, viewProjectionMatrix, screenWidth, screenHeight, out Point screenPosA, out float depthA)) continue;
            if (!ProjectToScreen(worldPosB, viewProjectionMatrix, screenWidth, screenHeight, out Point screenPosB, out float depthB)) continue;
            if (!ProjectToScreen(worldPosC, viewProjectionMatrix, screenWidth, screenHeight, out Point screenPosC, out float depthC)) continue;

            float lightIntensity = Math.Clamp(0.32f + (0.68f * MathF.Max(0.0f, Vector3.Dot(faceNormal, sunDirection))), 0.18f, 1.0f);
            Color shadedColor = Color.FromRgb(
                (byte)Math.Clamp((int)(baseColor.R * lightIntensity), 0, 255),
                (byte)Math.Clamp((int)(baseColor.G * lightIntensity), 0, 255),
                (byte)Math.Clamp((int)(baseColor.B * lightIntensity), 0, 255));

            float camDistSq = Vector3.DistanceSquared(cameraPosition, (worldPosA + worldPosB + worldPosC) / 3.0f);
            triangleList.Add(new ProjectedTriangle
            {
                ScreenPointA = screenPosA,
                ScreenPointB = screenPosB,
                ScreenPointC = screenPosC,
                DepthZ = camDistSq,
                ShadedColor = shadedColor,
                IsWireframe = isWireframe,
                SourceEntity = entity
            });
        }
    }

    public static bool ProjectToScreen(Vector3 worldPoint, Matrix4x4 viewProjectionMatrix, double screenWidth, double screenHeight, out Point screenPoint, out float clipDepth)
    {
        screenPoint = new Point(0, 0); clipDepth = 0.0f;
        Vector4 clip = Vector4.Transform(new Vector4(worldPoint, 1.0f), viewProjectionMatrix);
        if (clip.W <= 0.05f) return false;
        float normalizedX = -clip.X / clip.W, normalizedY = clip.Y / clip.W;
        clipDepth = clip.Z / clip.W;
        if (clipDepth < -0.1f || clipDepth > 1.0f) return false;
        screenPoint = new Point(((normalizedX + 1.0) * 0.5) * screenWidth, ((1.0 - normalizedY) * 0.5) * screenHeight);
        return true;
    }

    public static Matrix4x4 ComputeWorldMatrix(TransformComponent transform)
    {
        float rad = MathF.PI / 180.0f;
        var q = Quaternion.CreateFromYawPitchRoll(transform.RotationY * rad, transform.RotationX * rad, transform.RotationZ * rad);
        return Matrix4x4.CreateScale(transform.ScaleX, transform.ScaleY, transform.ScaleZ) * Matrix4x4.CreateFromQuaternion(q) * Matrix4x4.CreateTranslation(transform.PositionX, transform.PositionY, transform.PositionZ);
    }

    public static Matrix4x4 ComputeViewMatrix(Vector3 cameraPosition, float yawDegrees, float pitchDegrees)
    {
        float rad = MathF.PI / 180.0f, p = pitchDegrees * rad, y = yawDegrees * rad;
        Vector3 forward = Vector3.Normalize(new Vector3(MathF.Sin(y) * MathF.Cos(p), -MathF.Sin(p), MathF.Cos(y) * MathF.Cos(p)));
        return Matrix4x4.CreateLookAt(cameraPosition, cameraPosition + forward, Vector3.UnitY);
    }

    public static Matrix4x4 ComputeProjectionMatrix(float fieldOfViewDegrees, float aspectRatio, float nearPlane, float farPlane) =>
        Matrix4x4.CreatePerspectiveFieldOfView(fieldOfViewDegrees * (MathF.PI / 180.0f), MathF.Max(0.1f, aspectRatio), nearPlane, farPlane);

    private static void DrawPerspectiveGrid(Canvas canvas, Vector3 cameraPosition, float cameraYawDegrees, float cameraPitchDegrees, float fieldOfViewDegrees, double screenWidth, double screenHeight)
    {
        var vp = ComputeViewMatrix(cameraPosition, cameraYawDegrees, cameraPitchDegrees) * ComputeProjectionMatrix(fieldOfViewDegrees, (float)(screenWidth / screenHeight), 0.1f, 1000.0f);
        int gridExtent = 10; float gridSpacing = 2.0f;
        for (int i = -gridExtent; i <= gridExtent; i++)
        {
            Vector3 sx = new(-gridExtent * gridSpacing, 0.0f, i * gridSpacing), ex = new(gridExtent * gridSpacing, 0.0f, i * gridSpacing);
            if (ProjectToScreen(sx, vp, screenWidth, screenHeight, out Point psx, out _) && ProjectToScreen(ex, vp, screenWidth, screenHeight, out Point pex, out _))
                canvas.Children.Add(new Line { X1 = psx.X, Y1 = psx.Y, X2 = pex.X, Y2 = pex.Y, Stroke = GridBrush, StrokeThickness = i == 0 ? 1.5 : 0.8 });
            Vector3 sz = new(i * gridSpacing, 0.0f, -gridExtent * gridSpacing), ez = new(i * gridSpacing, 0.0f, gridExtent * gridSpacing);
            if (ProjectToScreen(sz, vp, screenWidth, screenHeight, out Point psz, out _) && ProjectToScreen(ez, vp, screenWidth, screenHeight, out Point pez, out _))
                canvas.Children.Add(new Line { X1 = psz.X, Y1 = psz.Y, X2 = pez.X, Y2 = pez.Y, Stroke = GridBrush, StrokeThickness = i == 0 ? 1.5 : 0.8 });
        }
    }

    private static void DrawCameraFrustum(Canvas canvas, Entity cameraEntity, Vector3 viewerCameraPosition, float viewerYaw, float viewerPitch, float viewerFov, double screenWidth, double screenHeight, bool isSelected)
    {
        var vp = ComputeViewMatrix(viewerCameraPosition, viewerYaw, viewerPitch) * ComputeProjectionMatrix(viewerFov, (float)(screenWidth / screenHeight), 0.1f, 1000.0f);
        Vector3 camPos = new(cameraEntity.Transform.PositionX, cameraEntity.Transform.PositionY, cameraEntity.Transform.PositionZ);
        if (!ProjectToScreen(camPos, vp, screenWidth, screenHeight, out Point screenApex, out _)) return;
        float rad = MathF.PI / 180.0f;
        var rot = Quaternion.CreateFromYawPitchRoll(cameraEntity.Transform.RotationY * rad, cameraEntity.Transform.RotationX * rad, cameraEntity.Transform.RotationZ * rad);
        Vector3 fwd = Vector3.Transform(Vector3.UnitZ, rot), up = Vector3.Transform(Vector3.UnitY, rot), right = Vector3.Normalize(Vector3.Cross(up, fwd));
        Vector3 far = camPos + (fwd * 4.0f);
        Vector3[] corners = [far + (up * 1.2f) - (right * 2.0f), far + (up * 1.2f) + (right * 2.0f), far - (up * 1.2f) + (right * 2.0f), far - (up * 1.2f) - (right * 2.0f)];
        Point[] sc = new Point[4];
        for (int i = 0; i < 4; i++) if (!ProjectToScreen(corners[i], vp, screenWidth, screenHeight, out sc[i], out _)) return;
        var stroke = isSelected ? new SolidColorBrush(Color.FromRgb(56, 189, 248)) : FrustumBrush;
        for (int i = 0; i < 4; i++)
        {
            int next = (i + 1) % 4;
            canvas.Children.Add(new Line { X1 = screenApex.X, Y1 = screenApex.Y, X2 = sc[i].X, Y2 = sc[i].Y, Stroke = stroke, StrokeThickness = 1.0 });
            canvas.Children.Add(new Line { X1 = sc[i].X, Y1 = sc[i].Y, X2 = sc[next].X, Y2 = sc[next].Y, Stroke = stroke, StrokeThickness = 1.0 });
        }
    }

    public static void RenderFirstPersonWeapon3D(Canvas canvas, bool isAds, float recoilKick, float reloadTimer, float muzzleFlashTimer, double sw, double sh)
    {
        var mesh = ModelLoaderService.GetOrLoadMesh("@assets://models/assault_rifle.obj", "Custom");
        float aspect = (float)(sw / Math.Max(1.0, sh));
        Matrix4x4 proj = ComputeProjectionMatrix(55.0f, aspect, 0.05f, 10.0f);
        float rad = MathF.PI / 180.0f;
        float rx = (-recoilKick * 12.0f + (reloadTimer > 0.0f ? 26.0f : 0.0f)) * rad;
        float ry = (isAds ? 0.0f : -5.0f) * rad;
        Vector3 gunPos = new(isAds ? 0.0f : 0.28f, (isAds ? -0.15f : -0.24f) - recoilKick * 0.03f - (reloadTimer > 0.0f ? 0.12f : 0.0f), (isAds ? 0.48f : 0.65f) - recoilKick * 0.06f);
        Matrix4x4 world = Matrix4x4.CreateScale(0.24f, 0.24f, 0.32f) * Matrix4x4.CreateFromYawPitchRoll(ry, rx, 0.0f) * Matrix4x4.CreateTranslation(gunPos);
        Matrix4x4 mvp = world * proj;

        if (muzzleFlashTimer > 0.0f && ProjectToScreen(Vector3.Transform(new Vector3(0.0f, 0.08f, 1.35f), world), proj, sw, sh, out Point fp, out _))
        {
            var flash = new Ellipse { Width = 44, Height = 44, Fill = new SolidColorBrush(Color.FromArgb(225, 250, 204, 21)), Stroke = Brushes.OrangeRed, StrokeThickness = 2, IsHitTestVisible = false };
            Canvas.SetLeft(flash, fp.X - 22); Canvas.SetTop(flash, fp.Y - 22); canvas.Children.Add(flash);
        }

        var tris = new List<(float depth, Point p0, Point p1, Point p2, Color col)>();
        Vector3 lightDir = Vector3.Normalize(new Vector3(-0.3f, 0.8f, -0.5f));
        foreach (var face in mesh.Faces)
        {
            if (face.VertexIndexA >= mesh.Vertices.Count || face.VertexIndexB >= mesh.Vertices.Count || face.VertexIndexC >= mesh.Vertices.Count) continue;
            var va = mesh.Vertices[face.VertexIndexA]; var vb = mesh.Vertices[face.VertexIndexB]; var vc = mesh.Vertices[face.VertexIndexC];
            Vector3 pA = new(va.PositionX, va.PositionY, va.PositionZ), pB = new(vb.PositionX, vb.PositionY, vb.PositionZ), pC = new(vc.PositionX, vc.PositionY, vc.PositionZ);
            Vector3 v0 = Vector3.Transform(pA, world), v1 = Vector3.Transform(pB, world), v2 = Vector3.Transform(pC, world);
            if (!ProjectToScreen(pA, mvp, sw, sh, out Point s0, out float d0) || !ProjectToScreen(pB, mvp, sw, sh, out Point s1, out float d1) || !ProjectToScreen(pC, mvp, sw, sh, out Point s2, out float d2)) continue;
            Vector3 n = Vector3.Normalize(Vector3.Cross(v1 - v0, v2 - v0));
            float diff = Math.Clamp(MathF.Abs(Vector3.Dot(n, lightDir)), 0.35f, 1.0f);
            tris.Add(((d0 + d1 + d2) / 3.0f, s0, s1, s2, Color.FromRgb((byte)(56 * diff), (byte)(72 * diff), (byte)(94 * diff))));
        }
        tris.Sort((a, b) => b.depth.CompareTo(a.depth));
        foreach (var t in tris)
            canvas.Children.Add(new Polygon { Points = [t.p0, t.p1, t.p2], Fill = new SolidColorBrush(t.col), Stroke = new SolidColorBrush(Color.FromRgb(56, 189, 248)), StrokeThickness = 0.6, IsHitTestVisible = false });
    }

    private static Color ParseColorHex(string hex)
    {
        if (string.IsNullOrEmpty(hex)) return Color.FromRgb(180, 180, 180);
        string c = hex.Trim().TrimStart('#');
        if (c.Length == 6 && byte.TryParse(c[..2], System.Globalization.NumberStyles.HexNumber, null, out byte r) &&
            byte.TryParse(c.Substring(2, 2), System.Globalization.NumberStyles.HexNumber, null, out byte g) &&
            byte.TryParse(c.Substring(4, 2), System.Globalization.NumberStyles.HexNumber, null, out byte b))
            return Color.FromRgb(r, g, b);
        return Color.FromRgb(180, 180, 180);
    }
}
