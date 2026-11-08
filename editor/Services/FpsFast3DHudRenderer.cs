using System.Globalization;
using System.Windows;
using System.Windows.Media;
using GameEngine.Editor.Views;

namespace GameEngine.Editor.Services;

public static class FpsFast3DHudRenderer
{
    private static readonly SolidColorBrush HudBgBrush = Mesh3DRenderer.GetBrush(230, 15, 23, 42);
    private static readonly Pen HudBorderPen = CreateFrozenPen(Mesh3DRenderer.GetBrush(56, 189, 248), 1.5);
    private static readonly SolidColorBrush BarBgBrush = Mesh3DRenderer.GetBrush(30, 41, 59);
    private static readonly Pen BarBorderPen = CreateFrozenPen(Mesh3DRenderer.GetBrush(100, 116, 139), 1.0);
    private static readonly SolidColorBrush HpBarBrush = Mesh3DRenderer.GetBrush(34, 197, 94);
    private static readonly SolidColorBrush ArmorBarBrush = Mesh3DRenderer.GetBrush(59, 130, 246);
    private static readonly SolidColorBrush HelmetBarBrush = Mesh3DRenderer.GetBrush(16, 185, 129);
    private static readonly SolidColorBrush HelpBgBrush = Mesh3DRenderer.GetBrush(205, 15, 23, 42);
    private static readonly SolidColorBrush HelpTextBrush = Mesh3DRenderer.GetBrush(148, 163, 184);
    private static readonly SolidColorBrush InvBgBrush = Mesh3DRenderer.GetBrush(240, 15, 23, 42);
    private static readonly Pen InvBorderPen = CreateFrozenPen(Mesh3DRenderer.GetBrush(245, 158, 11), 1.8);
    private static readonly Typeface HudTypeface = new(new FontFamily("Segoe UI"), FontStyles.Normal, FontWeights.Bold, FontStretches.Normal);
    private static readonly Typeface HelpTypeface = new(new FontFamily("Segoe UI"), FontStyles.Normal, FontWeights.Normal, FontStretches.Normal);

    private static Pen CreateFrozenPen(Brush brush, double thickness)
    {
        var pen = new Pen(brush, thickness);
        pen.Freeze();
        return pen;
    }

    public static void DrawHud(DrawingContext dc, FpsSimulationState state, int hp, int maxHp, double sw, double sh)
    {
        float flashIntensity = MathF.Max(state.DamageFlashTimer * 1.8f, state.JumpScareTimer * 1.4f);
        if (flashIntensity > 0.01f)
        {
            byte alpha = (byte)Math.Clamp((int)(flashIntensity * 120.0f), 12, 135);
            dc.DrawRectangle(Mesh3DRenderer.GetBrush(alpha, 165, 12, 18), null, new Rect(0, 0, sw, sh));
        }
        string stance = state.ReloadTimer > 0 ? "ŞARJÖR DEĞİŞTİRİLİYOR..." : (state.Stance switch { 1 => "ÇÖMELME (CROUCH)", 2 => "SÜRÜNME (PRONE)", 3 => "SESSİZ YÜRÜYÜŞ (SNEAK)", _ => (state.IsAds ? "NİŞAN (ADS)" : "AYAKTA") });
        var wp = state.ActiveWeapon;
        string ammoStr = wp.IsMelee ? "YAKIN DÖVÜŞ (SINIRSIZ)" : $"{wp.MagAmmo}/{wp.ReserveAmmo}";
        string camMode = state.IsThirdPerson ? "3. ŞAHIS (TPS)" : "1. ŞAHIS (FPS)";
        string info = $"{wp.Name}  [{ammoStr}]  |  SES: {state.NoiseRadius:F1}m  |  {camMode}  |  [{stance}]";
        var ftInfo = new FormattedText(info, CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HudTypeface, 11.5, Brushes.White, 1.0);
        double barWidth = 60.0, totalHudW = 12.0 + 3.0 * (barWidth + 70.0) + ftInfo.Width + 24.0;
        dc.DrawRoundedRectangle(HudBgBrush, HudBorderPen, new Rect(14, 12, totalHudW, 30), 6, 6);
        double curX = 26.0, barY = 21.0;
        DrawBar(dc, $"CAN {hp}/{maxHp}", (double)hp / Math.Max(1, maxHp), HpBarBrush, ref curX, barY, barWidth);
        DrawBar(dc, $"ZIRH {state.Armor}", state.Armor / 100.0, ArmorBarBrush, ref curX, barY, barWidth);
        DrawBar(dc, $"KASK {state.Helmet}", state.Helmet / 100.0, HelmetBarBrush, ref curX, barY, barWidth);
        dc.DrawText(ftInfo, new Point(curX + 6, 19));

        var ftHelp = new FormattedText("WASD: Hareket | Fare: Nişan | Sol Tık: Ateş/Bıçak | 1-5: Silah | C: Çömel | Z: Sürün | Ctrl: Sessiz | V: FPS/TPS | I: Envanter", CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HelpTypeface, 10.0, HelpTextBrush, 1.0);
        dc.DrawRoundedRectangle(HelpBgBrush, null, new Rect(14, sh - 30, ftHelp.Width + 20, 22), 4, 4);
        dc.DrawText(ftHelp, new Point(24, sh - 26));

        if (state.IsInventoryOpen)
        {
            DrawInventoryOverlay(dc, state, sw, sh);
        }
    }

