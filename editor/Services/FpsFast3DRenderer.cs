using System.Globalization;
using System.Numerics;
using System.Windows;
using System.Windows.Media;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public static class FpsFast3DRenderer
{
    private static readonly SolidColorBrush DarkBgBrush = Mesh3DRenderer.GetBrush(11, 15, 25);
    private static readonly SolidColorBrush GridBrush = Mesh3DRenderer.GetBrush(28, 148, 163, 184);
    private static readonly Pen GridPen = CreateFrozenPen(GridBrush, 0.6);
    private static readonly Pen CrosshairPen = CreateFrozenPen(Brushes.LimeGreen, 1.8);
    private static readonly Pen CrosshairHitPen = CreateFrozenPen(Brushes.Red, 2.0);
    private static readonly Pen BulletPlayerPen = CreateFrozenPen(Brushes.Gold, 2.4);
    private static readonly Pen BulletEnemyPen = CreateFrozenPen(Brushes.OrangeRed, 3.0);
    private static readonly SolidColorBrush BulletPlayerTipBrush = Brushes.Cyan;
    private static readonly SolidColorBrush BulletEnemyTipBrush = Brushes.Red;
    private static readonly SolidColorBrush MuzzleFlashBrush = Mesh3DRenderer.GetBrush(225, 250, 204, 21);
    private static readonly Pen MuzzleFlashPen = CreateFrozenPen(Brushes.OrangeRed, 1.5);
    private static readonly Typeface HudTypeface = new(new FontFamily("Segoe UI"), FontStyles.Normal, FontWeights.Bold, FontStretches.Normal);
    private static readonly MeshData LowPolyPlaneMesh = Mesh3DRenderer.CreateLowPolyPlane();
    private static readonly List<ProjectedTriangle> ReusableTriangles = new(2048);
    private static readonly List<(float depth, Point p0, Point p1, Point p2, Color col)> ReusableWeaponTris = new(256);
    private static readonly Comparison<ProjectedTriangle> DepthDesc = (a, b) => b.DepthZ.CompareTo(a.DepthZ);

    private static Pen CreateFrozenPen(Brush brush, double thickness)
    {
        var pen = new Pen(brush, thickness);
        pen.Freeze();
        return pen;
    }

    public static void Render(DrawingContext dc, Scene scene, Entity hero, FpsSimulationState state, int hp, int maxHp, int gold, List<SimFloatText> texts, double sw, double sh)
    {
        if (sw <= 0 || sh <= 0) return;
        dc.DrawRectangle(DarkBgBrush, null, new Rect(0, 0, sw, sh));
        float eyeH = state.Stance switch { 1 => 0.95f, 2 => 0.35f, 3 => 1.55f, _ => 1.65f };
        float fov = state.IsAds ? 42.0f : 65.0f;
        Vector3 camFwd = Mesh3DRenderer.GetCameraForward(state.Yaw, state.Pitch);
        Vector3 camPos = state.IsThirdPerson
            ? new Vector3(hero.Transform.PositionX, hero.Transform.PositionY + eyeH + 0.30f, hero.Transform.PositionZ) - camFwd * 3.2f + Vector3.Normalize(Vector3.Cross(camFwd, Vector3.UnitY)) * 0.70f
            : new Vector3(hero.Transform.PositionX, hero.Transform.PositionY + eyeH, hero.Transform.PositionZ);

        Matrix4x4 vp = Mesh3DRenderer.ComputeViewMatrix(camPos, state.Yaw, state.Pitch) * Mesh3DRenderer.ComputeProjectionMatrix(fov, (float)(sw / Math.Max(1.0, sh)), 0.1f, 1000.0f);
        DrawPerspectiveGrid(dc, camPos, camFwd, vp, sw, sh);
        CollectAndDrawTriangles(dc, scene, hero, state, camPos, camFwd, vp, sw, sh);
        DrawEnemyBars(dc, scene, camPos, camFwd, vp, sw, sh);
        if (!state.IsThirdPerson) DrawWeapon3D(dc, state, sw, sh);
        DrawBullets(dc, state.Bullets, vp, sw, sh);
        DrawCrosshair(dc, state, sw, sh);
        DrawFloatingTexts(dc, texts, sw, sh);
        FpsFast3DHudRenderer.DrawHud(dc, state, hp, maxHp, sw, sh);
    }

    private static void DrawPerspectiveGrid(DrawingContext dc, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, double sw, double sh)
    {
        const int gridExtent = 8;
        const float gridSpacing = 2.0f;
        StreamGeometry geom = new();
        using (var gc = geom.Open())
        {
            for (int i = -gridExtent; i <= gridExtent; i++)
            {
                AddGridLine(gc, new(-gridExtent * gridSpacing, 0.0f, i * gridSpacing), new(gridExtent * gridSpacing, 0.0f, i * gridSpacing), camPos, camFwd, vp, sw, sh);
                AddGridLine(gc, new(i * gridSpacing, 0.0f, -gridExtent * gridSpacing), new(i * gridSpacing, 0.0f, gridExtent * gridSpacing), camPos, camFwd, vp, sw, sh);
            }
        }
        geom.Freeze();
        dc.DrawGeometry(null, GridPen, geom);
    }

    private static void AddGridLine(StreamGeometryContext gc, Vector3 a, Vector3 b, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, double sw, double sh)
    {
        float da = Vector3.Dot(a - camPos, camFwd) - 0.15f, db = Vector3.Dot(b - camPos, camFwd) - 0.15f;
        if (da < 0.0f && db < 0.0f) return;
        if (da < 0.0f) a = Vector3.Lerp(a, b, da / (da - db)); else if (db < 0.0f) b = Vector3.Lerp(a, b, da / (da - db));
        if (Mesh3DRenderer.ProjectToScreen(a, vp, sw, sh, out Point pa, out _) && Mesh3DRenderer.ProjectToScreen(b, vp, sw, sh, out Point pb, out _))
        {
            gc.BeginFigure(pa, false, false);
            gc.LineTo(pb, true, false);
        }
    }

    private static void CollectAndDrawTriangles(DrawingContext dc, Scene scene, Entity hero, FpsSimulationState state, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, double sw, double sh)
    {
        ReusableTriangles.Clear();
        Vector3 sun = Vector3.Normalize(new Vector3(0.40f, 1.0f, -0.60f));
        Span<Vector3> clipped = stackalloc Vector3[4];
        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || !entity.IsVisible || entity.GetComponent<Mesh3DComponent>() is not Mesh3DComponent mc) continue;
            Vector3 entPos = new(entity.Transform.PositionX, entity.Transform.PositionY, entity.Transform.PositionZ);
            if (entity != hero)
            {
                Vector3 toEnt = entPos - camPos;
                float distSq = toEnt.LengthSquared();
                if (distSq > 45.0f * 45.0f) continue;
                if (distSq > 3.0f && Vector3.Dot(camFwd, toEnt / MathF.Sqrt(distSq)) < 0.12f) continue;
            }
            var mesh = mc.PrimitiveType.Equals("Plane", StringComparison.OrdinalIgnoreCase) ? LowPolyPlaneMesh : ModelLoaderService.GetOrLoadMesh(mc.MeshPath, mc.PrimitiveType);
            Color baseColor = Mesh3DRenderer.ParseColorHex(entity.GetComponent<Material3DComponent>()?.AlbedoColorHex ?? mc.TintColorHex);
            Matrix4x4 world = Mesh3DRenderer.ComputeWorldMatrix(entity.Transform);
            AppendMeshTriangles(mesh, world, baseColor, mc.IsWireframe, entity, camPos, camFwd, vp, sun, sw, sh, clipped);
            if (ReusableTriangles.Count >= 1800) break;
        }

        if (state.IsThirdPerson)
        {
            float playerYawRad = state.Yaw * (MathF.PI / 180.0f);
            Matrix4x4 heroWorld = Matrix4x4.CreateRotationY(playerYawRad) * Matrix4x4.CreateTranslation(new Vector3(hero.Transform.PositionX, hero.Transform.PositionY, hero.Transform.PositionZ));
            var bodyMesh = ModelLoaderService.GetOrLoadMesh("@assets://models/character_full.obj", "Custom");
            AppendMeshTriangles(bodyMesh, heroWorld, Color.FromRgb(56, 189, 248), false, hero, camPos, camFwd, vp, sun, sw, sh, clipped);
            if (state.Equipment.HasBackpack)
            {
                var bpMesh = ModelLoaderService.GetOrLoadMesh("@assets://models/equipment_backpack.obj", "Custom");
                AppendMeshTriangles(bpMesh, heroWorld, Color.FromRgb(217, 119, 6), false, hero, camPos, camFwd, vp, sun, sw, sh, clipped);
            }
        }

        ReusableTriangles.Sort(DepthDesc);
        foreach (var tri in ReusableTriangles)
        {
            StreamGeometry geom = new();
            using (var ctx = geom.Open())
            {
                ctx.BeginFigure(tri.ScreenPointA, true, true);
                ctx.LineTo(tri.ScreenPointB, true, false);
                ctx.LineTo(tri.ScreenPointC, true, false);
            }
            geom.Freeze();
            var brush = Mesh3DRenderer.GetBrush(tri.ShadedColor);
            dc.DrawGeometry(tri.IsWireframe ? null : brush, tri.IsWireframe ? CreateFrozenPen(brush, 1.0) : null, geom);
        }
    }

    private static void AppendMeshTriangles(MeshData mesh, Matrix4x4 world, Color baseColor, bool isWireframe, Entity entity, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, Vector3 sun, double sw, double sh, Span<Vector3> clipped)
    {
        bool cull = !isWireframe && !mesh.Name.Equals("Plane", StringComparison.OrdinalIgnoreCase);
        foreach (var face in mesh.Faces)
        {
            if (face.VertexIndexA >= mesh.Vertices.Count || face.VertexIndexB >= mesh.Vertices.Count || face.VertexIndexC >= mesh.Vertices.Count) continue;
            var va = mesh.Vertices[face.VertexIndexA]; var vb = mesh.Vertices[face.VertexIndexB]; var vc = mesh.Vertices[face.VertexIndexC];
            Vector3 wA = Vector3.Transform(new Vector3(va.PositionX, va.PositionY, va.PositionZ), world);
            Vector3 wB = Vector3.Transform(new Vector3(vb.PositionX, vb.PositionY, vb.PositionZ), world);
            Vector3 wC = Vector3.Transform(new Vector3(vc.PositionX, vc.PositionY, vc.PositionZ), world);
            Vector3 normal = Vector3.TransformNormal(new Vector3(face.NormalX, face.NormalY, face.NormalZ), world);
            if (normal.LengthSquared() < 0.000001f) normal = Vector3.Cross(wC - wA, wB - wA);
            if (normal.LengthSquared() < 0.000001f) continue;
            normal = Vector3.Normalize(normal);
            Vector3 toCam = camPos - ((wA + wB + wC) * (1.0f / 3.0f));
            if (cull) { if (Vector3.Dot(normal, toCam) <= 0.0f) continue; }
            else if (Vector3.Dot(normal, toCam) < 0.0f) normal = -normal;
            int count = Mesh3DRenderer.ClipTriangleNearPlane(wA, wB, wC, camPos, camFwd, 0.15f, clipped);
            if (count < 3) continue;
            float diff = Math.Clamp(0.30f + (0.70f * MathF.Max(0.0f, Vector3.Dot(normal, sun))), 0.20f, 1.0f);
            Color shaded = Color.FromRgb((byte)(baseColor.R * diff), (byte)(baseColor.G * diff), (byte)(baseColor.B * diff));
            for (int t = 0; t < count - 2; t++)
            {
                Vector3 p0 = clipped[0], p1 = clipped[t + 1], p2 = clipped[t + 2];
                if (!Mesh3DRenderer.ProjectToScreen(p0, vp, sw, sh, out Point sA, out _) || !Mesh3DRenderer.ProjectToScreen(p1, vp, sw, sh, out Point sB, out _) || !Mesh3DRenderer.ProjectToScreen(p2, vp, sw, sh, out Point sC, out _)) continue;
                ReusableTriangles.Add(new ProjectedTriangle { ScreenPointA = sA, ScreenPointB = sB, ScreenPointC = sC, DepthZ = Vector3.DistanceSquared(camPos, (p0 + p1 + p2) * (1.0f / 3.0f)), ShadedColor = shaded, IsWireframe = isWireframe, SourceEntity = entity });
            }
        }
    }

    private static void DrawEnemyBars(DrawingContext dc, Scene scene, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, double sw, double sh)
    {
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible || ent.GetComponent<EnemyComponent>() is not { Health: > 0 } ec) continue;
            Vector3 pos = new(ent.Transform.PositionX, ent.Transform.PositionY + Math.Max(1.4f, ent.Transform.ScaleY * 1.8f), ent.Transform.PositionZ);
            Vector3 toEnt = pos - camPos;
            if (toEnt.LengthSquared() > 32.0f * 32.0f || Vector3.Dot(camFwd, Vector3.Normalize(toEnt)) < 0.25f) continue;
            if (!Mesh3DRenderer.ProjectToScreen(pos, vp, sw, sh, out Point hpPt, out _) || hpPt.X < -50 || hpPt.X > sw + 50 || hpPt.Y < -30 || hpPt.Y > sh + 30) continue;
            double w = 42.0, ratio = Math.Clamp((double)ec.Health / Math.Max(1, ec.MaxHealth), 0.0, 1.0);
            dc.DrawRoundedRectangle(Mesh3DRenderer.GetBrush(30, 41, 59), CreateFrozenPen(Mesh3DRenderer.GetBrush(100, 116, 139), 0.8), new Rect(hpPt.X - w * 0.5, hpPt.Y - 8, w, 5), 2, 2);
            dc.DrawRoundedRectangle(ratio > 0.35 ? Mesh3DRenderer.GetBrush(239, 68, 68) : Mesh3DRenderer.GetBrush(245, 158, 11), null, new Rect(hpPt.X - w * 0.5 + 1, hpPt.Y - 7, Math.Max(0, (w - 2) * ratio), 3), 2, 2);
        }
    }

    private static void DrawWeapon3D(DrawingContext dc, FpsSimulationState state, double sw, double sh)
    {
        var wp = state.ActiveWeapon;
        var mesh = ModelLoaderService.GetOrLoadMesh(wp.MeshPath, "Custom");
        Matrix4x4 proj = Mesh3DRenderer.ComputeProjectionMatrix(55.0f, (float)(sw / Math.Max(1.0, sh)), 0.05f, 10.0f);
        float rad = MathF.PI / 180.0f;
        float rx = (-state.RecoilKick * 10.0f + (state.ReloadTimer > 0.0f ? 20.0f : 0.0f)) * rad;
        float ry = (state.IsAds ? 0.0f : -3.5f) * rad;
        Vector3 gunPos = new(
            state.IsAds ? 0.0f : 0.22f,
            (state.IsAds ? -0.14f : -0.22f) - state.RecoilKick * 0.02f - (state.ReloadTimer > 0.0f ? 0.08f : 0.0f),
            (state.IsAds ? 0.38f : 0.48f) - state.RecoilKick * 0.04f
        );
        Matrix4x4 world = Matrix4x4.CreateScale(0.38f, 0.38f, 0.38f) * Matrix4x4.CreateFromYawPitchRoll(ry, rx, 0.0f) * Matrix4x4.CreateTranslation(gunPos);
        Matrix4x4 mvp = world * proj;
        if (state.MuzzleFlashTimer > 0.0f && Mesh3DRenderer.ProjectToScreen(Vector3.Transform(new Vector3(0.0f, 0.08f, 0.85f), world), proj, sw, sh, out Point fp, out _))
            dc.DrawEllipse(MuzzleFlashBrush, MuzzleFlashPen, fp, 18, 18);
        ReusableWeaponTris.Clear();
        Vector3 light = Vector3.Normalize(new Vector3(-0.3f, 0.8f, 0.5f));
        foreach (var face in mesh.Faces)
        {
            if (face.VertexIndexA >= mesh.Vertices.Count || face.VertexIndexB >= mesh.Vertices.Count || face.VertexIndexC >= mesh.Vertices.Count) continue;
            var va = mesh.Vertices[face.VertexIndexA]; var vb = mesh.Vertices[face.VertexIndexB]; var vc = mesh.Vertices[face.VertexIndexC];
            Vector3 pA = new(va.PositionX, va.PositionY, va.PositionZ), pB = new(vb.PositionX, vb.PositionY, vb.PositionZ), pC = new(vc.PositionX, vc.PositionY, vc.PositionZ);
            Vector3 v0 = Vector3.Transform(pA, world), v1 = Vector3.Transform(pB, world), v2 = Vector3.Transform(pC, world);
            Vector3 n = Vector3.TransformNormal(new Vector3(face.NormalX, face.NormalY, face.NormalZ), world);
            if (Vector3.Dot(n, -(v0 + v1 + v2) * (1.0f / 3.0f)) <= 0.0f) continue;
            if (!Mesh3DRenderer.ProjectToScreen(pA, mvp, sw, sh, out Point s0, out float d0) || !Mesh3DRenderer.ProjectToScreen(pB, mvp, sw, sh, out Point s1, out float d1) || !Mesh3DRenderer.ProjectToScreen(pC, mvp, sw, sh, out Point s2, out float d2)) continue;
            float diff = Math.Clamp(0.35f + (0.65f * MathF.Max(0.0f, Vector3.Dot(Vector3.Normalize(n), light))), 0.35f, 1.0f);
            ReusableWeaponTris.Add(((d0 + d1 + d2) * (1.0f / 3.0f), s0, s1, s2, Color.FromRgb((byte)(50 * diff), (byte)(58 * diff), (byte)(68 * diff))));
        }
        ReusableWeaponTris.Sort((a, b) => b.depth.CompareTo(a.depth));
        foreach (var t in ReusableWeaponTris)
        {
            StreamGeometry geom = new();
            using (var ctx = geom.Open())
            {
                ctx.BeginFigure(t.p0, true, true);
                ctx.LineTo(t.p1, true, false);
                ctx.LineTo(t.p2, true, false);
            }
            geom.Freeze();
            dc.DrawGeometry(Mesh3DRenderer.GetBrush(t.col), null, geom);
        }
    }

    private static void DrawBullets(DrawingContext dc, List<FpsBullet> bullets, Matrix4x4 vp, double sw, double sh)
    {
        foreach (var b in bullets)
        {
            if (Mesh3DRenderer.ProjectToScreen(b.Position, vp, sw, sh, out Point p1, out _) && Mesh3DRenderer.ProjectToScreen(b.Position - Vector3.Normalize(b.Velocity) * 1.1f, vp, sw, sh, out Point p2, out _))
            {
                dc.DrawLine(b.IsPlayerBullet ? BulletPlayerPen : BulletEnemyPen, p1, p2);
                dc.DrawEllipse(b.IsPlayerBullet ? BulletPlayerTipBrush : BulletEnemyTipBrush, null, p1, 2.5, 2.5);
            }
        }
    }

    private static void DrawCrosshair(DrawingContext dc, FpsSimulationState state, double sw, double sh)
    {
        double cx = sw * 0.5, cy = sh * 0.5, gap = state.IsAds ? 3.5 : 8.0 + state.RecoilKick * 10.0;
        Pen chPen = state.HitMarkerTimer > 0 ? CrosshairHitPen : CrosshairPen;
        dc.DrawLine(chPen, new Point(cx - gap - 7, cy), new Point(cx - gap, cy));
        dc.DrawLine(chPen, new Point(cx + gap, cy), new Point(cx + gap + 7, cy));
        dc.DrawLine(chPen, new Point(cx, cy - gap - 7), new Point(cx, cy - gap));
        dc.DrawLine(chPen, new Point(cx, cy + gap), new Point(cx, cy + gap + 7));
    }

    private static void DrawFloatingTexts(DrawingContext dc, List<SimFloatText> texts, double sw, double sh)
    {
        double cx = sw * 0.5, cy = sh * 0.5;
        foreach (var t in texts)
        {
            var ft = new FormattedText(t.Text, CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HudTypeface, 12.5, t.Color, 1.0);
            dc.DrawText(ft, new Point(cx - ft.Width * 0.5, cy - 45 - (1.2 - t.Life) * 30));
        }
    }
}
