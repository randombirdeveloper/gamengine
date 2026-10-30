using System.Collections.ObjectModel;
using System.Windows;
using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public sealed class SelectionService
{
    public ObservableCollection<Entity> SelectedEntities { get; } = new();

    public Entity? PrimarySelected => SelectedEntities.Count > 0 ? SelectedEntities[^1] : null;

    public void SelectSingle(Entity? entity)
    {
        SelectedEntities.Clear();
        if (entity != null)
        {
            SelectedEntities.Add(entity);
        }
    }

    public void ToggleSelect(Entity entity)
    {
        if (SelectedEntities.Contains(entity))
        {
            SelectedEntities.Remove(entity);
        }
        else
        {
            SelectedEntities.Add(entity);
        }
    }

    public void AddToSelection(Entity entity)
    {
        if (!SelectedEntities.Contains(entity))
        {
            SelectedEntities.Add(entity);
        }
    }

    public void Clear()
    {
        SelectedEntities.Clear();
    }

    public bool IsSelected(Entity entity)
    {
        return SelectedEntities.Contains(entity);
    }

    public void SelectInWorldRect(Scene scene, float minX, float minY, float maxX, float maxY, bool additive)
    {
        if (!additive)
        {
            SelectedEntities.Clear();
        }

        foreach (var ent in scene.RootEntities)
        {
            if (!ent.IsActive || !ent.IsVisible) continue;
            float px = ent.Transform.PositionX;
            float py = ent.Transform.PositionY;
            if (px >= minX && px <= maxX && py >= minY && py <= maxY)
            {
                if (!SelectedEntities.Contains(ent))
                {
                    SelectedEntities.Add(ent);
                }
            }
        }
    }
}
