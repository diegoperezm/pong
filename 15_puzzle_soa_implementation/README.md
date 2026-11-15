# 15-puzzle: ID + SoA tile data implementation

This bundle implements the third design discussed in the conversation:

- `board[cell]` stores only a tile identity (`0` means empty).
- `tile_type[tile_id]` stores the tile's type.
- `tile_flags[tile_id]` stores mutable per-tile state.

Metadata arrays are indexed by **tile identity**, never by board position.

## Tile rules implemented

### Normal

Moves one cell into the empty position, using the existing directional input model.

### Frozen

The first attempt to move a locked frozen tile unlocks it without moving it. The next attempt slides it normally. Unlocking does not increment `move_count`; that counter continues to count board slides.

### Magnetic

A magnetic tile can exchange positions with the empty cell anywhere in the same row or column. It may pass over intervening tiles, which remain in place. When a magnetic tile is on the selected directional ray, it takes priority over the adjacent tile.

This exchange is reversible: the opposite direction returns the magnetic tile to its prior location. The simulation also checks ordinary moves before accepting them; it rejects a move if the reverse directional input would be intercepted by a magnetic tile and therefore would not restore the board. The shuffle uses the same reversible-move check. These checks prevent the special tile from creating accidental dead ends.

This is a deliberate refinement of the earlier chain-pull idea. A chain-pull operation is not generally reversible, so using it in a random-walk shuffle could produce boards without a guaranteed route back to the goal.

## Files

Replace these files in your project:

- `sim_types.h`
- `events.h`, `events.c`
- `simulation.h`, `simulation.c`
- `app.c`
- `render.c`

Add this new file:

- `tile_types.h`

`game_types.h` matches the definitions you supplied: `GameMode`, `Direction`, and `GameInput`. You can keep your existing file or use the bundled copy.

`config.h.example` documents the macros required by these files. Keep your existing `config.h`; make sure it defines `BOARD_SIZE`, `TOTAL_TILES`, `MAX_FRAME_TIME`, `TILE_ANIMATION_DURATION`, and `SHUFFLE_MOVE_COUNT` (as well as your existing window/FPS settings).

The existing `animation.h` and `animation.c` can remain unchanged: the magnetic rule moves one tile, so the existing single-tile animation is sufficient. `app.h`, `render.h`, `rng.c`, `rng.h`, `input.c`, `input.h`, `main.c`, `debug.c`, `debug.h`, `log.c`, and `log.h` can also remain unchanged.

## Default special tile identities

`tile_types.h` assigns:

- tile `5` = Frozen
- tile `8` = Magnetic

Change `FROZEN_TILE_VALUE` and `MAGNETIC_TILE_VALUE` there to choose different identities. The values must be distinct, nonzero, and less than `TOTAL_TILES`.

## Build / test

The game still requires your existing raylib build setup. The simulation tests do not require raylib. `tests/stubs/include` contains minimal headers used only to syntax-check the replacement `app.c` and `render.c`; do not add that directory to your actual game build's include path.

From this directory, compile the simulation test with your project's `config.h`, `rng.c`, `events.c`, and these sources. For example:

```sh
cc -std=c99 -Wall -Wextra -Wpedantic -Wconversion -Werror \
  -I. -I/path/to/your/project \
  tests/simulation_test.c simulation.c events.c rng.c \
  -o simulation_test

./simulation_test

# Optional syntax check for the replacement app/render/simulation sources:
./tests/check_replacement_syntax.sh
```

If compiling this extracted bundle by itself, copy your real `config.h`, `rng.h`, and `rng.c` into the include/build path. `config.h.example` is a template, not an automatically included header.

## Integration notes

1. `MoveResult` now has a `kind` member (`MOVE_KIND_UNLOCKED` or `MOVE_KIND_SLID`). `app.c` uses it to distinguish an unlock action from a visual slide.
2. `EVT_TILE_UNLOCKED` is a new event type. Update any external event consumers if they assume the previous enum is exhaustive.
3. Rendering reads `tile_type[value]` and `tile_flags[value]` to choose the tile style.
4. The board representation remains `uint8_t board[TOTAL_TILES]`; moving a tile never moves its metadata arrays.
5. The current animation structure remains single-tile because both Normal/Frozen slides and Magnetic exchanges move exactly one numbered tile.
