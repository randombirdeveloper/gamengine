using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Threading;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class GameSimulationRunner
{
    private readonly DispatcherTimer _timer;
    private Canvas? _canvas;
    private Views.FpsViewportSurface? _fpsSurface;
    private Scene? _scene;
    private Entity? _hero;
    private Interop.EngineHost? _host;
    private readonly HashSet<Key> _keys = [];
    private readonly List<SimArrow> _arrows = [];
    private readonly List<SimFloatText> _texts = [];
    private readonly FpsSimulationState _fpsState = new();
    private float _pulseTime, _heroFacingX = 1.0f, _velocityY, _checkpointX = -220.0f, _checkpointY = -80.0f, _hazardCooldown;
    private int _gold, _heroHp = 100, _heroMaxHp = 100, _ammo = 30, _potions = 2, _weaponTier, _level = 1, _jumpsLeft = 2;
    private bool _isGrounded, _is3DScene, _isDungeonScene, _jumpKeyHeld;

    private readonly System.Diagnostics.Stopwatch _clock = new();
    private bool _isTicking;

    public bool IsRunning { get; private set; }
    public bool IsPaused { get; private set; }
    public bool Is3DScene => _is3DScene;
    public int CurrentLevel => _level;
    public int PlayerGold => _gold;

    public GameSimulationRunner()
    {
        _timer = new DispatcherTimer(DispatcherPriority.Render) { Interval = TimeSpan.FromMilliseconds(16.0) };
        _timer.Tick += (_, _) => { if (!IsPaused && !_isTicking) Tick(); };
    }

    public void TogglePause() { if (IsRunning) { IsPaused = !IsPaused; _clock.Restart(); } }
    public void StepOneFrame() { if (IsRunning) { IsPaused = true; _clock.Reset(); Tick(); } }

    public void Start(Canvas canvas, Scene scene, Interop.EngineHost? host = null, Views.FpsViewportSurface? fpsSurface = null)
    {
        _canvas = canvas; _scene = scene; _host = host; _fpsSurface = fpsSurface;
        _hero = scene.RootEntities.FirstOrDefault(entity =>
            entity.Tag == "Player" || entity.Name.Contains("Player", StringComparison.OrdinalIgnoreCase) ||
            entity.Name.Contains("Hero", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Mario", StringComparison.OrdinalIgnoreCase) ||
            entity.HasComponent<RigidbodyComponent>())
            ?? scene.RootEntities.FirstOrDefault(entity => !entity.HasComponent<CameraComponent>() && !entity.HasComponent<LightComponent>());
        if (_hero == null) { _hero = scene.CreateEntity("PlayerAvatar"); _hero.Components.Add(new SpriteRendererComponent()); }

        string mod = scene.GameModule?.ToLowerInvariant() ?? "";
        _is3DScene = mod is "3d" or "fps3d" || scene.RootEntities.Any(entity => entity.HasComponent<Mesh3DComponent>());
        _isDungeonScene = !_is3DScene && (mod == "dungeon" || (mod == "" && scene.RootEntities.Any(entity =>
            entity.HasComponent<DestructibleWallComponent>() || entity.Name.Contains("Shrine", StringComparison.OrdinalIgnoreCase))));

        _checkpointX = _hero.Transform.PositionX; _checkpointY = _hero.Transform.PositionY;
        _heroHp = _heroMaxHp = 100; _gold = _hero.GetComponent<GoldPickupComponent>()?.Amount ?? 0; _ammo = _hero.GetComponent<BowComponent>()?.Ammo ?? 30;
        _potions = 2; _weaponTier = 0; _level = 1; _velocityY = 0.0f; _isGrounded = false; _jumpsLeft = 2; _hazardCooldown = 0.0f;
        _arrows.Clear(); _texts.Clear(); _keys.Clear();
        FpsSimulationHandler.Reset(_fpsState, scene);
        if (_isDungeonScene) DungeonSimulationHandler.RespawnLevel(scene, _level);
        foreach (var ent in _scene.RootEntities)
            if (ent.IsActive) BlueprintScriptRunner.ExecuteEvent("OnStart", _scene, ent, 0.0166f, "", _texts, ref _heroHp, _heroMaxHp, ref _gold);
        _host?.StartPlay();
        IsRunning = true; IsPaused = false;
        _clock.Restart();
        _timer.Start();
    }

    public void Stop() { _host?.StopPlay(); IsRunning = false; IsPaused = false; _clock.Stop(); _timer.Stop(); _canvas?.Children.Clear(); _fpsSurface?.Clear(); }

    public void HandleKeyDown(Key inputKey)
    {
        _keys.Add(inputKey);
        if (_is3DScene && _hero != null) FpsSimulationHandler.HandleKeyDown(_fpsState, inputKey, _texts, _hero);
        if (inputKey is Key.D1 or Key.NumPad1) HandleDrinkPotion(); else if (inputKey == Key.E) HandleInteract();
        else if (inputKey == Key.R && _isDungeonScene && _scene != null && _hero != null)
        {
            DungeonSimulationHandler.RespawnLevel(_scene, _level);
            _hero.Transform.PositionX = 0f; _hero.Transform.PositionY = 0f;
            _texts.Add(new SimFloatText { X = 0f, Y = 28f, Text = $"YENİ SEED UYGULANDI! (KAT {_level})", Color = Brushes.Cyan });
        }
    }

    public void HandleKeyUp(Key inputKey) => _keys.Remove(inputKey);
    public void HandleMouseMove(double deltaX, double deltaY, bool rightButtonDown) { if (IsRunning && _is3DScene) FpsSimulationHandler.HandleMouseMove(_fpsState, deltaX, deltaY, rightButtonDown); }
    public void HandleMouseMove(Point cur, Point delta, double sw, double sh, bool rightButtonDown) => HandleMouseMove(delta.X, delta.Y, rightButtonDown);

    public void HandleAttack(bool isRanged, Point mouseWorld)
    {
        if (!IsRunning || _hero == null || _scene == null) return;
        if (_is3DScene) { if (isRanged) { _fpsState.IsAdsKeyToggled = !_fpsState.IsAds; _fpsState.IsAds = _fpsState.IsAdsKeyToggled; } else FpsSimulationHandler.FireWeapon(_fpsState, _scene, _hero, _texts, ref _gold); return; }
        DungeonSimulationHandler.HandleAttack(_scene, _hero, _arrows, _texts, ref _ammo, ref _gold, ref _potions, _weaponTier, isRanged, mouseWorld);
    }

    public void HandleInteract() { if (IsRunning && _hero != null && _scene != null) DungeonSimulationHandler.HandleInteract(_scene, _hero, _texts, ref _gold, ref _weaponTier, ref _level, ref _potions, ref _heroHp, _heroMaxHp); }
    public void HandleDrinkPotion() { if (IsRunning && _hero != null) DungeonSimulationHandler.HandleDrinkPotion(_hero, _texts, ref _heroHp, _heroMaxHp, ref _potions); }

    private void Tick()
    {
        if (!IsRunning || _hero == null || _scene == null || _canvas == null || _isTicking) return;
        _isTicking = true;
        try
        {
            float elapsed = (float)_clock.Elapsed.TotalSeconds; _clock.Restart();
            float deltaTime = elapsed > 0.001f ? Math.Clamp(elapsed, 0.004f, 0.04f) : 0.0166f;
            _pulseTime += deltaTime * 3.5f;
            if (_hazardCooldown > 0.0f) _hazardCooldown = MathF.Max(0.0f, _hazardCooldown - deltaTime);

            foreach (var ent in _scene.RootEntities)
            {
                if (!ent.IsActive) continue;
                BlueprintScriptRunner.ExecuteEvent("OnUpdate", _scene, ent, deltaTime, "", _texts, ref _heroHp, _heroMaxHp, ref _gold);
                if (ent.GetComponent<ParticleComponent>() is ParticleComponent pc) pc.StepSimulation(deltaTime);
                if (ent.GetComponent<AnimationComponent>() is AnimationComponent anim && anim.Tracks.Count > 0)
                {
                    anim.CurrentTime += deltaTime * anim.PlaybackSpeed;
                    if (anim.CurrentTime > anim.Duration) anim.CurrentTime = anim.Loop ? 0.0f : anim.Duration;
                    foreach (var tr in anim.Tracks)
                    {
                        float val = tr.Evaluate(anim.CurrentTime);
                        if (tr.PropertyName == "PositionX") ent.Transform.PositionX = val;
                        else if (tr.PropertyName == "PositionY") ent.Transform.PositionY = val;
                        else if (tr.PropertyName == "RotationZ") ent.Transform.RotationZ = val;
                    }
                }
            }

            if (_is3DScene) FpsSimulationHandler.Update(_fpsState, _scene, _hero, _keys, _texts, ref _heroHp, _heroMaxHp, ref _gold, deltaTime, ref _hazardCooldown);
            else if (_isDungeonScene)
            {
                UpdateDungeonMovement(deltaTime);
                DungeonSimulationHandler.UpdateEnemies(_scene, _hero, _texts, ref _heroHp, ref _gold, ref _level, deltaTime);
                DungeonSimulationHandler.UpdateArrows(_scene, _arrows, _texts, ref _gold, deltaTime, _hero);
                DungeonSimulationHandler.UpdatePickups(_scene, _hero, _texts, ref _gold);
                UpdateHazards();
            }
            else
            {
                UpdatePlatformerMovement(deltaTime);
                FpsSimulationHandler.UpdatePlatformerEnemies(_scene, _hero, _texts, _fpsState.InitialX, ref _heroHp, ref _gold, ref _velocityY, ref _jumpsLeft, ref _hazardCooldown, _checkpointX, _checkpointY, deltaTime);
                DungeonSimulationHandler.UpdateArrows(_scene, _arrows, _texts, ref _gold, deltaTime, _hero);
                DungeonSimulationHandler.UpdatePickups(_scene, _hero, _texts, ref _gold);
            }

            foreach (var ent in _scene.RootEntities)
                if (ent.IsActive && ent.GetComponent<CameraFollowComponent>() is CameraFollowComponent cf && (_scene.FindEntity(cf.TargetEntityName) ?? _hero) is { } target && ent != target)
                {
                    float t = Math.Clamp(cf.SmoothSpeed * deltaTime, 0.15f, 1.0f);
                    ent.Transform.PositionX += ((target.Transform.PositionX + cf.OffsetX) - ent.Transform.PositionX) * t;
                    ent.Transform.PositionY += ((target.Transform.PositionY + cf.OffsetY) - ent.Transform.PositionY) * t;
                }

            if (_host != null) { HostSyncService.SyncTransformFast(_host, _hero); try { _host.Tick(deltaTime); } catch { } }
            UpdateTexts(deltaTime);
            if (_is3DScene && _fpsSurface != null)
            {
                using var dc = _fpsSurface.RenderOpen();
                FpsFast3DRenderer.Render(dc, _scene, _hero, _fpsState, _heroHp, _heroMaxHp, _gold, _texts, _fpsSurface.ActualWidth, _fpsSurface.ActualHeight);
            }
            else GameSimulationRenderer.Render(_canvas!, _scene, _hero, _arrows, _texts, _pulseTime, _level, _heroHp, _heroMaxHp, _gold, _ammo, _potions, _weaponTier, _is3DScene, _isDungeonScene, _fpsState);
        }
        finally { _isTicking = false; }
    }

    private void UpdateDungeonMovement(float deltaTime)
    {
        float moveX = ((_keys.Contains(Key.D) || _keys.Contains(Key.Right)) ? 1f : 0f) - ((_keys.Contains(Key.A) || _keys.Contains(Key.Left)) ? 1f : 0f);
        float moveY = ((_keys.Contains(Key.W) || _keys.Contains(Key.Up)) ? 1f : 0f) - ((_keys.Contains(Key.S) || _keys.Contains(Key.Down)) ? 1f : 0f);
        if (moveX == 0 && moveY == 0) return;
        float length = MathF.Sqrt(moveX * moveX + moveY * moveY); _heroFacingX = moveX / length;
        float speed = (_keys.Contains(Key.LeftShift) || _keys.Contains(Key.RightShift)) ? 200.0f : 145.0f;
        float nextX = _hero!.Transform.PositionX + _heroFacingX * speed * deltaTime, nextY = _hero.Transform.PositionY + (moveY / length) * speed * deltaTime;
        foreach (var ent in _scene!.RootEntities)
        {
            if (!ent.IsActive || ent == _hero || (!ent.HasComponent<DestructibleWallComponent>() && !ent.Name.Contains("Wall", StringComparison.OrdinalIgnoreCase))) continue;
            float hw = (ent.GetComponent<ColliderComponent>()?.SizeX ?? 32.0f) * 0.5f + 12.0f, hh = (ent.GetComponent<ColliderComponent>()?.SizeY ?? 32.0f) * 0.5f + 12.0f;
            if (MathF.Abs(nextX - ent.Transform.PositionX) < hw && MathF.Abs(nextY - ent.Transform.PositionY) < hh) return;
        }
        _hero.Transform.PositionX = nextX; _hero.Transform.PositionY = nextY;
    }

    private static bool IsSolidPlatformerBlock(Entity entity, Entity hero)
    {
        if (!entity.IsActive || entity == hero || entity.HasComponent<EnemyComponent>() || entity.HasComponent<GoldPickupComponent>()) return false;
        if (entity.Name.Contains("Coin", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Checkpoint", StringComparison.OrdinalIgnoreCase) ||
            entity.Name.Contains("Flagpole", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Castle", StringComparison.OrdinalIgnoreCase) ||
            entity.Name.Contains("Spring", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Spike", StringComparison.OrdinalIgnoreCase) ||
            entity.Name.Contains("Lava", StringComparison.OrdinalIgnoreCase)) return false;
        var col = entity.GetComponent<ColliderComponent>(); var rb = entity.GetComponent<RigidbodyComponent>();
        if (col != null && !col.IsTrigger && rb?.BodyType != "Dynamic") return true;
        return entity.Name.Contains("Floor", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Ground", StringComparison.OrdinalIgnoreCase) ||
               entity.Name.Contains("Platform", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Pipe", StringComparison.OrdinalIgnoreCase) ||
               entity.Name.Contains("Block", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Stair", StringComparison.OrdinalIgnoreCase);
    }

    public static (float width, float height) GetEntitySize(Entity entity)
    {
        var col = entity.GetComponent<ColliderComponent>();
        float rawW = (col != null && col.SizeX > 0.0f) ? col.SizeX : 32.0f, rawH = (col != null && col.SizeY > 0.0f) ? col.SizeY : 32.0f;
        float sx = MathF.Max(0.1f, MathF.Abs(entity.Transform.ScaleX)), sy = MathF.Max(0.1f, MathF.Abs(entity.Transform.ScaleY));
        float pw = (col != null && sx > 1.01f && MathF.Abs(rawW - sx * 32.0f) < 0.05f) ? rawW : rawW * sx;
        float ph = (col != null && sy > 1.01f && MathF.Abs(rawH - sy * 32.0f) < 0.05f) ? rawH : rawH * sy;
        return (MathF.Max(4.0f, pw), MathF.Max(4.0f, ph));
    }

    public static (float halfW, float halfH) GetEntityHalfExtents(Entity entity) { var (pw, ph) = GetEntitySize(entity); return (pw * 0.5f, ph * 0.5f); }

    private void UpdatePlatformerMovement(float deltaTime)
    {
        var (rawHeroHalfW, rawHeroHalfH) = GetEntityHalfExtents(_hero!);
        float heroHalfW = Math.Clamp(rawHeroHalfW * 0.85f, 6.0f, 96.0f), heroHalfH = Math.Clamp(rawHeroHalfH * 0.85f, 8.0f, 96.0f);
        float moveX = ((_keys.Contains(Key.D) || _keys.Contains(Key.Right)) ? 1.0f : 0.0f) - ((_keys.Contains(Key.A) || _keys.Contains(Key.Left)) ? 1.0f : 0.0f);
        float moveSpeed = (_keys.Contains(Key.LeftShift) || _keys.Contains(Key.RightShift)) ? 275.0f : 205.0f;
        if (moveX != 0.0f)
        {
            _heroFacingX = moveX; float nextX = _hero!.Transform.PositionX + moveX * moveSpeed * deltaTime, curY = _hero.Transform.PositionY;
            foreach (var entity in _scene!.RootEntities)
            {
                if (!IsSolidPlatformerBlock(entity, _hero)) continue;
                var (hw, hh) = GetEntityHalfExtents(entity);
                if (MathF.Abs(curY - entity.Transform.PositionY) < (hh + heroHalfH - 4.0f) && MathF.Abs(nextX - entity.Transform.PositionX) < (hw + heroHalfW))
                    nextX = moveX > 0.0f ? entity.Transform.PositionX - hw - heroHalfW : entity.Transform.PositionX + hw + heroHalfW;
            }
            _hero.Transform.PositionX = nextX;
        }

        var heroRb = _hero!.GetComponent<RigidbodyComponent>();
        float gravScale = (heroRb != null && (!heroRb.UseGravity || heroRb.BodyType == "Static")) ? 0.0f : (heroRb?.GravityScale ?? 1.0f);
        _velocityY = Math.Clamp(_velocityY - 720.0f * gravScale * deltaTime, -620.0f, 650.0f);
        float previousY = _hero.Transform.PositionY, newY = previousY + _velocityY * deltaTime;
        _isGrounded = false;

        foreach (var entity in _scene!.RootEntities)
        {
            if (!entity.IsActive || entity == _hero) continue;
            float dx = MathF.Abs(_hero.Transform.PositionX - entity.Transform.PositionX), dy = MathF.Abs(newY - entity.Transform.PositionY);

            if (entity.Name.Contains("Checkpoint", StringComparison.OrdinalIgnoreCase) && dx < 26.0f && dy < 36.0f && entity.Tag != "CheckpointActive")
            { entity.Tag = "CheckpointActive"; _checkpointX = entity.Transform.PositionX; _checkpointY = entity.Transform.PositionY + 12.0f; _texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 28, Text = "CHECKPOINT KAYDEDİLDİ!", Color = Brushes.LimeGreen }); }
            else if (entity.Name.Contains("Spring", StringComparison.OrdinalIgnoreCase) && dx < 24.0f && dy < 22.0f && _velocityY <= 0.0f)
            { _velocityY = 560.0f; _jumpsLeft = 2; _texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 24, Text = "TRAMBOLİN ZIPLAMASI!", Color = Brushes.HotPink }); }
            else if ((entity.Name.Contains("Spike", StringComparison.OrdinalIgnoreCase) || entity.Name.Contains("Lava", StringComparison.OrdinalIgnoreCase)) && dx < 26.0f && dy < 22.0f && _hazardCooldown <= 0.0f)
            { int dmg = Math.Max(5, 20 - (_hero.GetComponent<ArmorComponent>()?.DamageReduction ?? 0)); _hazardCooldown = 0.85f; _heroHp = Math.Max(10, _heroHp - dmg); _velocityY = 260.0f; _texts.Add(new SimFloatText { X = _hero.Transform.PositionX, Y = newY + 24, Text = $"-{dmg} HP TUZAK!", Color = Brushes.OrangeRed }); }
            else if (entity.Name.Contains("Flagpole", StringComparison.OrdinalIgnoreCase) && dx < 24.0f && dy < 120.0f)
            { _gold += 500; _level++; _texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 60, Text = $"BÖLÜM GEÇİLDİ! +500 ALTIN (SEVİYE {_level})", Color = Brushes.Gold }); DungeonSimulationHandler.RespawnLevel(_scene, _level); _hero.Transform.PositionX = -520.0f; newY = -90.0f; _velocityY = 0.0f; break; }

            if (!IsSolidPlatformerBlock(entity, _hero)) continue;
            var (hw, hh) = GetEntityHalfExtents(entity);
            if (dx >= hw + heroHalfW - 1.0f) continue;

            float top = entity.Transform.PositionY + hh, bottom = entity.Transform.PositionY - hh;
            if (_velocityY <= 0.0f && (previousY - heroHalfH) >= top - 14.0f && (newY - heroHalfH) <= top + 2.0f)
            { newY = top + heroHalfH; _velocityY = 0.0f; _isGrounded = true; _jumpsLeft = 2; }
            else if (_velocityY > 0.0f && (previousY + heroHalfH) <= bottom + 10.0f && (newY + heroHalfH) >= bottom)
            {
                newY = bottom - heroHalfH; _velocityY = -30.0f;
                if (entity.Name.Contains("QuestionBlock", StringComparison.OrdinalIgnoreCase) && entity.Tag != "UsedBlock")
                {
                    entity.Tag = "UsedBlock"; _gold += 50; _potions++;
                    if (entity.GetComponent<SpriteRendererComponent>() is SpriteRendererComponent sp) sp.ColorHex = "#78350F";
                    _texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 24, Text = "+50 ALTIN & +1 İKSİR!", Color = Brushes.Gold });
                }
                else if (entity.Name.Contains("BrickBlock", StringComparison.OrdinalIgnoreCase))
                { _gold += 10; _texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 22, Text = "+10 TUĞLA!", Color = Brushes.SandyBrown }); }
            }
        }
        if (newY <= -340.0f)
        {
            _hero.Transform.PositionX = _checkpointX; newY = _checkpointY; _velocityY = 0.0f; _jumpsLeft = 2; _heroHp = Math.Max(20, _heroHp - 20);
            _texts.Add(new SimFloatText { X = _checkpointX, Y = _checkpointY + 25, Text = "CHECKPOINT'TE YENİDEN DOĞULDU!", Color = Brushes.Cyan });
        }
        bool jumpDown = _keys.Contains(Key.Space) || _keys.Contains(Key.W) || _keys.Contains(Key.Up);
        if (jumpDown && !_jumpKeyHeld && (_isGrounded || _jumpsLeft > 0)) { _velocityY = _isGrounded ? 410.0f : 355.0f; _isGrounded = false; _jumpsLeft = Math.Max(0, _jumpsLeft - 1); }
        _jumpKeyHeld = jumpDown; _hero.Transform.PositionY = newY;
    }

    private void UpdateHazards()
    {
        if (_hazardCooldown > 0.0f || _hero == null || _scene == null) return;
        foreach (var ent in _scene.RootEntities)
            if (ent.IsActive && (ent.Name.Contains("SpikeTrap", StringComparison.OrdinalIgnoreCase) || ent.Name.Contains("Lava", StringComparison.OrdinalIgnoreCase)) &&
                MathF.Abs(_hero.Transform.PositionX - ent.Transform.PositionX) < 24.0f && MathF.Abs(_hero.Transform.PositionY - ent.Transform.PositionY) < 24.0f)
            {
                int dmg = Math.Max(5, 15 - (_hero.GetComponent<ArmorComponent>()?.DamageReduction ?? 0));
                _hazardCooldown = 0.9f; _heroHp = Math.Max(10, _heroHp - dmg);
                _texts.Add(new SimFloatText { X = _hero.Transform.PositionX, Y = _hero.Transform.PositionY + 20, Text = $"-{dmg} HP TUZAK!", Color = Brushes.OrangeRed }); break;
            }
    }

    private void UpdateTexts(float deltaTime)
    {
        for (int i = _texts.Count - 1; i >= 0; i--) { _texts[i].Y += 25.0f * deltaTime; _texts[i].Life -= deltaTime; if (_texts[i].Life <= 0) _texts.RemoveAt(i); }
    }
}
