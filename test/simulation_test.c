#include "simulation.h"

#include "config.h"
#include "tile_types.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void setup_ordered_state(SimulationState *state)
{
    int i;

    memset(state, 0, sizeof(*state));
    for (i = 1; i < TOTAL_TILES; ++i) {
        state->tile_type[i] = TILE_NORMAL;
        state->board[i - 1] = (uint8_t)i;
    }
    state->board[TOTAL_TILES - 1] = 0u;
    state->empty_index = (uint8_t)(TOTAL_TILES - 1);
}

static void test_frozen_tile(void)
{
    SimulationState state;
    MoveResult result;
    uint8_t tmp;

    setup_ordered_state(&state);

    /* Put tile 5 immediately left of the empty cell. */
    tmp = state.board[4];
    state.board[4] = state.board[14];
    state.board[14] = tmp;
    state.tile_type[5] = TILE_FROZEN;

    assert(sim_move(&state, DIR_RIGHT, &result, NULL));
    assert(result.kind == MOVE_KIND_UNLOCKED);
    assert(result.tile_value == 5u);
    assert(state.board[14] == 5u);
    assert(state.board[15] == 0u);
    assert((state.tile_flags[5] & TILE_FLAG_UNLOCKED) != 0u);
    assert(state.move_count == 0u);

    /* The next identical input slides the now-thawed tile. */
    assert(sim_move(&state, DIR_RIGHT, &result, NULL));
    assert(result.kind == MOVE_KIND_SLID);
    assert(result.tile_value == 5u);
    assert(state.board[14] == 0u);
    assert(state.board[15] == 5u);
    assert(state.empty_index == 14u);
    assert(state.move_count == 1u);
}

static void test_magnetic_tile_round_trip(void)
{
    SimulationState state;
    uint8_t original[TOTAL_TILES];
    uint8_t tmp;
    MoveResult result;

    setup_ordered_state(&state);

    /* Place magnetic tile 8 at cell 3; it can jump down to empty cell 15. */
    tmp = state.board[3];
    state.board[3] = state.board[7];
    state.board[7] = tmp;
    state.tile_type[8] = TILE_MAGNETIC;
    memcpy(original, state.board, sizeof(original));

    assert(sim_move(&state, DIR_DOWN, &result, NULL));
    assert(result.kind == MOVE_KIND_SLID);
    assert(result.tile_value == 8u);
    assert(result.from_index == 3u);
    assert(result.to_index == 15u);
    assert(state.board[15] == 8u);
    assert(state.board[3] == 0u);
    assert(state.empty_index == 3u);

    /* Opposite-direction movement restores the exact prior board. */
    assert(sim_move(&state, DIR_UP, &result, NULL));
    assert(result.kind == MOVE_KIND_SLID);
    assert(result.tile_value == 8u);
    assert(state.empty_index == 15u);
    assert(memcmp(original, state.board, sizeof(original)) == 0);
}


static void test_intercepted_move_is_rejected(void)
{
    SimulationState state;
    uint8_t tmp;
    MoveResult result;

    setup_ordered_state(&state);

    /* Empty at cell 2, normal tile 2 to its left, magnet to its right. */
    tmp = state.board[2];
    state.board[2] = state.board[15];
    state.board[15] = tmp;
    state.empty_index = 2u;

    tmp = state.board[3];
    state.board[3] = state.board[7];
    state.board[7] = tmp;
    state.tile_type[8] = TILE_MAGNETIC;

    /* Moving tile 2 right would make the reverse input select the magnet. */
    assert(!sim_can_move(&state, DIR_RIGHT));
    assert(!sim_move(&state, DIR_RIGHT, &result, NULL));
}

static void test_match_initialization(void)
{
    uint64_t seed;

    for (seed = 0u; seed < 64u; ++seed) {
        SimulationState state;
        EventQueue events;
        bool seen[TOTAL_TILES] = { false };
        bool has_action = false;
        int i;

        event_queue_clear(&events);
        sim_begin_match(&state, 0x12345678u + seed, &events);

        assert(state.empty_index < TOTAL_TILES);
        assert(state.tile_type[FROZEN_TILE_VALUE] == TILE_FROZEN);
        assert(state.tile_type[MAGNETIC_TILE_VALUE] == TILE_MAGNETIC);
        assert((state.tile_flags[FROZEN_TILE_VALUE] & TILE_FLAG_UNLOCKED) == 0u);
        assert(!sim_check_solved(&state));

        for (i = 0; i < TOTAL_TILES; ++i) {
            uint8_t value = state.board[i];
            assert(value < TOTAL_TILES);
            assert(!seen[value]);
            seen[value] = true;
            if (value == 0u) {
                assert((uint8_t)i == state.empty_index);
            }
        }

        for (i = 0; i < TOTAL_TILES; ++i) {
            assert(seen[i]);
        }

        for (i = (int)DIR_UP; i <= (int)DIR_RIGHT; ++i) {
            if (sim_can_move(&state, (Direction)i)) {
                has_action = true;
            }
        }
        assert(has_action);

        {
            SimEvent latest;
            assert(event_queue_recent(&events, 0u, &latest));
            assert(latest.type == EVT_MATCH_STARTED);
        }
    }
}

int main(void)
{
    test_frozen_tile();
    test_magnetic_tile_round_trip();
    test_intercepted_move_is_rejected();
    test_match_initialization();
    puts("simulation tests passed");
    return 0;
}
