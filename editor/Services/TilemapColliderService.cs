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

            for (int r = 0; r < tm.GridHeight; r++)
            {
                int startCol = -1;
                for (int c = 0; c < tm.GridWidth; c++)
                {
                    int tileId = tm.GetTile(c, r);
                    bool isSolid = (tileId > 0);

                    if (isSolid && startCol == -1) startCol = c;
                    else if (!isSolid && startCol != -1)
                    {
                        int span = c - startCol;
                        float w = span * ts;
                        float h = ts;
                        float cx = ent.Transform.PositionX + (startCol * ts) + (w * 0.5f);
                        float cy = ent.Transform.PositionY - (r * ts) - (h * 0.5f);

                        var box = scene.CreateEntity($"Col_R{r}_C{startCol}_{span}");
                        box.Transform.PositionX = cx;
                        box.Transform.PositionY = cy;
                        box.Components.Add(new ColliderComponent { SizeX = w, SizeY = h, ShapeType = "Box2D" });
                        box.Components.Add(new RigidbodyComponent { BodyType = "Static" });
                        container.AddChild(box);
                        collidersCreated++;
                        startCol = -1;
                    }
                }
                if (startCol != -1)
                {
                    int span = tm.GridWidth - startCol;
                    float w = span * ts, h = ts;
                    float cx = ent.Transform.PositionX + (startCol * ts) + (w * 0.5f);
                    float cy = ent.Transform.PositionY - (r * ts) - (h * 0.5f);

                    var box = scene.CreateEntity($"Col_R{r}_C{startCol}_{span}");
                    box.Transform.PositionX = cx; box.Transform.PositionY = cy;
                    box.Components.Add(new ColliderComponent { SizeX = w, SizeY = h, ShapeType = "Box2D" });
                    box.Components.Add(new RigidbodyComponent { BodyType = "Static" });
                    container.AddChild(box);
                    collidersCreated++;
                }
            }
        }

        scene.IsDirty = true;
        return collidersCreated;
    }
}
