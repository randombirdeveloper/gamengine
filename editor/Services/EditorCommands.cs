using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class MoveEntityCommand : IEditorCommand
{
    private readonly Entity _entity;
    private readonly float _fromX, _fromY;
    private readonly float _toX, _toY;

    public string Description => $"Move {_entity.Name}";

    public MoveEntityCommand(Entity entity, float fromX, float fromY, float toX, float toY)
    {
        _entity = entity;
        _fromX = fromX;
        _fromY = fromY;
        _toX = toX;
        _toY = toY;
    }

    public void Execute()
    {
        _entity.Transform.PositionX = _toX;
        _entity.Transform.PositionY = _toY;
    }

    public void Undo()
    {
        _entity.Transform.PositionX = _fromX;
        _entity.Transform.PositionY = _fromY;
    }
}

public sealed class CreateEntityCommand : IEditorCommand
{
    private readonly Scene _scene;
    private readonly Entity _entity;

    public string Description => $"Create {_entity.Name}";

    public CreateEntityCommand(Scene scene, Entity entity)
    {
        _scene = scene;
        _entity = entity;
    }

    public void Execute()
    {
        if (!_scene.RootEntities.Contains(_entity))
        {
            _scene.RootEntities.Add(_entity);
            _scene.IsDirty = true;
        }
    }

    public void Undo()
    {
        _scene.RootEntities.Remove(_entity);
        _scene.IsDirty = true;
    }
}

public sealed class DeleteEntityCommand : IEditorCommand
{
    private readonly Scene _scene;
    private readonly Entity _entity;
    private readonly int _index;

    public string Description => $"Delete {_entity.Name}";

    public DeleteEntityCommand(Scene scene, Entity entity)
    {
        _scene = scene;
        _entity = entity;
        _index = _scene.RootEntities.IndexOf(entity);
    }

    public void Execute()
    {
        _scene.RootEntities.Remove(_entity);
        _scene.IsDirty = true;
    }

    public void Undo()
    {
        if (_index >= 0 && _index <= _scene.RootEntities.Count)
        {
            _scene.RootEntities.Insert(_index, _entity);
        }
        else
        {
            _scene.RootEntities.Add(_entity);
        }
        _scene.IsDirty = true;
    }
}
