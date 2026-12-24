#include "tile_behaviors.h"

static bool tile_is_frozen(const Tile *tile)
{
    return tile && (tile->effects & EFFECT_FROZEN) != 0u;
}

static bool tile_is_magnetic(const Tile *tile)
{
    return tile && (tile->effects & EFFECT_MAGNETIC) != 0u;
}

/* All current tile types slide normally; effects modify that base behavior. */
static bool player_can_move(const Tile *tile, bool adjacent)
{
    return !tile_is_frozen(tile) && (adjacent || tile_is_magnetic(tile));
}

static bool grass_can_move(const Tile *tile, bool adjacent)
{
    return !tile_is_frozen(tile) && (adjacent || tile_is_magnetic(tile));
}

static bool rock_can_move(const Tile *tile, bool adjacent)
{
    return !tile_is_frozen(tile) && (adjacent || tile_is_magnetic(tile));
}

static bool player_selects_remote(const Tile *tile)
{
    return tile_is_magnetic(tile);
}

static bool grass_selects_remote(const Tile *tile)
{
    return tile_is_magnetic(tile);
}

static bool rock_selects_remote(const Tile *tile)
{
    return tile_is_magnetic(tile);
}

static const TileBehavior behaviors[TILE_TYPE_COUNT] = {
    [TILE_PLAYER] = { "PLAYER", player_can_move, player_selects_remote },
    [TILE_GRASS]  = { "GRASS",  grass_can_move,  grass_selects_remote  },
    [TILE_ROCK]   = { "ROCK",   rock_can_move,   rock_selects_remote   }
};

const TileBehavior *tile_behavior_for(TileType type)
{
    if ((unsigned int)type >= (unsigned int)TILE_TYPE_COUNT) {
        return 0;
    }
    return &behaviors[type];
}

const char *tile_type_name(TileType type)
{
    const TileBehavior *behavior = tile_behavior_for(type);
    return behavior ? behavior->name : "INVALID";
}
