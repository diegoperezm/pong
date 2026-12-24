#ifndef TILE_TYPES_H
#define TILE_TYPES_H

#include <stdint.h>

/* Base identity of a tile. Effects are stored separately. */
typedef uint8_t TileType;
enum {
    TILE_PLAYER = 0,
    TILE_GRASS,
    TILE_ROCK,
    TILE_TYPE_COUNT
};

typedef enum {
    EFFECT_NONE     = 0u,
    EFFECT_FROZEN   = 1u << 0,
    EFFECT_MAGNETIC = 1u << 1
} TileEffects;

typedef struct {
    TileType type;
    unsigned int effects;
    float frozen_remaining;
    float magnetic_remaining;
} Tile;

const char *tile_type_name(TileType type);

#endif
