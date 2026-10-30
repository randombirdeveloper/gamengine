using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Runtime.CompilerServices;

namespace GameEngine.Editor.Models;

public sealed class Scene : INotifyPropertyChanged
{
    private string _name = "SampleScene";
    private string _filePath = "";
    private string _gameModule = "generic";
    private bool _isDirty = false;
    private uint _nextEntityId = 1;

    public event PropertyChangedEventHandler? PropertyChanged;

    public string Name
    {
        get => _name;
        set { if (_name != value) { _name = value; OnPropertyChanged(); } }
    }

    public string GameModule
    {
        get => _gameModule;
        set { if (_gameModule != value) { _gameModule = value; OnPropertyChanged(); } }
    }

    public string FilePath
    {
        get => _filePath;
        set { if (_filePath != value) { _filePath = value; OnPropertyChanged(); } }
    }

    public bool IsDirty
    {
        get => _isDirty;
        set { if (_isDirty != value) { _isDirty = value; OnPropertyChanged(); } }
    }

    public ObservableCollection<Entity> RootEntities { get; } = new();

    public Entity CreateEntity(string name)
    {
        var entity = new Entity(name) { Id = _nextEntityId++ };
        RootEntities.Add(entity);
        IsDirty = true;
        return entity;
    }

    public void RemoveEntity(Entity entity)
    {
        if (entity.Parent != null)
        {
            entity.Parent.RemoveChild(entity);
        }
        else
        {
            RootEntities.Remove(entity);
        }
        IsDirty = true;
    }

    public Scene Clone()
    {
        var clone = new Scene
        {
            Name = Name,
            FilePath = FilePath,
            GameModule = GameModule,
            IsDirty = IsDirty,
            _nextEntityId = _nextEntityId
        };
        foreach (var ent in RootEntities)
        {
            var entClone = Services.SceneOperationService.CloneEntity(clone, ent);
        }
        return clone;
    }

    public Entity? FindEntity(string name)
    {
        foreach (var ent in RootEntities)
        {
            if (ent.Name == name) return ent;
            foreach (var child in ent.Children)
            {
                if (child.Name == name) return child;
            }
        }
        return null;
    }

    public static Scene CreateDefault2D()
    {
        var scene = new Scene { Name = "Main2DScene", GameModule = "platformer" };

        var camera = scene.CreateEntity("Main Camera");
        camera.Transform.PositionX = 0.0f;
        camera.Transform.PositionY = 0.0f;
        camera.Transform.PositionZ = -10.0f;
        camera.Components.Add(new CameraComponent { Projection = "Orthographic", FovOrSize = 5.0f });

        var light = scene.CreateEntity("Directional Light");
        light.Transform.PositionY = 100.0f;
        light.Components.Add(new LightComponent { LightType = "Directional", Intensity = 1.0f });

        var player = scene.CreateEntity("Player");
        player.Tag = "Player";
        player.Transform.PositionX = 0.0f;
        player.Transform.PositionY = 0.0f;
        player.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/hero.png" });
        player.Components.Add(new RigidbodyComponent { BodyType = "Dynamic", Mass = 1.0f });
        player.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 32.0f, SizeY = 32.0f });
        player.Components.Add(new ScriptComponent { ScriptFile = "@scripts://player_movement.c" });

        var floor = scene.CreateEntity("Floor");
        floor.Transform.PositionX = 0.0f;
        floor.Transform.PositionY = -150.0f;
        floor.Transform.ScaleX = 20.0f;
        floor.Components.Add(new SpriteRendererComponent { TexturePath = "@assets://textures/tiles.png" });
        floor.Components.Add(new ColliderComponent { ShapeType = "Box2D", SizeX = 640.0f, SizeY = 32.0f });

        scene.IsDirty = false;
        return scene;
    }

    public static Scene CreateDefault3D()
    {
        return Services.SceneTemplateService.Create3DSandboxScene();
    }

    private void OnPropertyChanged([CallerMemberName] string? name = null)
    {
        PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(name));
    }
}
