#ifndef TILE_BEHAVIORS_H
#define TILE_BEHAVIORS_H

#include <stdbool.h>

#include "tile_types.h"

typedef struct {
    const char *name;
    bool (*can_move)(const Tile *tile, bool adjacent);
    bool (*selects_remote_source)(const Tile *tile);
} TileBehavior;

const TileBehavior *tile_behavior_for(TileType type);

#endif
