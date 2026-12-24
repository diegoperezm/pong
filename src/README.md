# 15-puzzle: type dispatch and temporary tile effects

## Data model

- `board[cell]` stores a tile identity (`0` is the empty cell).
- `tiles[tile_id]` stores the tile's permanent base type and temporary effects.
- Tile metadata is indexed by tile identity, never by board position.

## Base types and dispatch

`TileType` currently defines `PLAYER`, `GRASS`, and `ROCK`. `tile_behaviors.c`
contains a static behavior table indexed by `TileType`. Each entry supplies
movement and remote-source callbacks. The three types currently share the same
sliding rules; their callbacks are separate so their behavior can be changed
independently later.

The initial setup preserves the previous visual assignment: tile 5 uses the
grass texture and tile 8 uses the rock texture. These are base-type assignments
only; neither tile ID is reserved for an effect.

## Temporary effects

Effects are independent of base type:

- `EFFECT_FROZEN`: prevents the tile from moving while active.
- `EFFECT_MAGNETIC`: allows the tile to exchange positions with the empty cell
  anywhere along the same row or column. Intervening tiles remain in place.
- When both are active, frozen takes precedence until it expires.

Apply an effect from the game rule that grants it:

```c
sim_apply_effect(&app.sim, tile_value, EFFECT_FROZEN, 2.5f);
sim_apply_effect(&app.sim, tile_value, EFFECT_MAGNETIC, 4.0f);
```

Callers can combine both bits in one call; each timer receives the supplied
duration. `app_frame()` updates the timers while the match is playing. Pausing
the game also pauses effect timers. When a timer reaches zero, its effect bit is
cleared automatically.

No keyboard binding or automatic effect trigger is included: the existing
project has no power-up or collision event that determines when an effect
should be granted. Call `sim_apply_effect()` from that game rule when it exists.

## Reversibility

A magnetic tile takes priority on its selected directional ray. Before a move
is accepted, the simulation checks that the opposite directional input would
restore the previous board. The shuffle uses the same reversible-move check.
