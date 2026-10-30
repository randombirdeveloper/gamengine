using System.Collections.ObjectModel;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class SelectionService
{
    public ObservableCollection<Entity> SelectedEntities { get; } = new();

    public Entity? PrimarySelected => SelectedEntities.Count > 0 ? SelectedEntities[^1] : null;

    public void SelectSingle(Entity? entity)
    {
        foreach (var ent in SelectedEntities) ent.IsSelected = false;
        SelectedEntities.Clear();
        if (entity != null)
        {
            entity.IsSelected = true;
            SelectedEntities.Add(entity);
        }
    }

    public void ToggleSelect(Entity entity)
    {
        if (SelectedEntities.Contains(entity))
        {
            entity.IsSelected = false;
            SelectedEntities.Remove(entity);
        }
        else
        {
            entity.IsSelected = true;
            SelectedEntities.Add(entity);
        }
    }

    public void AddToSelection(Entity entity)
    {
        if (!SelectedEntities.Contains(entity))
        {
            entity.IsSelected = true;
            SelectedEntities.Add(entity);
        }
    }

    public void Clear()
    {
        foreach (var ent in SelectedEntities) ent.IsSelected = false;
        SelectedEntities.Clear();
    }

    public bool IsSelected(Entity entity) => SelectedEntities.Contains(entity);

    public void SelectInWorldRect(Scene scene, float minX, float minY, float maxX, float maxY, bool additive)
    {
        if (!additive) Clear();
        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible) continue;
            float px = ent.Transform.PositionX;
            float py = ent.Transform.PositionY;
            if (px >= minX && px <= maxX && py >= minY && py <= maxY)
            {
                AddToSelection(ent);
            }
        }
    }
}