    private static void DrawInventoryOverlay(DrawingContext dc, FpsSimulationState state, double sw, double sh)
    {
        double boxW = 380, boxH = 260;
        double bx = (sw - boxW) * 0.5, by = (sh - boxH) * 0.5;
        dc.DrawRoundedRectangle(InvBgBrush, InvBorderPen, new Rect(bx, by, boxW, boxH), 8, 8);
        var title = new FormattedText("OYUNCU KIYAFET & EKİPMAN ENVANTERİ (I)", CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HudTypeface, 13.0, Brushes.Gold, 1.0);
        dc.DrawText(title, new Point(bx + 18, by + 14));

        var eq = state.Equipment;
        int def = eq.GetTotalDefense();
        string[] slots =
        [
            $"[1] Taktik Kask: {(eq.HasHelmet ? "KUŞANILDI (+35 DEF)" : "YOK")}",
            $"[2] Kevlar Yelek: {(eq.HasJacket ? "KUŞANILDI (+50 DEF)" : "YOK")}",
            $"[3] Taktik Pantolon: {(eq.HasJeans ? "KUŞANILDI (+15 DEF)" : "YOK")}",
            $"[4] Operasyon Botu: {(eq.HasBoots ? "KUŞANILDI (+10 DEF)" : "YOK")}",
            $"[5] Koruyucu Eldiven: {(eq.HasGloves ? "KUŞANILDI (+5 DEF)" : "YOK")}",
            $"[U] Taktik Sırt Çantası: {(eq.HasBackpack ? "TAKILI (+60 MERMİ KAPASİTE)" : "ÇIKARILDI [U İLE TAK]")}"
        ];

        double sy = by + 46;
        for (int i = 0; i < slots.Length; i++)
        {
            Brush txtBrush = (i == 5 && eq.HasBackpack) ? Brushes.Cyan : (slots[i].Contains("KUŞANILDI") ? Brushes.LimeGreen : Brushes.LightGray);
            var ftSlot = new FormattedText(slots[i], CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HelpTypeface, 11.5, txtBrush, 1.0);
            dc.DrawText(ftSlot, new Point(bx + 24, sy));
            sy += 24;
        }

        var ftDef = new FormattedText($"TOPLAM ZIRH SAVUNMASI: +{def}  |  HASAR DİRENCİ: %{Math.Min(75, def * 100 / (def + 100))}", CultureInfo.InvariantCulture, FlowDirection.LeftToRight, HudTypeface, 11.5, Brushes.DeepSkyBlue, 1.0);
        dc.DrawText(ftDef, new Point(bx + 24, by + boxH - 32));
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
