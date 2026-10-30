using GameEngine.Editor.Models;

namespace GameEngine.Editor.Services;

public static class AutoTilingService
{
    public const int NeighborNorth = 1;
    public const int NeighborNorthEast = 2;
    public const int NeighborEast = 4;
    public const int NeighborSouthEast = 8;
    public const int NeighborSouth = 16;
    public const int NeighborSouthWest = 32;
    public const int NeighborWest = 64;
    public const int NeighborNorthWest = 128;

    public static int CalculateBitmask(TilemapComponent tilemap, int x, int y, int matchTileId)
    {
        int mask = 0;
        if (tilemap.GetTile(x, y + 1) == matchTileId) mask |= NeighborNorth;
        if (tilemap.GetTile(x + 1, y + 1) == matchTileId) mask |= NeighborNorthEast;
        if (tilemap.GetTile(x + 1, y) == matchTileId) mask |= NeighborEast;
        if (tilemap.GetTile(x + 1, y - 1) == matchTileId) mask |= NeighborSouthEast;
        if (tilemap.GetTile(x, y - 1) == matchTileId) mask |= NeighborSouth;
        if (tilemap.GetTile(x - 1, y - 1) == matchTileId) mask |= NeighborSouthWest;
        if (tilemap.GetTile(x - 1, y) == matchTileId) mask |= NeighborWest;
        if (tilemap.GetTile(x - 1, y + 1) == matchTileId) mask |= NeighborNorthWest;
        return mask;
    }

    public static string GetTileVariantName(int bitmask)
    {
        bool hasN = (bitmask & NeighborNorth) != 0;
        bool hasS = (bitmask & NeighborSouth) != 0;
        bool hasE = (bitmask & NeighborEast) != 0;
        bool hasW = (bitmask & NeighborWest) != 0;

        if (hasN && hasS && hasE && hasW) return "Center";
        if (hasN && hasS && hasE && !hasW) return "Edge_West";
        if (hasN && hasS && !hasE && hasW) return "Edge_East";
        if (hasN && !hasS && hasE && hasW) return "Edge_South";
        if (!hasN && hasS && hasE && hasW) return "Edge_North";
        if (!hasN && hasS && !hasE && hasW) return "Corner_NorthEast";
        if (!hasN && hasS && hasE && !hasW) return "Corner_NorthWest";
        if (hasN && !hasS && !hasE && hasW) return "Corner_SouthEast";
        if (hasN && !hasS && hasE && !hasW) return "Corner_SouthWest";
        return "Single";
    }
}
