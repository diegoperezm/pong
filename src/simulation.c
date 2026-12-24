#include "simulation.h"

#include "config.h"
#include "rng.h"
#include "tile_behaviors.h"
#include "tile_types.h"

#include <assert.h>
#include <string.h>

static bool direction_delta(Direction direction, int *dr, int *dc)
{
    if (!dr || !dc) {
        return false;
    }

    switch (direction) {
        case DIR_UP:    *dr = -1; *dc =  0; return true;
        case DIR_DOWN:  *dr =  1; *dc =  0; return true;
        case DIR_LEFT:  *dr =  0; *dc = -1; return true;
        case DIR_RIGHT: *dr =  0; *dc =  1; return true;
        default: return false;
    }
}

static Direction opposite_direction(Direction direction)
{
    switch (direction) {
        case DIR_UP:    return DIR_DOWN;
        case DIR_DOWN:  return DIR_UP;
        case DIR_LEFT:  return DIR_RIGHT;
        case DIR_RIGHT: return DIR_LEFT;
        default:        return DIR_NONE;
    }
}

static bool position_in_bounds(int row, int col)
{
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

static const TileBehavior *behavior_for_value(const SimulationState *state,
                                               uint8_t tile_value)
{
    if (!state || tile_value == 0u || tile_value >= TOTAL_TILES) {
        return NULL;
    }
    return tile_behavior_for(state->tiles[tile_value].type);
}

/*
 * Select a magnetic tile anywhere on the directional ray first. Otherwise,
 * select the adjacent tile. The behavior table decides which base tile types
 * can use remote movement and whether the selected tile can currently move.
 */
static bool find_source_index(const SimulationState *state, Direction direction,
                              uint8_t *source_index)
{
    int dr = 0;
    int dc = 0;
    int empty_row;
    int empty_col;
    int row;
    int col;
    int adjacent_row;
    int adjacent_col;

    if (!state || !source_index ||
        !direction_delta(direction, &dr, &dc) ||
        state->empty_index >= TOTAL_TILES) {
        return false;
    }

    empty_row = (int)state->empty_index / BOARD_SIZE;
    empty_col = (int)state->empty_index % BOARD_SIZE;

    row = empty_row - dr;
    col = empty_col - dc;

    while (position_in_bounds(row, col)) {
        uint8_t index = (uint8_t)(row * BOARD_SIZE + col);
        uint8_t value = state->board[index];
        const TileBehavior *behavior = behavior_for_value(state, value);

        if (behavior && behavior->selects_remote_source(&state->tiles[value])) {
            *source_index = index;
            return true;
        }

        row -= dr;
        col -= dc;
    }

    adjacent_row = empty_row - dr;
    adjacent_col = empty_col - dc;

    if (!position_in_bounds(adjacent_row, adjacent_col)) {
        return false;
    }

    *source_index = (uint8_t)(adjacent_row * BOARD_SIZE + adjacent_col);
    return state->board[*source_index] != 0u;
}

static bool source_can_slide(const SimulationState *state, Direction direction,
                             uint8_t source_index)
{
    uint8_t tile_value;
    int dr = 0;
    int dc = 0;
    int source_row;
    int source_col;
    int empty_row;
    int empty_col;
    bool adjacent;
    const TileBehavior *behavior;

    if (!state || source_index >= TOTAL_TILES ||
        !direction_delta(direction, &dr, &dc)) {
        return false;
    }

    tile_value = state->board[source_index];
    behavior = behavior_for_value(state, tile_value);
    if (!behavior) {
        return false;
    }

    source_row = (int)source_index / BOARD_SIZE;
    source_col = (int)source_index % BOARD_SIZE;
    empty_row = (int)state->empty_index / BOARD_SIZE;
    empty_col = (int)state->empty_index % BOARD_SIZE;
    adjacent = (source_row == empty_row - dr &&
                source_col == empty_col - dc);

    return behavior->can_move(&state->tiles[tile_value], adjacent);
}

static bool swap_is_reversible(const SimulationState *state, Direction direction,
                               uint8_t source_index);

bool sim_can_move(const SimulationState *state, Direction direction)
{
    uint8_t source_index;

    if (!state || state->match_over || state->is_solved) {
        return false;
    }

    return find_source_index(state, direction, &source_index) &&
           source_can_slide(state, direction, source_index) &&
           swap_is_reversible(state, direction, source_index);
}

/* Board exchange only; tile metadata remains indexed by tile identity. */
static bool apply_swap(SimulationState *state, uint8_t source_index,
                       MoveResult *result)
{
    uint8_t destination_index;
    uint8_t tile_value;

    if (!state || source_index >= TOTAL_TILES ||
        state->empty_index >= TOTAL_TILES) {
        return false;
    }

    destination_index = state->empty_index;
    tile_value = state->board[source_index];

    if (tile_value == 0u || tile_value >= TOTAL_TILES) {
        return false;
    }

    assert(state->board[destination_index] == 0u);

    state->board[destination_index] = tile_value;
    state->board[source_index] = 0u;
    state->empty_index = source_index;

    if (result) {
        result->kind = MOVE_KIND_SLID;
        result->tile_value = tile_value;
        result->from_index = source_index;
        result->to_index = destination_index;
    }

    return true;
}

/* Reject swaps whose opposite directional input would not restore the board. */
static bool swap_is_reversible(const SimulationState *state, Direction direction,
                               uint8_t source_index)
{
    SimulationState probe;
    uint8_t destination_index;
    uint8_t reverse_source;

    if (!state) {
        return false;
    }

    probe = *state;
    destination_index = probe.empty_index;

    if (!apply_swap(&probe, source_index, NULL)) {
        return false;
    }

    return find_source_index(&probe, opposite_direction(direction),
                             &reverse_source) &&
           reverse_source == destination_index;
}

bool sim_check_solved(const SimulationState *state)
{
    int i;

    if (!state) {
        return false;
    }

    for (i = 0; i < TOTAL_TILES - 1; ++i) {
        if (state->board[i] != (uint8_t)(i + 1)) {
            return false;
        }
    }

    return state->board[TOTAL_TILES - 1] == 0u;
}

static void push_event(EventQueue *events, EventType type,
                       uint32_t move_count, uint8_t tile_value,
                       uint8_t from_index, uint8_t to_index)
{
    SimEvent event;

    if (!events) {
        return;
    }

    event.move_count = move_count;
    event.type = type;
    event.tile_value = tile_value;
    event.from_index = from_index;
    event.to_index = to_index;
    event_queue_push(events, &event);
}

bool sim_move(SimulationState *state, Direction direction, MoveResult *result,
              EventQueue *events)
{
    uint8_t source_index;
    MoveResult move = {0};

    if (result) {
        *result = move;
    }

    if (!state || state->match_over || state->is_solved ||
        !find_source_index(state, direction, &source_index) ||
        !source_can_slide(state, direction, source_index) ||
        !swap_is_reversible(state, direction, source_index)) {
        return false;
    }

    if (!apply_swap(state, source_index, &move)) {
        return false;
    }

    state->move_count++;
    state->is_solved = sim_check_solved(state);
    state->match_over = state->is_solved;

    if (result) {
        *result = move;
    }

    push_event(events, EVT_TILE_SLID, state->move_count,
               move.tile_value, move.from_index, move.to_index);

    if (state->match_over) {
        push_event(events, EVT_MATCH_ENDED, state->move_count,
                   move.tile_value, move.from_index, move.to_index);
    }

    return true;
}

bool sim_apply_effect(SimulationState *state, uint8_t tile_value,
                      unsigned int effect, float duration)
{
    const unsigned int valid_effects = EFFECT_FROZEN | EFFECT_MAGNETIC;
    Tile *tile;

    if (!state || tile_value == 0u || tile_value >= TOTAL_TILES ||
        effect == EFFECT_NONE || (effect & ~valid_effects) != 0u ||
        duration <= 0.0f) {
        return false;
    }

    tile = &state->tiles[tile_value];
    tile->effects |= effect;

    if ((effect & EFFECT_FROZEN) != 0u) {
        tile->frozen_remaining = duration;
    }
    if ((effect & EFFECT_MAGNETIC) != 0u) {
        tile->magnetic_remaining = duration;
    }

    return true;
}

void sim_update_effects(SimulationState *state, float frame_time)
{
    int i;

    if (!state || frame_time <= 0.0f) {
        return;
    }

    for (i = 1; i < TOTAL_TILES; ++i) {
        Tile *tile = &state->tiles[i];

        if ((tile->effects & EFFECT_FROZEN) != 0u) {
            tile->frozen_remaining -= frame_time;
            if (tile->frozen_remaining <= 0.0f) {
                tile->frozen_remaining = 0.0f;
                tile->effects &= ~((unsigned int)EFFECT_FROZEN);
            }
        }

        if ((tile->effects & EFFECT_MAGNETIC) != 0u) {
            tile->magnetic_remaining -= frame_time;
            if (tile->magnetic_remaining <= 0.0f) {
                tile->magnetic_remaining = 0.0f;
                tile->effects &= ~((unsigned int)EFFECT_MAGNETIC);
            }
        }
    }
}

static void shuffle_board(SimulationState *state)
{
    static const Direction directions[4] = {
        DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT
    };
    Direction previous = DIR_NONE;
    int step;

    for (step = 0; step < SHUFFLE_MOVE_COUNT; ++step) {
        Direction candidates[4];
        int candidate_count = 0;
        int i;

        for (i = 0; i < 4; ++i) {
            uint8_t source_index;
            Direction direction = directions[i];

            if (!find_source_index(state, direction, &source_index) ||
                !swap_is_reversible(state, direction, source_index)) {
                continue;
            }

            if (direction == opposite_direction(previous)) {
                continue;
            }

            candidates[candidate_count++] = direction;
        }

        if (candidate_count == 0) {
            for (i = 0; i < 4; ++i) {
                uint8_t source_index;
                if (find_source_index(state, directions[i], &source_index) &&
                    swap_is_reversible(state, directions[i], source_index)) {
                    candidates[candidate_count++] = directions[i];
                }
            }
        }

        if (candidate_count > 0) {
            uint32_t selected = rng_range(
                &state->rng, 0u, (uint32_t)candidate_count - 1u);
            Direction chosen = candidates[selected];
            uint8_t source_index;

            if (find_source_index(state, chosen, &source_index) &&
                swap_is_reversible(state, chosen, source_index)) {
                (void)apply_swap(state, source_index, NULL);
                previous = chosen;
            }
        }
    }
}

void sim_begin_match(SimulationState *state, uint64_t seed, EventQueue *events)
{
    int i;

    if (!state) {
        return;
    }

    memset(state, 0, sizeof(*state));
    state->seed = seed;
    rng_seed(&state->rng, seed, 1u);

    for (i = 1; i < TOTAL_TILES; ++i) {
        state->tiles[i].type = TILE_PLAYER;
    }

    /* Preserve the project's existing alternate tile appearances. These IDs
       define base types only; neither ID is reserved for a temporary effect. */
    if (TOTAL_TILES > 8) {
        state->tiles[5].type = TILE_GRASS;
        state->tiles[8].type = TILE_ROCK;
    }

    for (i = 0; i < TOTAL_TILES - 1; ++i) {
        state->board[i] = (uint8_t)(i + 1);
    }
    state->board[TOTAL_TILES - 1] = 0u;
    state->empty_index = (uint8_t)(TOTAL_TILES - 1);

    shuffle_board(state);

    if (sim_check_solved(state)) {
        int direction_index;
        for (direction_index = 0; direction_index < 4; ++direction_index) {
            uint8_t source_index;
            if (find_source_index(state, (Direction)(direction_index + 1),
                                  &source_index)) {
                (void)apply_swap(state, source_index, NULL);
                break;
            }
        }
    }

    state->move_count = 0u;
    state->is_solved = false;
    state->match_over = false;

    push_event(events, EVT_MATCH_STARTED, 0u, 0u, 0u, 0u);
}

void sim_shutdown(SimulationState *state)
{
    if (state) {
        memset(state, 0, sizeof(*state));
    }
}
