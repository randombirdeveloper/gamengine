using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;
using System.Windows.Threading;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class GameSimulationRunner
{
    private sealed class Arrow { public float X, Y, Vx, Vy, Life = 2.0f; public bool IsPlayer; }
    private sealed class FloatText { public float X, Y, Life = 1.0f; public string Text = ""; public Brush Color = Brushes.White; }

    private readonly DispatcherTimer _timer;
    private Canvas? _canvas;
    private Scene? _scene;
    private Entity? _hero;
    private readonly HashSet<Key> _keys = [];
    private readonly List<Arrow> _arrows = [];
    private readonly List<FloatText> _texts = [];
    private float _pulseTime;
    private int _gold, _heroHp = 100, _heroMaxHp = 100, _ammo = 30, _level = 1;
    private float _heroFacingX = 1.0f, _heroFacingY = 0.0f;

    public bool IsRunning { get; private set; }
    public int CurrentLevel => _level;
    public int PlayerGold => _gold;

    public GameSimulationRunner()
    {
        _timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(16.6) };
        _timer.Tick += (_, _) => Tick();
    }

    public void Start(Canvas canvas, Scene scene)
    {
        _canvas = canvas; _scene = scene;
        _hero = scene.RootEntities.FirstOrDefault(e => e.Tag == "Player" || e.Name.Contains("Hero"));
        _heroHp = _heroMaxHp = 100;
        _gold = 0;
        _ammo = 30;
        _level = 1;
        _arrows.Clear(); _texts.Clear(); _keys.Clear();
        IsRunning = true;
        _timer.Start();
    }

    public void Stop()
    {
        IsRunning = false;
        _timer.Stop();
        _canvas?.Children.Clear();
    }

    public void HandleKeyDown(Key k) => _keys.Add(k);
    public void HandleKeyUp(Key k) => _keys.Remove(k);

    public void HandleAttack(bool isRanged, Point mouseWorld)
    {
        if (!IsRunning || _hero == null) return;
        float hx = _hero.Transform.PositionX, hy = _hero.Transform.PositionY;
        if (isRanged)
        {
            if (_ammo <= 0) { SpawnText(hx, hy + 20, "NO AMMO!", Brushes.Red); return; }
            _ammo--;
            float dx = (float)mouseWorld.X - hx, dy = (float)mouseWorld.Y - hy;
            float len = MathF.Max(0.01f, MathF.Sqrt(dx * dx + dy * dy));
            _arrows.Add(new Arrow { X = hx, Y = hy, Vx = (dx / len) * 450.0f, Vy = (dy / len) * 450.0f, IsPlayer = true });
        }
        else
        {
            float hitRadius = 55.0f;
            foreach (var ent in _scene?.RootEntities ?? Enumerable.Empty<Entity>())
            {
                if (!ent.IsActive) continue;
                var wall = ent.GetComponent<DestructibleWallComponent>();
                var enemy = ent.GetComponent<EnemyComponent>();
                float ex = ent.Transform.PositionX, ey = ent.Transform.PositionY;
                float d = MathF.Sqrt(MathF.Pow(ex - hx, 2) + MathF.Pow(ey - hy, 2));
                if (d <= hitRadius)
                {
                    if (wall != null && wall.Health > 0)
                    {
                        wall.Health--;
                        SpawnText(ex, ey + 15, $"-1 HP ({wall.Health} left)", Brushes.Orange);
                        if (wall.Health <= 0) { ent.IsActive = false; SpawnText(ex, ey + 25, $"SECRET BROKEN! {wall.RevealRoomName}", Brushes.Yellow); }
                    }
                    else if (enemy != null && enemy.Health > 0)
                    {
                        enemy.Health -= 25;
                        SpawnText(ex, ey + 15, "-25", Brushes.Red);
                        if (enemy.Health <= 0) { ent.IsActive = false; _gold += enemy.GoldDrop; SpawnText(ex, ey + 25, $"+{enemy.GoldDrop} Gold!", Brushes.Gold); }
                    }
                }
            }
        }
    }

    public void HandleInteract()
    {
        if (!IsRunning || _hero == null || _scene == null) return;
        float hx = _hero.Transform.PositionX, hy = _hero.Transform.PositionY;
        foreach (var ent in _scene.RootEntities)
        {
            if (!ent.IsActive) continue;
            var chest = ent.GetComponent<ChestComponent>();
            if (chest != null && !chest.IsOpened)
            {
                float d = MathF.Sqrt(MathF.Pow(ent.Transform.PositionX - hx, 2) + MathF.Pow(ent.Transform.PositionY - hy, 2));
                if (d < 50.0f)
                {
                    chest.IsOpened = true;
                    _gold += chest.GoldReward;
                    SpawnText(ent.Transform.PositionX, ent.Transform.PositionY + 25, $"CHEST OPENED! +{chest.GoldReward}g +{chest.ItemReward}", Brushes.Gold);
                }
            }
        }
    }

    private void Tick()
    {
        if (!IsRunning || _hero == null || _scene == null || _canvas == null) return;
        float dt = 0.0166f;
        _pulseTime += dt * 3.5f;

        float mx = 0, my = 0;
        if (_keys.Contains(Key.W) || _keys.Contains(Key.Up)) my += 1;
        if (_keys.Contains(Key.S) || _keys.Contains(Key.Down)) my -= 1;
        if (_keys.Contains(Key.A) || _keys.Contains(Key.Left)) mx -= 1;
        if (_keys.Contains(Key.D) || _keys.Contains(Key.Right)) mx += 1;

        if (mx != 0 || my != 0)
        {
            float len = MathF.Sqrt(mx * mx + my * my);
            _heroFacingX = mx / len; _heroFacingY = my / len;
            _hero.Transform.PositionX += _heroFacingX * 140.0f * dt;
            _hero.Transform.PositionY += _heroFacingY * 140.0f * dt;
        }

        UpdateEnemies(dt);
        UpdateArrows(dt);
        UpdatePickups();
        UpdateTexts(dt);
        RenderGameView();
    }

    private void UpdateEnemies(float dt)
    {
        float hx = _hero!.Transform.PositionX, hy = _hero.Transform.PositionY;
        int activeEnemies = 0;
        foreach (var ent in _scene!.RootEntities)
        {
            if (!ent.IsActive) continue;
            var enemy = ent.GetComponent<EnemyComponent>();
            if (enemy == null || enemy.Health <= 0) continue;
            activeEnemies++;
            float ex = ent.Transform.PositionX, ey = ent.Transform.PositionY;
            float dx = hx - ex, dy = hy - ey;
            float dist = MathF.Sqrt(dx * dx + dy * dy);
            if (dist < enemy.AggroRadius && dist > 20.0f)
            {
                ent.Transform.PositionX += (dx / dist) * enemy.MoveSpeed * dt;
                ent.Transform.PositionY += (dy / dist) * enemy.MoveSpeed * dt;
            }
            else if (dist <= 24.0f)
            {
                var armor = _hero.GetComponent<ArmorComponent>();
                int def = armor?.Defense ?? 0;
                int dmg = Math.Max(1, enemy.AttackDamage - def);
                _heroHp -= dmg;
                SpawnText(hx, hy + 20, $"-{dmg} HP", Brushes.Crimson);
                if (_heroHp <= 0) { _heroHp = 100; _hero.Transform.PositionX = 0; _hero.Transform.PositionY = 0; SpawnText(0, 0, "RESPAWNED!", Brushes.Red); }
            }
        }
        if (activeEnemies == 0 && _level < 20)
        {
            _level++;
            SpawnText(hx, hy + 35, $"FLOOR CLEARED! ADVANCING TO LEVEL {_level}", Brushes.Cyan);
            RespawnLevel();
        }
    }

    private void RespawnLevel()
    {
        foreach (var ent in _scene!.RootEntities)
        {
            var enemy = ent.GetComponent<EnemyComponent>();
            if (enemy != null) { ent.IsActive = true; enemy.Health = enemy.MaxHealth + (_level * 10); }
            var chest = ent.GetComponent<ChestComponent>();
            if (chest != null) { ent.IsActive = true; chest.IsOpened = false; }
            var wall = ent.GetComponent<DestructibleWallComponent>();
            if (wall != null) { ent.IsActive = true; wall.Health = wall.MaxHealth; }
        }
    }

    private void UpdateArrows(float dt)
    {
        for (int i = _arrows.Count - 1; i >= 0; i--)
        {
            var a = _arrows[i];
            a.X += a.Vx * dt; a.Y += a.Vy * dt; a.Life -= dt;
            if (a.Life <= 0) { _arrows.RemoveAt(i); continue; }

            foreach (var ent in _scene!.RootEntities)
            {
                if (!ent.IsActive) continue;
                var enemy = ent.GetComponent<EnemyComponent>();
                if (enemy != null && enemy.Health > 0)
                {
                    float d = MathF.Sqrt(MathF.Pow(ent.Transform.PositionX - a.X, 2) + MathF.Pow(ent.Transform.PositionY - a.Y, 2));
                    if (d < 22.0f)
                    {
                        enemy.Health -= 20;
                        SpawnText(ent.Transform.PositionX, ent.Transform.PositionY + 15, "-20 Arrow", Brushes.LightGreen);
                        if (enemy.Health <= 0) { ent.IsActive = false; _gold += enemy.GoldDrop; SpawnText(ent.Transform.PositionX, ent.Transform.PositionY + 25, $"+{enemy.GoldDrop} Gold!", Brushes.Gold); }
                        _arrows.RemoveAt(i); break;
                    }
                }
            }
        }
    }

    private void UpdatePickups()
    {
        float hx = _hero!.Transform.PositionX, hy = _hero.Transform.PositionY;
        foreach (var ent in _scene!.RootEntities)
        {
            if (!ent.IsActive) continue;
            var gold = ent.GetComponent<GoldPickupComponent>();
            if (gold != null && !gold.IsCollected)
            {
                float d = MathF.Sqrt(MathF.Pow(ent.Transform.PositionX - hx, 2) + MathF.Pow(ent.Transform.PositionY - hy, 2));
                if (d < 30.0f)
                {
                    gold.IsCollected = true;
                    ent.IsActive = false;
                    _gold += gold.Amount;
                    SpawnText(hx, hy + 20, $"+{gold.Amount} GOLD", Brushes.Gold);
                }
            }
        }
    }

    private void UpdateTexts(float dt)
    {
        for (int i = _texts.Count - 1; i >= 0; i--)
        {
            _texts[i].Y += 25.0f * dt; _texts[i].Life -= dt;
            if (_texts[i].Life <= 0) _texts.RemoveAt(i);
        }
    }

    private void SpawnText(float x, float y, string msg, Brush col) => _texts.Add(new FloatText { X = x, Y = y, Text = msg, Color = col });

    private void RenderGameView()
    {
        if (_canvas == null || _hero == null) return;
        _canvas.Children.Clear();
        double w = _canvas.ActualWidth, h = _canvas.ActualHeight;
        if (w <= 0 || h <= 0) return;

        double cx = w / 2.0 - _hero.Transform.PositionX;
        double cy = h / 2.0 + _hero.Transform.PositionY;

        foreach (var ent in _scene!.RootEntities)
        {
            if (!ent.IsActive) continue;
            double ex = cx + ent.Transform.PositionX, ey = cy - ent.Transform.PositionY;
            var wall = ent.GetComponent<DestructibleWallComponent>();
            if (wall != null && wall.Health > 0)
            {
                byte glow = (byte)(160 + MathF.Sin(_pulseTime) * 80);
                var wb = new Border { Width = 32, Height = 32, Background = new SolidColorBrush(Color.FromArgb(glow, 234, 179, 8)), BorderBrush = Brushes.Gold, BorderThickness = new Thickness(2), CornerRadius = new CornerRadius(2) };
                Canvas.SetLeft(wb, ex - 16); Canvas.SetTop(wb, ey - 16); _canvas.Children.Add(wb);
            }
            var chest = ent.GetComponent<ChestComponent>();
            if (chest != null)
            {
                var cb = new Border { Width = 26, Height = 20, Background = chest.IsOpened ? Brushes.Gray : Brushes.Goldenrod, BorderBrush = Brushes.White, BorderThickness = new Thickness(1) };
                Canvas.SetLeft(cb, ex - 13); Canvas.SetTop(cb, ey - 10); _canvas.Children.Add(cb);
            }
            var enemy = ent.GetComponent<EnemyComponent>();
            if (enemy != null && enemy.Health > 0)
            {
                var eb = new Ellipse { Width = 28, Height = 28, Fill = Brushes.Crimson, Stroke = Brushes.Black, StrokeThickness = 1.5 };
                Canvas.SetLeft(eb, ex - 14); Canvas.SetTop(eb, ey - 14); _canvas.Children.Add(eb);
            }
        }

        double hx = cx + _hero.Transform.PositionX, hy = cy - _hero.Transform.PositionY;
        var heroEl = new Ellipse { Width = 30, Height = 30, Fill = Brushes.DodgerBlue, Stroke = Brushes.White, StrokeThickness = 2 };
        Canvas.SetLeft(heroEl, hx - 15); Canvas.SetTop(heroEl, hy - 15); _canvas.Children.Add(heroEl);

        foreach (var a in _arrows)
        {
            var arr = new Ellipse { Width = 6, Height = 6, Fill = Brushes.Yellow };
            Canvas.SetLeft(arr, cx + a.X - 3); Canvas.SetTop(arr, cy - a.Y - 3); _canvas.Children.Add(arr);
        }

        foreach (var t in _texts)
        {
            var tb = new TextBlock { Text = t.Text, Foreground = t.Color, FontWeight = FontWeights.Bold, FontSize = 11 };
            Canvas.SetLeft(tb, cx + t.X - 20); Canvas.SetTop(tb, cy - t.Y); _canvas.Children.Add(tb);
        }

        RenderHud(w);
    }

    private void RenderHud(double w)
    {
        var hud = new Border
        {
            Background = new SolidColorBrush(Color.FromArgb(200, 15, 23, 42)), CornerRadius = new CornerRadius(6), Padding = new Thickness(12, 6, 12, 6), Margin = new Thickness(10)
        };
        var sp = new StackPanel { Orientation = Orientation.Horizontal };
        void AddBadge(string label, string val, Brush col) { sp.Children.Add(new TextBlock { Text = $"{label}: ", Foreground = Brushes.Silver, FontSize = 11, FontWeight = FontWeights.Bold }); sp.Children.Add(new TextBlock { Text = $"{val}  |  ", Foreground = col, FontSize = 11, FontWeight = FontWeights.Bold }); }
        AddBadge("FLOOR", $"{_level}/20", Brushes.Cyan);
        AddBadge("HP", $"{_heroHp}/{_heroMaxHp}", Brushes.Crimson);
        AddBadge("GOLD", $"{_gold}", Brushes.Gold);
        AddBadge("ARROWS", $"{_ammo}", Brushes.LightGreen);
        AddBadge("ARMOR", _hero?.GetComponent<ArmorComponent>()?.ArmorType ?? "Iron", Brushes.LightSteelBlue);
        hud.Child = sp;
        Canvas.SetLeft(hud, 10); Canvas.SetTop(hud, 10);
        _canvas!.Children.Add(hud);
    }
}
