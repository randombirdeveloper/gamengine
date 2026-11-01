using System.Globalization;
using System.Numerics;
using System.Windows;
using System.Windows.Media;
using GameEngine.Editor.Models;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public static class FpsFast3DRenderer
{
    private static readonly SolidColorBrush DarkBgBrush = Mesh3DRenderer.GetBrush(15, 23, 42);
    private static readonly SolidColorBrush GridBrush = Mesh3DRenderer.GetBrush(40, 148, 163, 184);
    private static readonly Pen GridPen = CreateFrozenPen(GridBrush, 0.8);
    private static readonly Pen CrosshairPen = CreateFrozenPen(Brushes.LimeGreen, 2.0);
    private static readonly Pen CrosshairHitPen = CreateFrozenPen(Brushes.Red, 2.0);
    private static readonly Pen BulletPlayerPen = CreateFrozenPen(Brushes.Gold, 2.8);
    private static readonly Pen BulletEnemyPen = CreateFrozenPen(Brushes.OrangeRed, 3.5);
    private static readonly SolidColorBrush BulletPlayerTipBrush = Brushes.Cyan;
    private static readonly SolidColorBrush BulletEnemyTipBrush = Brushes.Red;
    private static readonly SolidColorBrush MuzzleFlashBrush = Mesh3DRenderer.GetBrush(225, 250, 204, 21);
    private static readonly Pen MuzzleFlashPen = CreateFrozenPen(Brushes.OrangeRed, 2.0);
    private static readonly SolidColorBrush HudBgBrush = Mesh3DRenderer.GetBrush(225, 15, 23, 42);
    private static readonly Pen HudBorderPen = CreateFrozenPen(Mesh3DRenderer.GetBrush(56, 189, 248), 1.5);
    private static readonly SolidColorBrush BarBgBrush = Mesh3DRenderer.GetBrush(30, 41, 59);
    private static readonly Pen BarBorderPen = CreateFrozenPen(Mesh3DRenderer.GetBrush(100, 116, 139), 1.0);
    private static readonly SolidColorBrush HpBarBrush = Mesh3DRenderer.GetBrush(34, 197, 94);
    private static readonly SolidColorBrush ArmorBarBrush = Mesh3DRenderer.GetBrush(59, 130, 246);
    private static readonly SolidColorBrush HelmetBarBrush = Mesh3DRenderer.GetBrush(16, 185, 129);
    private static readonly SolidColorBrush HelpBgBrush = Mesh3DRenderer.GetBrush(195, 15, 23, 42);
    private static readonly SolidColorBrush HelpTextBrush = Mesh3DRenderer.GetBrush(148, 163, 184);
    private static readonly Typeface HudTypeface = new(new FontFamily("Segoe UI"), FontStyles.Normal, FontWeights.Bold, FontStretches.Normal);
    private static readonly Typeface HelpTypeface = new(new FontFamily("Segoe UI"), FontStyles.Normal, FontWeights.Normal, FontStretches.Normal);
    private static readonly MeshData LowPolyPlaneMesh = Mesh3DRenderer.CreateLowPolyPlane();
    private static readonly List<ProjectedTriangle> ReusableTriangles = new(1024);
    private static readonly List<(float depth, Point p0, Point p1, Point p2, Color col)> ReusableWeaponTris = new(128);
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
        float eyeH = state.IsCrouching ? 0.95f : 1.65f, fov = state.IsAds ? 42.0f : 65.0f;
        Vector3 camPos = new(hero.Transform.PositionX, hero.Transform.PositionY + eyeH, hero.Transform.PositionZ);
        Vector3 camFwd = Mesh3DRenderer.GetCameraForward(state.Yaw, state.Pitch);
        Matrix4x4 vp = Mesh3DRenderer.ComputeViewMatrix(camPos, state.Yaw, state.Pitch) * Mesh3DRenderer.ComputeProjectionMatrix(fov, (float)(sw / Math.Max(1.0, sh)), 0.1f, 1000.0f);
        DrawPerspectiveGrid(dc, camPos, camFwd, vp, sw, sh);
        CollectAndDrawTriangles(dc, scene, camPos, camFwd, vp, sw, sh);
        DrawEnemyBars(dc, scene, vp, sw, sh);
        DrawWeapon3D(dc, state, sw, sh);
        DrawBullets(dc, state.Bullets, vp, sw, sh);
        DrawCrosshair(dc, state, sw, sh);
        DrawFloatingTexts(dc, texts, sw, sh);
        DrawHud(dc, state, hp, maxHp, sw, sh);
    }

    private static void DrawPerspectiveGrid(DrawingContext dc, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, double sw, double sh)
    {
        const int gridExtent = 10;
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

    private static void CollectAndDrawTriangles(DrawingContext dc, Scene scene, Vector3 camPos, Vector3 camFwd, Matrix4x4 vp, double sw, double sh)
    {
        ReusableTriangles.Clear();
        Vector3 sun = Vector3.Normalize(new Vector3(0.45f, 1.0f, -0.55f));
        Span<Vector3> clipped = stackalloc Vector3[4];
        foreach (var entity in scene.RootEntities)
        {
            if (!entity.IsActive || !entity.IsVisible || entity.GetComponent<Mesh3DComponent>() is not Mesh3DComponent mc) continue;
            var mesh = mc.PrimitiveType.Equals("Plane", StringComparison.OrdinalIgnoreCase) ? LowPolyPlaneMesh : ModelLoaderService.GetOrLoadMesh(mc.MeshPath, mc.PrimitiveType);
            Color baseColor = Mesh3DRenderer.ParseColorHex(entity.GetComponent<Material3DComponent>()?.AlbedoColorHex ?? mc.TintColorHex);
            Matrix4x4 world = Mesh3DRenderer.ComputeWorldMatrix(entity.Transform);
            bool cull = !mc.IsWireframe && !mesh.Name.Equals("Plane", StringComparison.OrdinalIgnoreCase);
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
                float diff = Math.Clamp(0.32f + (0.68f * MathF.Max(0.0f, Vector3.Dot(normal, sun))), 0.18f, 1.0f);
                Color shaded = Color.FromRgb((byte)(baseColor.R * diff), (byte)(baseColor.G * diff), (byte)(baseColor.B * diff));
                for (int t = 0; t < count - 2; t++)
                {
                    Vector3 p0 = clipped[0], p1 = clipped[t + 1], p2 = clipped[t + 2];
                    if (!Mesh3DRenderer.ProjectToScreen(p0, vp, sw, sh, out Point sA, out _) || !Mesh3DRenderer.ProjectToScreen(p1, vp, sw, sh, out Point sB, out _) || !Mesh3DRenderer.ProjectToScreen(p2, vp, sw, sh, out Point sC, out _)) continue;
                    ReusableTriangles.Add(new ProjectedTriangle { ScreenPointA = sA, ScreenPointB = sB, ScreenPointC = sC, DepthZ = Vector3.DistanceSquared(camPos, (p0 + p1 + p2) * (1.0f / 3.0f)), ShadedColor = shaded, IsWireframe = mc.IsWireframe, SourceEntity = entity });
                }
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

    private static void DrawEnemyBars(DrawingContext dc, Scene scene, Matrix4x4 vp, double sw, double sh)
    {
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible || ent.GetComponent<EnemyComponent>() is not { Health: > 0 } ec) continue;
            Vector3 pos = new(ent.Transform.PositionX, ent.Transform.PositionY + Math.Max(1.2f, ent.Transform.ScaleY * 1.1f), ent.Transform.PositionZ);
            if (!Mesh3DRenderer.ProjectToScreen(pos, vp, sw, sh, out Point hpPt, out _) || hpPt.X < -60 || hpPt.X > sw + 60 || hpPt.Y < -40 || hpPt.Y > sh + 40) continue;
            double w = 46.0, ratio = Math.Clamp((double)ec.Health / Math.Max(1, ec.MaxHealth), 0.0, 1.0);
            dc.DrawRoundedRectangle(BarBgBrush, BarBorderPen, new Rect(hpPt.X - w * 0.5, hpPt.Y - 10, w, 6), 2, 2);
            dc.DrawRoundedRectangle(ratio > 0.4 ? Mesh3DRenderer.GetBrush(239, 68, 68) : Mesh3DRenderer.GetBrush(245, 158, 11), null, new Rect(hpPt.X - w * 0.5 + 1, hpPt.Y - 9, Math.Max(0, (w - 2) * ratio), 4), 2, 2);
        }
    }

    private static void DrawWeapon3D(DrawingContext dc, FpsSimulationState state, double sw, double sh)
    {
        var mesh = ModelLoaderService.GetOrLoadMesh("@assets://models/assault_rifle.obj", "Custom");
        Matrix4x4 proj = Mesh3DRenderer.ComputeProjectionMatrix(55.0f, (float)(sw / Math.Max(1.0, sh)), 0.05f, 10.0f);
        float rad = MathF.PI / 180.0f, rx = (-state.RecoilKick * 12.0f + (state.ReloadTimer > 0.0f ? 26.0f : 0.0f)) * rad, ry = (state.IsAds ? 0.0f : 4.0f) * rad;
        Vector3 gunPos = new(state.IsAds ? 0.0f : -0.28f, (state.IsAds ? -0.15f : -0.24f) - state.RecoilKick * 0.03f - (state.ReloadTimer > 0.0f ? 0.12f : 0.0f), (state.IsAds ? 0.48f : 0.65f) - state.RecoilKick * 0.06f);
        Matrix4x4 world = Matrix4x4.CreateScale(0.24f, 0.24f, 0.32f) * Matrix4x4.CreateFromYawPitchRoll(ry, rx, 0.0f) * Matrix4x4.CreateTranslation(gunPos), mvp = world * proj;
        if (state.MuzzleFlashTimer > 0.0f && Mesh3DRenderer.ProjectToScreen(Vector3.Transform(new Vector3(0.0f, 0.08f, 1.35f), world), proj, sw, sh, out Point fp, out _))
            dc.DrawEllipse(MuzzleFlashBrush, MuzzleFlashPen, fp, 22, 22);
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
            ReusableWeaponTris.Add(((d0 + d1 + d2) * (1.0f / 3.0f), s0, s1, s2, Color.FromRgb((byte)(56 * diff), (byte)(72 * diff), (byte)(94 * diff))));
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
            dc.DrawGeometry(Mesh3DRenderer.GetBrush(t.col), CreateFrozenPen(Mesh3DRenderer.GetBrush(180, 56, 189, 248), 0.5), geom);
        }
    }

    private static void DrawBullets(DrawingContext dc, List<FpsBullet> bullets, Matrix4x4 vp, double sw, double sh)
    {
        foreach (var b in bullets)
        {
            if (Mesh3DRenderer.ProjectToScreen(b.Position, vp, sw, sh, out Point p1, out _) && Mesh3DRenderer.ProjectToScreen(b.Position - Vector3.Normalize(b.Velocity) * 1.1f, vp, sw, sh, out Point p2, out _))
            {
                dc.DrawLine(b.IsPlayerBullet ? BulletPlayerPen : BulletEnemyPen, p1, p2);
                dc.DrawEllipse(b.IsPlayerBullet ? BulletPlayerTipBrush : BulletEnemyTipBrush, null, p1, 3, 3);
            }
        }
    }

    private static void DrawCrosshair(DrawingContext dc, FpsSimulationState state, double sw, double sh)
    {
        double cx = sw * 0.5, cy = sh * 0.5, gap = state.IsAds ? 4.0 : 10.0 + state.RecoilKick * 12.0;
        Pen chPen = state.HitMarkerTimer > 0 ? CrosshairHitPen : CrosshairPen;
        dc.DrawLine(chPen, new Point(cx - gap - 8, cy), new Point(cx - gap, cy));
        dc.DrawLine(chPen, new Point(cx + gap, cy), new Point(cx + gap + 8, cy));
        dc.DrawLine(chPen, new Point(cx, cy - gap - 8), new Point(cx, cy - gap));
        dc.DrawLine(chPen, new Point(cx, cy + gap), new Point(cx, cy + gap + 8));
    }

    private static void DrawFloatingTexts(DrawingContext dc, List<SimFloatText> texts, double sw, double sh)
    {
        double cx = sw * 0.5, cy = sh * 0.5;
        foreach (var t in texts)
        {
            var ft = new FormattedText(t.Text, CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HudTypeface, 13.0, t.Color, 1.0);
            dc.DrawText(ft, new Point(cx - ft.Width * 0.5, cy - 50 - (1.2 - t.Life) * 35));
        }
    }

    private static void DrawHud(DrawingContext dc, FpsSimulationState state, int hp, int maxHp, double sw, double sh)
    {
        string stance = state.ReloadTimer > 0 ? "ŞARJÖR DEĞİŞTİRİLİYOR..." : (state.IsCrouching ? "EĞİLDİ (CROUCH)" : (state.IsAds ? "NİŞAN (ADS)" : "AYAKTA"));
        string info = $"MERMİ: {state.MagAmmo}/{state.ReserveAmmo}  |  SKOR: {state.Score}  |  [{stance}]";
        var ftInfo = new FormattedText(info, CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HudTypeface, 11.5, Brushes.White, 1.0);
        double barWidth = 64.0, totalHudW = 12.0 + 3.0 * (barWidth + 70.0) + ftInfo.Width + 24.0;
        dc.DrawRoundedRectangle(HudBgBrush, HudBorderPen, new Rect(14, 12, totalHudW, 30), 6, 6);
        double curX = 26.0, barY = 21.0;
        DrawBar(dc, $"CAN {hp}/{maxHp}", (double)hp / Math.Max(1, maxHp), HpBarBrush, ref curX, barY, barWidth);
        DrawBar(dc, $"ZIRH {state.Armor}", state.Armor / 100.0, ArmorBarBrush, ref curX, barY, barWidth);
        DrawBar(dc, $"KASK {state.Helmet}", state.Helmet / 100.0, HelmetBarBrush, ref curX, barY, barWidth);
        dc.DrawText(ftInfo, new Point(curX + 6, 19));
        var ftHelp = new FormattedText("WASD: Hareket | Fare: Nişan | Sol Tık: Ateş | Sağ Tık/F: Dürbün (ADS) | Space: Zıpla | R: Şarjör | C: Çömelme | Esc: İmleç Kilidi", CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HelpTypeface, 10.0, HelpTextBrush, 1.0);
        dc.DrawRoundedRectangle(HelpBgBrush, null, new Rect(14, sh - 30, ftHelp.Width + 20, 22), 4, 4);
        dc.DrawText(ftHelp, new Point(24, sh - 26));
    }

    private static void DrawBar(DrawingContext dc, string label, double ratio, SolidColorBrush fill, ref double curX, double y, double width)
    {
        var ftLabel = new FormattedText(label, CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HudTypeface, 11.0, Brushes.White, 1.0);
        dc.DrawText(ftLabel, new Point(curX, y - 2));
        curX += ftLabel.Width + 6;
        dc.DrawRoundedRectangle(BarBgBrush, BarBorderPen, new Rect(curX, y, width, 10), 2, 2);
        dc.DrawRoundedRectangle(fill, null, new Rect(curX + 1, y + 1, Math.Max(0, (width - 2) * Math.Clamp(ratio, 0.0, 1.0)), 8), 2, 2);
        curX += width + 14;
    }
}
