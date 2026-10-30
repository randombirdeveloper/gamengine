namespace GameEngine.Editor.Services;

public interface IEditorCommand
{
    string Description { get; }
    void Execute();
    void Undo();
}

public sealed class HistoryService
{
    private readonly Stack<IEditorCommand> _undoStack = new();
    private readonly Stack<IEditorCommand> _redoStack = new();

    public event Action? HistoryChanged;

    public bool CanUndo => _undoStack.Count > 0;
    public bool CanRedo => _redoStack.Count > 0;

    public string UndoActionName => CanUndo ? _undoStack.Peek().Description : "";
    public string RedoActionName => CanRedo ? _redoStack.Peek().Description : "";

    public IReadOnlyList<IEditorCommand> UndoHistory => _undoStack.ToList();
    public IReadOnlyList<IEditorCommand> RedoHistory => _redoStack.ToList();

    public void Execute(IEditorCommand command)
    {
        command.Execute();
        _undoStack.Push(command);
        _redoStack.Clear();
        HistoryChanged?.Invoke();
    }

    public void Undo()
    {
        if (!CanUndo) return;
        var cmd = _undoStack.Pop();
        cmd.Undo();
        _redoStack.Push(cmd);
        HistoryChanged?.Invoke();
    }

    public void Redo()
    {
        if (!CanRedo) return;
        var cmd = _redoStack.Pop();
        cmd.Execute();
        _undoStack.Push(cmd);
        HistoryChanged?.Invoke();
    }

    public void Clear()
    {
        _undoStack.Clear();
        _redoStack.Clear();
        HistoryChanged?.Invoke();
    }
}
