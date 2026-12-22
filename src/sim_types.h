#ifndef SIM_TYPES_H
#define SIM_TYPES_H

#include <stdbool.h>
#include <stdint.h>

#include "config.h"
#include "rng.h"
#include "tile_types.h"

#if TOTAL_TILES > 256
#error "uint8_t tile IDs and board indices support at most 256 cells"
#endif

#if FROZEN_TILE_VALUE == 0 || FROZEN_TILE_VALUE >= TOTAL_TILES
#error "FROZEN_TILE_VALUE must identify a numbered tile on the board"
#endif

#if MAGNETIC_TILE_VALUE == 0 || MAGNETIC_TILE_VALUE >= TOTAL_TILES
#error "MAGNETIC_TILE_VALUE must identify a numbered tile on the board"
#endif

#if FROZEN_TILE_VALUE == MAGNETIC_TILE_VALUE
#error "Frozen and magnetic tile identities must be different"
#endif

/* The result of one accepted player action. Unlocking is not a board move. */
typedef enum {
    MOVE_KIND_NONE = 0,
    MOVE_KIND_UNLOCKED,
    MOVE_KIND_SLID
} MoveKind;

typedef struct {
    /* Position -> tile identity. Zero represents the empty cell. */
    uint8_t board[TOTAL_TILES];

    /* Tile identity -> configuration and mutable state. Index zero is unused. */
    TileType tile_type[TOTAL_TILES];
    uint8_t  tile_flags[TOTAL_TILES];

    uint8_t  empty_index;
    uint32_t move_count;
    uint64_t seed;
    Rng      rng;
    bool     is_solved;
    bool     match_over;
} SimulationState;

typedef struct {
    MoveKind kind;
    uint8_t  tile_value;
    uint8_t  from_index;
    uint8_t  to_index;
} MoveResult;

#endif
