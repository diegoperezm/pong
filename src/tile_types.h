#ifndef TILE_TYPES_H
#define TILE_TYPES_H

#include <stdint.h>

/* Store the type code in one byte rather than relying on enum storage size. */
typedef uint8_t TileType;
enum {
    TILE_EMPTY = 0,
    TILE_NORMAL,
    TILE_FROZEN,
    TILE_MAGNETIC
};

/* Mutable per-tile flags. Index these arrays by tile value, never board cell. */
#define TILE_FLAG_UNLOCKED ((uint8_t)0x01u)

/* Special tile identities for the default 4x4 puzzle. */
#define FROZEN_TILE_VALUE  5u
#define MAGNETIC_TILE_VALUE 8u

const char *tile_type_name(TileType type);

#endif
