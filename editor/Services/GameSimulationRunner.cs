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
    private float _pulseTime;
    private int _gold;
    private int _heroHp = 100;
    private int _heroMaxHp = 100;
    private int _ammo = 30;
    private int _potions = 2;
    private int _weaponTier = 0;
    private int _level = 1;
    private float _heroFacingX = 1.0f;
    private float _velocityY = 0.0f;
    private bool _isGrounded = false;
    private bool _is3DScene = false;
    private bool _isDungeonScene = false;

    public bool IsRunning { get; private set; }
    public bool IsPaused { get; private set; }
    public int CurrentLevel => _level;
    public int PlayerGold => _gold;

    public GameSimulationRunner()
    {
        _timer = new DispatcherTimer { Interval = TimeSpan.FromMilliseconds(16.6) };
        _timer.Tick += (_, _) => { if (!IsPaused) Tick(); };
    }

    public void TogglePause()
    {
        if (!IsRunning) return;
        IsPaused = !IsPaused;
    }

    public void StepOneFrame()
    {
        if (!IsRunning) return;
        IsPaused = true;
        Tick();
    }

    public void Start(Canvas canvas, Scene scene)
    {
        _canvas = canvas;
        _scene = scene;
        _hero = scene.RootEntities.FirstOrDefault(entity =>
            entity.Tag == "Player" ||
            entity.Name.Contains("Player", StringComparison.OrdinalIgnoreCase) ||
            entity.Name.Contains("Hero", StringComparison.OrdinalIgnoreCase) ||
            entity.HasComponent<RigidbodyComponent>());
        if (_hero == null)
        {
            _hero = scene.RootEntities.FirstOrDefault(entity =>
                !entity.HasComponent<CameraComponent>() &&
                !entity.HasComponent<LightComponent>());
        }
        if (_hero == null)
        {
            _hero = scene.CreateEntity("PlayerAvatar");
            _hero.Transform.PositionX = 0.0f;
            _hero.Transform.PositionY = 0.0f;
            _hero.Components.Add(new SpriteRendererComponent());
        }

        string mod = scene.GameModule?.ToLowerInvariant() ?? "";
        if (mod == "3d" || scene.RootEntities.Any(entity => entity.HasComponent<Mesh3DComponent>()))
        {
            _is3DScene = true;
            _isDungeonScene = false;
        }
        else if (mod == "dungeon" || (mod == "" && scene.RootEntities.Any(entity =>
            entity.HasComponent<DestructibleWallComponent>() ||
            entity.HasComponent<ChestComponent>() ||
            entity.HasComponent<BowComponent>())))
        {
            _is3DScene = false;
            _isDungeonScene = true;
        }
        else
        {
            _is3DScene = false;
            _isDungeonScene = false;
        }

        _heroHp = _heroMaxHp = 100;
        _gold = 0;
        _ammo = 30;
        _potions = 2;
        _weaponTier = 0;
        _level = 1;
        _velocityY = 0.0f;
        _isGrounded = false;
        _arrows.Clear();
        _texts.Clear();
        _keys.Clear();
        IsRunning = true;
        IsPaused = false;
        _timer.Start();
    }

    public void Stop()
    {
        IsRunning = false;
        IsPaused = false;
        _timer.Stop();
        _canvas?.Children.Clear();
    }

    public void HandleKeyDown(Key inputKey)
    {
        _keys.Add(inputKey);
        if (inputKey is Key.D1 or Key.NumPad1) HandleDrinkPotion();
        else if (inputKey == Key.E) HandleInteract();
    }

    public void HandleKeyUp(Key inputKey) => _keys.Remove(inputKey);

    public void HandleAttack(bool isRanged, Point mouseWorld)
    {
        if (!IsRunning || _hero == null || _scene == null) return;
        DungeonSimulationHandler.HandleAttack(_scene, _hero, _arrows, _texts, ref _ammo, ref _gold, ref _potions, _weaponTier, isRanged, mouseWorld);
    }

    public void HandleInteract()
    {
        if (!IsRunning || _hero == null || _scene == null) return;
        DungeonSimulationHandler.HandleInteract(_scene, _hero, _texts, ref _gold, ref _weaponTier, ref _level, ref _potions);
    }

    public void HandleDrinkPotion()
    {
        if (!IsRunning || _hero == null) return;
        DungeonSimulationHandler.HandleDrinkPotion(_hero, _texts, ref _heroHp, _heroMaxHp, ref _potions);
    }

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
            _hero!.Transform.PositionX += _heroFacingX * 140.0f * deltaTime;
            _hero.Transform.PositionY += facingY * 140.0f * deltaTime;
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

        foreach (var entity in _scene!.RootEntities)
        {
            if (!entity.IsActive || entity == _hero) continue;
            var collider = entity.GetComponent<ColliderComponent>();
            var rb = entity.GetComponent<RigidbodyComponent>();
            bool isSolidCollider = collider != null && !collider.IsTrigger && rb?.BodyType != "Dynamic" && !entity.HasComponent<EnemyComponent>() && !entity.Name.Contains("Coin", StringComparison.OrdinalIgnoreCase);
            bool isPlatform = isSolidCollider || entity.Name.Contains("Floor") || entity.Name.Contains("Ground") || entity.Name.Contains("Platform");
            if (isPlatform)
            {
                float platformWidth = (collider?.SizeX ?? 320.0f) * MathF.Max(0.1f, entity.Transform.ScaleX);
                float platformHeight = (collider?.SizeY ?? 32.0f) * MathF.Max(0.1f, entity.Transform.ScaleY);
                float platformLeft = entity.Transform.PositionX - platformWidth / 2.0f;
                float platformRight = entity.Transform.PositionX + platformWidth / 2.0f;
                float platformTop = entity.Transform.PositionY + platformHeight / 2.0f;

                if (_hero.Transform.PositionX >= platformLeft - 16.0f && _hero.Transform.PositionX <= platformRight + 16.0f)
                {
                    if (previousY >= platformTop - 6.0f && newY <= platformTop)
                    {
                        newY = platformTop;
                        _velocityY = 0.0f;
                        _isGrounded = true;
                        break;
                    }
                }
            }
        }

        if (newY <= -150.0f)
        {
            newY = -150.0f;
            _velocityY = 0.0f;
            _isGrounded = true;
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
