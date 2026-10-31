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
        Entity? selectedEntity)
    {
        canvas.Children.Clear();
        if (screenWidth <= 0 || screenHeight <= 0) return;

        DrawPerspectiveGrid(canvas, cameraPosition, cameraYawDegrees, cameraPitchDegrees, fieldOfViewDegrees, screenWidth, screenHeight);

        var projectedTriangles = new List<ProjectedTriangle>();
        Vector3 sunDirection = Vector3.Normalize(new Vector3(0.5f, 1.0f, -0.6f));

        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || !entity.IsVisible) continue;

            if (entity.GetComponent<Mesh3DComponent>() is Mesh3DComponent meshComponent)
            {
                var meshData = ModelLoaderService.GetOrLoadMesh(meshComponent.MeshPath, meshComponent.PrimitiveType);
                var material = entity.GetComponent<Material3DComponent>();
                Color baseColor = ParseColorHex(material?.AlbedoColorHex ?? meshComponent.TintColorHex);

                CollectMeshTriangles(
                    projectedTriangles, entity, meshData, baseColor, meshComponent.IsWireframe,
                    cameraPosition, cameraYawDegrees, cameraPitchDegrees, fieldOfViewDegrees,
                    screenWidth, screenHeight, sunDirection);
            }
            else if (entity.GetComponent<CameraComponent>() is CameraComponent)
            {
                DrawCameraFrustum(canvas, entity, cameraPosition, cameraYawDegrees, cameraPitchDegrees, fieldOfViewDegrees, screenWidth, screenHeight, entity == selectedEntity);
            }
        }

        projectedTriangles.Sort((first, second) => second.DepthZ.CompareTo(first.DepthZ));

        foreach (var triangle in projectedTriangles)
        {
            var polygon = new Polygon
            {
                Points = [triangle.ScreenPointA, triangle.ScreenPointB, triangle.ScreenPointC],
                Fill = triangle.IsWireframe ? Brushes.Transparent : new SolidColorBrush(triangle.ShadedColor),
                Stroke = triangle.IsWireframe ? new SolidColorBrush(triangle.ShadedColor) : new SolidColorBrush(Color.FromArgb(30, 0, 0, 0)),
                StrokeThickness = triangle.IsWireframe ? 1.0 : 0.5,
                Tag = triangle.SourceEntity
            };
            canvas.Children.Add(polygon);
        }
    }

    private static void CollectMeshTriangles(
        List<ProjectedTriangle> triangleList,
        Entity entity,
        MeshData mesh,
        Color baseColor,
        bool isWireframe,
        Vector3 cameraPosition,
        float cameraYawDegrees,
        float cameraPitchDegrees,
        float fieldOfViewDegrees,
        double screenWidth,
        double screenHeight,
        Vector3 sunDirection)
    {
        var worldMatrix = ComputeWorldMatrix(entity.Transform);
        var viewMatrix = ComputeViewMatrix(cameraPosition, cameraYawDegrees, cameraPitchDegrees);
        var viewProjectionMatrix = viewMatrix * ComputeProjectionMatrix(fieldOfViewDegrees, (float)(screenWidth / screenHeight), 0.1f, 1000.0f);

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

            Vector3 faceNormal = Vector3.Normalize(Vector3.Cross(worldPosB - worldPosA, worldPosC - worldPosA));
            Vector3 viewVector = Vector3.Normalize(cameraPosition - worldPosA);

            if (Vector3.Dot(faceNormal, viewVector) <= 0.0f && !isWireframe) continue;

            if (!ProjectToScreen(worldPosA, viewProjectionMatrix, screenWidth, screenHeight, out Point screenPosA, out float depthA)) continue;
            if (!ProjectToScreen(worldPosB, viewProjectionMatrix, screenWidth, screenHeight, out Point screenPosB, out float depthB)) continue;
            if (!ProjectToScreen(worldPosC, viewProjectionMatrix, screenWidth, screenHeight, out Point screenPosC, out float depthC)) continue;

            float lightIntensity = Math.Clamp(0.25f + (0.75f * MathF.Max(0.0f, Vector3.Dot(faceNormal, sunDirection))), 0.1f, 1.0f);
            Color shadedColor = Color.FromRgb(
                (byte)Math.Clamp((int)(baseColor.R * lightIntensity), 0, 255),
                (byte)Math.Clamp((int)(baseColor.G * lightIntensity), 0, 255),
                (byte)Math.Clamp((int)(baseColor.B * lightIntensity), 0, 255));

            triangleList.Add(new ProjectedTriangle
            {
                ScreenPointA = screenPosA,
                ScreenPointB = screenPosB,
                ScreenPointC = screenPosC,
                DepthZ = (depthA + depthB + depthC) / 3.0f,
                ShadedColor = shadedColor,
                IsWireframe = isWireframe,
                SourceEntity = entity
            });
        }
    }

    public static bool ProjectToScreen(
        Vector3 worldPoint,
        Matrix4x4 viewProjectionMatrix,
        double screenWidth,
        double screenHeight,
        out Point screenPoint,
        out float clipDepth)
    {
        screenPoint = new Point(0, 0);
        clipDepth = 0.0f;

        Vector4 clip = Vector4.Transform(new Vector4(worldPoint, 1.0f), viewProjectionMatrix);
        if (clip.W <= 0.001f) return false;

        float normalizedX = clip.X / clip.W;
        float normalizedY = clip.Y / clip.W;
        clipDepth = clip.Z / clip.W;

        if (clipDepth < 0.0f || clipDepth > 1.0f) return false;

        double screenX = ((normalizedX + 1.0) * 0.5) * screenWidth;
        double screenY = ((1.0 - normalizedY) * 0.5) * screenHeight;
        screenPoint = new Point(screenX, screenY);
        return true;
    }

    public static Matrix4x4 ComputeWorldMatrix(TransformComponent transform)
    {
        float toRadians = MathF.PI / 180.0f;
        var rotationQuaternion = Quaternion.CreateFromYawPitchRoll(
            transform.RotationY * toRadians,
            transform.RotationX * toRadians,
            transform.RotationZ * toRadians);

        return Matrix4x4.CreateScale(transform.ScaleX, transform.ScaleY, transform.ScaleZ)
            * Matrix4x4.CreateFromQuaternion(rotationQuaternion)
            * Matrix4x4.CreateTranslation(transform.PositionX, transform.PositionY, transform.PositionZ);
    }

    public static Matrix4x4 ComputeViewMatrix(Vector3 cameraPosition, float yawDegrees, float pitchDegrees)
    {
        float toRadians = MathF.PI / 180.0f;
        float pitchRadians = pitchDegrees * toRadians;
        float yawRadians = yawDegrees * toRadians;

        Vector3 forward = new(
            MathF.Sin(yawRadians) * MathF.Cos(pitchRadians),
            -MathF.Sin(pitchRadians),
            MathF.Cos(yawRadians) * MathF.Cos(pitchRadians));

        forward = Vector3.Normalize(forward);
        return Matrix4x4.CreateLookAt(cameraPosition, cameraPosition + forward, Vector3.UnitY);
    }

    public static Matrix4x4 ComputeProjectionMatrix(float fieldOfViewDegrees, float aspectRatio, float nearPlane, float farPlane)
    {
        float fieldOfViewRadians = fieldOfViewDegrees * (MathF.PI / 180.0f);
        return Matrix4x4.CreatePerspectiveFieldOfView(fieldOfViewRadians, MathF.Max(0.1f, aspectRatio), nearPlane, farPlane);
    }

    private static void DrawPerspectiveGrid(
        Canvas canvas,
        Vector3 cameraPosition,
        float cameraYawDegrees,
        float cameraPitchDegrees,
        float fieldOfViewDegrees,
        double screenWidth,
        double screenHeight)
    {
        var viewMatrix = ComputeViewMatrix(cameraPosition, cameraYawDegrees, cameraPitchDegrees);
        var viewProjectionMatrix = viewMatrix * ComputeProjectionMatrix(fieldOfViewDegrees, (float)(screenWidth / screenHeight), 0.1f, 1000.0f);

        int gridExtent = 10;
        float gridSpacing = 2.0f;

        for (int lineIndex = -gridExtent; lineIndex <= gridExtent; lineIndex++)
        {
            Vector3 startX = new(-gridExtent * gridSpacing, 0.0f, lineIndex * gridSpacing);
            Vector3 endX = new(gridExtent * gridSpacing, 0.0f, lineIndex * gridSpacing);

            if (ProjectToScreen(startX, viewProjectionMatrix, screenWidth, screenHeight, out Point screenStartX, out _) &&
                ProjectToScreen(endX, viewProjectionMatrix, screenWidth, screenHeight, out Point screenEndX, out _))
            {
                canvas.Children.Add(new Line { X1 = screenStartX.X, Y1 = screenStartX.Y, X2 = screenEndX.X, Y2 = screenEndX.Y, Stroke = GridBrush, StrokeThickness = lineIndex == 0 ? 1.5 : 0.8 });
            }

            Vector3 startZ = new(lineIndex * gridSpacing, 0.0f, -gridExtent * gridSpacing);
            Vector3 endZ = new(lineIndex * gridSpacing, 0.0f, gridExtent * gridSpacing);

            if (ProjectToScreen(startZ, viewProjectionMatrix, screenWidth, screenHeight, out Point screenStartZ, out _) &&
                ProjectToScreen(endZ, viewProjectionMatrix, screenWidth, screenHeight, out Point screenEndZ, out _))
            {
                canvas.Children.Add(new Line { X1 = screenStartZ.X, Y1 = screenStartZ.Y, X2 = screenEndZ.X, Y2 = screenEndZ.Y, Stroke = GridBrush, StrokeThickness = lineIndex == 0 ? 1.5 : 0.8 });
            }
        }
    }

    private static void DrawCameraFrustum(
        Canvas canvas,
        Entity cameraEntity,
        Vector3 viewerCameraPosition,
        float viewerYaw,
        float viewerPitch,
        float viewerFov,
        double screenWidth,
        double screenHeight,
        bool isSelected)
    {
        var viewMatrix = ComputeViewMatrix(viewerCameraPosition, viewerYaw, viewerPitch);
        var viewProjectionMatrix = viewMatrix * ComputeProjectionMatrix(viewerFov, (float)(screenWidth / screenHeight), 0.1f, 1000.0f);

        Vector3 cameraWorldPos = new(cameraEntity.Transform.PositionX, cameraEntity.Transform.PositionY, cameraEntity.Transform.PositionZ);
        if (!ProjectToScreen(cameraWorldPos, viewProjectionMatrix, screenWidth, screenHeight, out Point screenApex, out _)) return;

        float toRadians = MathF.PI / 180.0f;
        var rotation = Quaternion.CreateFromYawPitchRoll(cameraEntity.Transform.RotationY * toRadians, cameraEntity.Transform.RotationX * toRadians, cameraEntity.Transform.RotationZ * toRadians);
        Vector3 forward = Vector3.Transform(Vector3.UnitZ, rotation);
        Vector3 up = Vector3.Transform(Vector3.UnitY, rotation);
        Vector3 right = Vector3.Normalize(Vector3.Cross(up, forward));

        float frustumDistance = 4.0f;
        float halfWidth = 2.0f;
        float halfHeight = 1.2f;

        Vector3 farCenter = cameraWorldPos + (forward * frustumDistance);
        Vector3[] corners = [
            farCenter + (up * halfHeight) - (right * halfWidth),
            farCenter + (up * halfHeight) + (right * halfWidth),
            farCenter - (up * halfHeight) + (right * halfWidth),
            farCenter - (up * halfHeight) - (right * halfWidth)
        ];

        Point[] screenCorners = new Point[4];
        for (int cornerIndex = 0; cornerIndex < 4; cornerIndex++)
        {
            if (!ProjectToScreen(corners[cornerIndex], viewProjectionMatrix, screenWidth, screenHeight, out screenCorners[cornerIndex], out _)) return;
        }

        var strokeBrush = isSelected ? new SolidColorBrush(Color.FromRgb(56, 189, 248)) : FrustumBrush;
        for (int cornerIndex = 0; cornerIndex < 4; cornerIndex++)
        {
            int nextCorner = (cornerIndex + 1) % 4;
            canvas.Children.Add(new Line { X1 = screenApex.X, Y1 = screenApex.Y, X2 = screenCorners[cornerIndex].X, Y2 = screenCorners[cornerIndex].Y, Stroke = strokeBrush, StrokeThickness = 1.0 });
            canvas.Children.Add(new Line { X1 = screenCorners[cornerIndex].X, Y1 = screenCorners[cornerIndex].Y, X2 = screenCorners[nextCorner].X, Y2 = screenCorners[nextCorner].Y, Stroke = strokeBrush, StrokeThickness = 1.0 });
        }
    }

    private static Color ParseColorHex(string hex)
    {
        if (string.IsNullOrEmpty(hex)) return Color.FromRgb(180, 180, 180);
        string cleaned = hex.Trim().TrimStart('#');
        if (cleaned.Length == 6 &&
            byte.TryParse(cleaned[..2], System.Globalization.NumberStyles.HexNumber, null, out byte red) &&
            byte.TryParse(cleaned.Substring(2, 2), System.Globalization.NumberStyles.HexNumber, null, out byte green) &&
            byte.TryParse(cleaned.Substring(4, 2), System.Globalization.NumberStyles.HexNumber, null, out byte blue))
        {
            return Color.FromRgb(red, green, blue);
        }
        return Color.FromRgb(180, 180, 180);
    }
}
