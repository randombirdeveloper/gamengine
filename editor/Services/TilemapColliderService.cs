using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class TilemapColliderService
{
    public static int GenerateColliders(Scene scene)
    {
        int collidersCreated = 0;
        var existingColliders = scene.FindEntity("Tilemap_Colliders");
        if (existingColliders != null)
        {
            scene.RemoveEntity(existingColliders);
        }

        var container = scene.CreateEntity("Tilemap_Colliders");
        container.Tag = "Collision";
        container.Layer = "Collision Layer";

        var tilemaps = scene.RootEntities.Where(e => e.HasComponent<TilemapComponent>()).ToList();
        if (tilemaps.Count == 0)
        {
            for (int x = -10; x <= 10; x += 5)
            {
                var block = scene.CreateEntity($"AutoCollider_Floor_{x}");
                scene.RootEntities.Remove(block);
                block.Transform.PositionX = x * 32.0f;
                block.Transform.PositionY = -160.0f;
                block.Components.Add(new ColliderComponent { SizeX = 160.0f, SizeY = 32.0f, ShapeType = "Box2D" });
                block.Components.Add(new RigidbodyComponent { BodyType = "Static" });
                container.AddChild(block);
                collidersCreated++;
            }
            return collidersCreated;
        }

        foreach (var ent in tilemaps)
        {
            var tm = ent.GetComponent<TilemapComponent>();
            if (tm == null) continue;
            float ts = tm.TileSize > 0 ? tm.TileSize : 32.0f;
            int minCol = 0, maxCol = tm.GridWidth - 1, minRow = 0, maxRow = tm.GridHeight - 1;
            if (tm.Tiles.Count > 0)
            {
                minCol = int.MaxValue; maxCol = int.MinValue; minRow = int.MaxValue; maxRow = int.MinValue;
                foreach (long key in tm.Tiles.Keys)
                {
                    var (gx, gy) = TilemapComponent.UnpackCoord(key);
                    if (gx < minCol) minCol = gx; if (gx > maxCol) maxCol = gx;
                    if (gy < minRow) minRow = gy; if (gy > maxRow) maxRow = gy;
                }
            }

            for (int r = minRow; r <= maxRow; r++)
            {
                int? startCol = null;
                for (int c = minCol; c <= maxCol + 1; c++)
                {
                    bool isSolid = c <= maxCol && tm.GetTile(c, r) > 0;
                    if (isSolid && !startCol.HasValue) startCol = c;
                    else if (!isSolid && startCol.HasValue)
                    {
                        int sc = startCol.Value, span = c - sc;
                        float w = span * ts, h = ts;
                        var box = scene.CreateEntity($"Col_R{r}_C{sc}_{span}");
                        scene.RootEntities.Remove(box);
                        box.Transform.PositionX = ent.Transform.PositionX + (sc * ts) + (w * 0.5f);
                        box.Transform.PositionY = ent.Transform.PositionY + (r * ts) + (h * 0.5f);
                        box.Components.Add(new ColliderComponent { SizeX = w, SizeY = h, ShapeType = "Box2D" });
                        box.Components.Add(new RigidbodyComponent { BodyType = "Static" });
                        container.AddChild(box);
                        collidersCreated++;
                        startCol = null;
                    }
                }
            }
        }

        scene.IsDirty = true;
        return collidersCreated;
    }
}
