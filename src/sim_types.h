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

typedef enum {
    MOVE_KIND_NONE = 0,
    MOVE_KIND_SLID
} MoveKind;

typedef struct {
    /* Position -> tile identity. Zero represents the empty cell. */
    uint8_t board[TOTAL_TILES];

    /* Tile identity -> base type and temporary effects. Index zero is unused. */
    Tile tiles[TOTAL_TILES];

    uint8_t empty_index;
    uint32_t move_count;
    uint64_t seed;
    Rng rng;
    bool is_solved;
    bool match_over;
} SimulationState;

typedef struct {
    MoveKind kind;
    uint8_t tile_value;
    uint8_t from_index;
    uint8_t to_index;
} MoveResult;

#endif
