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
    private Scene? _scene;
    private Entity? _hero;
    private readonly HashSet<Key> _keys = [];
    private readonly List<SimArrow> _arrows = [];
    private readonly List<SimFloatText> _texts = [];
    private float _pulseTime, _heroFacingX = 1.0f, _velocityY;
    private int _gold, _heroHp = 100, _heroMaxHp = 100, _ammo = 30, _potions = 2, _weaponTier, _level = 1;
    private bool _isGrounded, _is3DScene, _isDungeonScene;

    public bool IsRunning { get; private set; }
    public bool IsPaused { get; private set; }
    public int CurrentLevel => _level;
    public int PlayerGold => _gold;

    public GameSimulationRunner()
    {
        _timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(16.6) };
        _timer.Tick += (_, _) => { if (!IsPaused) Tick(); };
    }

    public void TogglePause() { if (IsRunning) IsPaused = !IsPaused; }
    public void StepOneFrame() { if (IsRunning) { IsPaused = true; Tick(); } }

    public void Start(Canvas canvas, Scene scene)
    {
        _canvas = canvas;
        _scene = scene;
        _hero = scene.RootEntities.FirstOrDefault(entity =>
            entity.Tag == "Player" || entity.Name.Contains("Player", StringComparison.OrdinalIgnoreCase) ||
            entity.Name.Contains("Hero", StringComparison.OrdinalIgnoreCase) || entity.HasComponent<RigidbodyComponent>())
            ?? scene.RootEntities.FirstOrDefault(entity => !entity.HasComponent<CameraComponent>() && !entity.HasComponent<LightComponent>());
        if (_hero == null)
        {
            _hero = scene.CreateEntity("PlayerAvatar");
            _hero.Components.Add(new SpriteRendererComponent());
        }

        string mod = scene.GameModule?.ToLowerInvariant() ?? "";
        _is3DScene = mod == "3d" || scene.RootEntities.Any(entity => entity.HasComponent<Mesh3DComponent>());
        _isDungeonScene = !_is3DScene && (mod == "dungeon" || (mod == "" && scene.RootEntities.Any(entity =>
            entity.HasComponent<DestructibleWallComponent>() || entity.HasComponent<ChestComponent>() || entity.HasComponent<BowComponent>())));

        _heroHp = _heroMaxHp = 100; _gold = 0; _ammo = 30; _potions = 2; _weaponTier = 0; _level = 1; _velocityY = 0.0f; _isGrounded = false;
        _arrows.Clear(); _texts.Clear(); _keys.Clear();
        IsRunning = true; IsPaused = false;
        _timer.Start();
    }

    public void Stop() { IsRunning = false; IsPaused = false; _timer.Stop(); _canvas?.Children.Clear(); }
    public void HandleKeyDown(Key inputKey) { _keys.Add(inputKey); if (inputKey is Key.D1 or Key.NumPad1) HandleDrinkPotion(); else if (inputKey == Key.E) HandleInteract(); }
    public void HandleKeyUp(Key inputKey) => _keys.Remove(inputKey);
    public void HandleAttack(bool isRanged, Point mouseWorld) { if (IsRunning && _hero != null && _scene != null) DungeonSimulationHandler.HandleAttack(_scene, _hero, _arrows, _texts, ref _ammo, ref _gold, ref _potions, _weaponTier, isRanged, mouseWorld); }
    public void HandleInteract() { if (IsRunning && _hero != null && _scene != null) DungeonSimulationHandler.HandleInteract(_scene, _hero, _texts, ref _gold, ref _weaponTier, ref _level, ref _potions); }
    public void HandleDrinkPotion() { if (IsRunning && _hero != null) DungeonSimulationHandler.HandleDrinkPotion(_hero, _texts, ref _heroHp, _heroMaxHp, ref _potions); }

    private void Tick()
    {
        if (!IsRunning || _hero == null || _scene == null || _canvas == null) return;
        float deltaTime = 0.0166f;
        _pulseTime += deltaTime * 3.5f;

        foreach (var ent in _scene.RootEntities)
        {
            if (!ent.IsActive) continue;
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

        if (_is3DScene)
        {
            Update3DMovement(deltaTime);
        }
        else if (_isDungeonScene)
        {
            UpdateDungeonMovement(deltaTime);
            DungeonSimulationHandler.UpdateEnemies(_scene, _hero, _texts, ref _heroHp, ref _gold, ref _level, deltaTime);
            DungeonSimulationHandler.UpdateArrows(_scene, _arrows, _texts, ref _gold, deltaTime);
            DungeonSimulationHandler.UpdatePickups(_scene, _hero, _texts, ref _gold);
        }
        else
        {
            UpdatePlatformerMovement(deltaTime);
            DungeonSimulationHandler.UpdateEnemies(_scene, _hero, _texts, ref _heroHp, ref _gold, ref _level, deltaTime);
            DungeonSimulationHandler.UpdateArrows(_scene, _arrows, _texts, ref _gold, deltaTime);
            DungeonSimulationHandler.UpdatePickups(_scene, _hero, _texts, ref _gold);
        }

        UpdateTexts(deltaTime);
        GameSimulationRenderer.Render(_canvas, _scene, _hero, _arrows, _texts, _pulseTime, _level, _heroHp, _heroMaxHp, _gold, _ammo, _potions, _weaponTier, _is3DScene, _isDungeonScene);
    }

    private void Update3DMovement(float deltaTime)
    {
        float speed = 8.0f;
        if (_keys.Contains(Key.W) || _keys.Contains(Key.Up)) _hero!.Transform.PositionZ += speed * deltaTime;
        if (_keys.Contains(Key.S) || _keys.Contains(Key.Down)) _hero!.Transform.PositionZ -= speed * deltaTime;
        if (_keys.Contains(Key.A) || _keys.Contains(Key.Left)) _hero!.Transform.PositionX -= speed * deltaTime;
        if (_keys.Contains(Key.D) || _keys.Contains(Key.Right)) _hero!.Transform.PositionX += speed * deltaTime;
        if (_keys.Contains(Key.Space) || _keys.Contains(Key.E)) _hero!.Transform.PositionY += speed * deltaTime;
        if (_keys.Contains(Key.LeftShift) || _keys.Contains(Key.Q)) _hero!.Transform.PositionY -= speed * deltaTime;
    }

    private void UpdateDungeonMovement(float deltaTime)
    {
        float moveX = 0, moveY = 0;
        if (_keys.Contains(Key.W) || _keys.Contains(Key.Up)) moveY += 1;
        if (_keys.Contains(Key.S) || _keys.Contains(Key.Down)) moveY -= 1;
        if (_keys.Contains(Key.A) || _keys.Contains(Key.Left)) moveX -= 1;
        if (_keys.Contains(Key.D) || _keys.Contains(Key.Right)) moveX += 1;

        if (moveX != 0 || moveY != 0)
        {
            float length = MathF.Sqrt(moveX * moveX + moveY * moveY);
            _heroFacingX = moveX / length;
            float facingY = moveY / length;
            float nextX = _hero!.Transform.PositionX + _heroFacingX * 140.0f * deltaTime;
            float nextY = _hero.Transform.PositionY + facingY * 140.0f * deltaTime;
            bool blocked = false;
            foreach (var ent in _scene!.RootEntities)
            {
                if (!ent.IsActive || ent == _hero) continue;
                if (ent.HasComponent<DestructibleWallComponent>() || ent.Name.Contains("Wall", StringComparison.OrdinalIgnoreCase))
                {
                    float hw = (ent.GetComponent<ColliderComponent>()?.SizeX ?? 32.0f) * 0.5f + 12.0f;
                    float hh = (ent.GetComponent<ColliderComponent>()?.SizeY ?? 32.0f) * 0.5f + 12.0f;
                    if (MathF.Abs(nextX - ent.Transform.PositionX) < hw && MathF.Abs(nextY - ent.Transform.PositionY) < hh)
                    {
                        blocked = true;
                        break;
                    }
                }
            }
            if (!blocked)
            {
                _hero.Transform.PositionX = nextX;
                _hero.Transform.PositionY = nextY;
            }
        }
    }

    private void UpdatePlatformerMovement(float deltaTime)
    {
        float moveX = 0.0f;
        if (_keys.Contains(Key.A) || _keys.Contains(Key.Left)) moveX -= 1.0f;
        if (_keys.Contains(Key.D) || _keys.Contains(Key.Right)) moveX += 1.0f;

        if (moveX != 0.0f)
        {
            _heroFacingX = moveX;
            _hero!.Transform.PositionX += moveX * 200.0f * deltaTime;
        }

        _velocityY -= 650.0f * deltaTime;
        float previousY = _hero!.Transform.PositionY;
        float newY = previousY + _velocityY * deltaTime;
        _isGrounded = false;
        const float heroHalfH = 16.0f;

        foreach (var entity in _scene!.RootEntities)
        {
            if (!entity.IsActive || entity == _hero) continue;
            if (_velocityY < 0.0f && entity.GetComponent<EnemyComponent>() is EnemyComponent stomped && stomped.Health > 0)
            {
                if (MathF.Abs(_hero.Transform.PositionX - entity.Transform.PositionX) <= 24.0f &&
                    previousY - heroHalfH >= entity.Transform.PositionY && newY - heroHalfH <= entity.Transform.PositionY + 18.0f)
                {
                    stomped.Health = 0; entity.IsActive = false; _velocityY = 280.0f; _gold += stomped.GoldDrop;
                    _texts.Add(new SimFloatText { X = entity.Transform.PositionX, Y = entity.Transform.PositionY + 20, Text = $"+{stomped.GoldDrop} STOMP!", Color = Brushes.Gold });
                    continue;
                }
            }
            var collider = entity.GetComponent<ColliderComponent>();
            var rb = entity.GetComponent<RigidbodyComponent>();
            bool isSolidCollider = collider != null && !collider.IsTrigger && rb?.BodyType != "Dynamic" && !entity.HasComponent<EnemyComponent>() && !entity.Name.Contains("Coin", StringComparison.OrdinalIgnoreCase);
            bool isPlatform = isSolidCollider || entity.Name.Contains("Floor") || entity.Name.Contains("Ground") || entity.Name.Contains("Platform");
            if (isPlatform)
            {
                float rawW = collider?.SizeX ?? 32.0f;
                float rawH = collider?.SizeY ?? 32.0f;
                float platformWidth = (rawW > 32.0f && entity.Transform.ScaleX > 1.0f) ? rawW : rawW * MathF.Max(0.1f, entity.Transform.ScaleX);
                float platformHeight = (rawH > 32.0f && entity.Transform.ScaleY > 1.0f) ? rawH : rawH * MathF.Max(0.1f, entity.Transform.ScaleY);
                float platformLeft = entity.Transform.PositionX - platformWidth / 2.0f;
                float platformRight = entity.Transform.PositionX + platformWidth / 2.0f;
                float platformTop = entity.Transform.PositionY + platformHeight / 2.0f;

                if (_hero.Transform.PositionX >= platformLeft - 14.0f && _hero.Transform.PositionX <= platformRight + 14.0f)
                {
                    if ((previousY - heroHalfH) >= platformTop - 10.0f && (newY - heroHalfH) <= platformTop)
                    {
                        newY = platformTop + heroHalfH;
                        _velocityY = 0.0f;
                        _isGrounded = true;
                        break;
                    }
                }
            }
        }

        if (newY <= -340.0f)
        {
            _hero.Transform.PositionX = -220.0f;
            newY = -80.0f;
            _velocityY = 0.0f;
            _heroHp = Math.Max(20, _heroHp - 25);
        }

        if ((_keys.Contains(Key.Space) || _keys.Contains(Key.W) || _keys.Contains(Key.Up)) && _isGrounded)
        {
            _velocityY = 380.0f;
            _isGrounded = false;
        }

        _hero.Transform.PositionY = newY;
    }

    private void UpdateTexts(float deltaTime)
    {
        for (int textIndex = _texts.Count - 1; textIndex >= 0; textIndex--)
        {
            _texts[textIndex].Y += 25.0f * deltaTime;
            _texts[textIndex].Life -= deltaTime;
            if (_texts[textIndex].Life <= 0) _texts.RemoveAt(textIndex);
        }
    }
}
