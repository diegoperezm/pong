#include "simulation.h"

#include "config.h"
#include "rng.h"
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

const char *tile_type_name(TileType type)
{
    switch (type) {
        case TILE_NORMAL:   return "NORMAL";
        case TILE_FROZEN:   return "FROZEN";
        case TILE_MAGNETIC: return "MAGNETIC";
        case TILE_EMPTY:    return "EMPTY";
        default:            return "INVALID";
    }
}

static bool position_in_bounds(int row, int col)
{
    return row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE;
}

/*
 * Direction is the direction in which a tile travels toward the empty cell.
 *
 * Normal/frozen tiles must be adjacent to the empty cell.
 * A magnetic tile may exchange positions with the empty cell anywhere along
 * the same row or column. Intervening tiles are not moved. This is deliberately
 * a reversible operation: applying the opposite direction moves the magnet
 * back to its previous position.
 *
 * If a magnetic tile exists on the selected ray, it takes priority over the
 * adjacent ordinary tile. This makes the four directional inputs unambiguous.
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
        !direction_delta(direction, &dr, &dc)) {
        return false;
    }

    empty_row = (int)state->empty_index / BOARD_SIZE;
    empty_col = (int)state->empty_index % BOARD_SIZE;

    /* First search the entire ray for a magnetic tile. */
    row = empty_row - dr;
    col = empty_col - dc;

    while (position_in_bounds(row, col)) {
        uint8_t index = (uint8_t)(row * BOARD_SIZE + col);
        uint8_t value = state->board[index];

        if (value != 0u && value < TOTAL_TILES &&
            state->tile_type[value] == TILE_MAGNETIC) {
            *source_index = index;
            return true;
        }

        row -= dr;
        col -= dc;
    }

    /* No magnet on this ray: only the immediately adjacent tile can move. */
    adjacent_row = empty_row - dr;
    adjacent_col = empty_col - dc;

    if (!position_in_bounds(adjacent_row, adjacent_col)) {
        return false;
    }

    *source_index = (uint8_t)(adjacent_row * BOARD_SIZE + adjacent_col);
    return state->board[*source_index] != 0u;
}

static bool swap_is_reversible(const SimulationState *state, Direction direction,
                               uint8_t source_index);

static bool source_can_slide(const SimulationState *state, Direction direction,
                             uint8_t source_index)
{
    SimulationState probe;
    uint8_t         tile_value;

    if (!state || source_index >= TOTAL_TILES) {
        return false;
    }

    tile_value = state->board[source_index];
    if (tile_value == 0u || tile_value >= TOTAL_TILES) {
        return false;
    }

    probe = *state;
    if (probe.tile_type[tile_value] == TILE_FROZEN) {
        probe.tile_flags[tile_value] |= TILE_FLAG_UNLOCKED;
    }

    return swap_is_reversible(&probe, direction, source_index);
}

bool sim_can_move(const SimulationState *state, Direction direction)
{
    uint8_t source_index;

    if (!state || state->match_over || state->is_solved) {
        return false;
    }

    return find_source_index(state, direction, &source_index) &&
           source_can_slide(state, direction, source_index);
}

/*
 * Performs the board exchange only. It does not enforce frozen-tile rules,
 * count moves, emit events, or update win state. Shuffle uses this low-level
 * operation to construct a state reachable through reversible board moves.
 */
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
    tile_value        = state->board[source_index];

    if (tile_value == 0u || tile_value >= TOTAL_TILES) {
        return false;
    }

    assert(state->board[destination_index] == 0u);

    state->board[destination_index] = tile_value;
    state->board[source_index] = 0u;
    state->empty_index = source_index;

    if (result) {
        result->kind       = MOVE_KIND_SLID;
        result->tile_value = tile_value;
        result->from_index = source_index;
        result->to_index   = destination_index;
    }

    return true;
}

/*
 * Reject a board exchange if the opposite directional input would resolve to
 * a different tile (for example, a magnetic tile intercepting the reverse ray).
 * This keeps every accepted slide reversible and prevents the special tile
 * from creating accidental dead ends.
 */
static bool swap_is_reversible(const SimulationState *state, Direction direction,
                               uint8_t source_index)
{
    SimulationState probe;
    uint8_t         destination_index;
    uint8_t         reverse_source;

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
    uint8_t tile_value;
    MoveResult move = {0};

    if (result) {
        *result = move;
    }

    if (!state || state->match_over || state->is_solved ||
        !find_source_index(state, direction, &source_index)) {
        return false;
    }

    tile_value = state->board[source_index];
    if (tile_value == 0u || tile_value >= TOTAL_TILES) {
        return false;
    }

    /* A locked frozen tile consumes one input to thaw, but does not slide. */
    if (state->tile_type[tile_value] == TILE_FROZEN &&
        (state->tile_flags[tile_value] & TILE_FLAG_UNLOCKED) == 0u) {
        if (!source_can_slide(state, direction, source_index)) {
            return false;
        }

        state->tile_flags[tile_value] |= TILE_FLAG_UNLOCKED;

        move.kind       = MOVE_KIND_UNLOCKED;
        move.tile_value = tile_value;
        move.from_index = source_index;
        move.to_index   = source_index;

        if (result) {
            *result = move;
        }

        push_event(events, EVT_TILE_UNLOCKED, state->move_count,
                   tile_value, source_index, source_index);
        return true;
    }

    if (!swap_is_reversible(state, direction, source_index)) {
        return false;
    }

    if (!apply_swap(state, source_index, &move)) {
        return false;
    }

    state->move_count++;
    state->is_solved  = sim_check_solved(state);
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

            candidates[candidate_count] = direction;
            candidate_count++;
        }

        /* Do not stall if avoiding the immediate reverse removed every move. */
        if (candidate_count == 0) {
            for (i = 0; i < 4; ++i) {
                uint8_t source_index;
                if (find_source_index(state, directions[i], &source_index) &&
                    swap_is_reversible(state, directions[i], source_index)) {
                    candidates[candidate_count] = directions[i];
                    candidate_count++;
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
                /* Shuffle moves are ordinary reversible exchanges. Frozen
                   tiles are allowed to move here; the player must thaw one
                   on its first reverse-path attempt. */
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

    /* Default every numbered tile to NORMAL. Metadata is indexed by identity. */
    for (i = 1; i < TOTAL_TILES; ++i) {
        state->tile_type[i] = TILE_NORMAL;
        state->tile_flags[i] = 0u;
    }

    state->tile_type[FROZEN_TILE_VALUE] = TILE_FROZEN;
    state->tile_type[MAGNETIC_TILE_VALUE] = TILE_MAGNETIC;
    state->tile_flags[FROZEN_TILE_VALUE] = 0u; /* Frozen starts locked. */

    for (i = 0; i < TOTAL_TILES - 1; ++i) {
        state->board[i] = (uint8_t)(i + 1);
    }

    state->board[TOTAL_TILES - 1] = 0u;
    state->empty_index = (uint8_t)(TOTAL_TILES - 1);

    shuffle_board(state);

    /* Extremely unlikely, but guarantee that the opening board is not solved. */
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
