#include "app.h"

#include "config.h"
#include "log.h"
#include "rng.h"
#include "simulation.h"
#include "tile_types.h"

#include <stdio.h>
#include <string.h>

static Direction input_direction(const GameInput *input)
{
    if (input->up) return DIR_UP;
    if (input->down) return DIR_DOWN;
    if (input->left) return DIR_LEFT;
    if (input->right) return DIR_RIGHT;
    return DIR_NONE;
}

static void set_status(App *app, const char *message)
{
    if (!app || !message) return;
    (void)snprintf(app->status, sizeof(app->status), "%s", message);
}

static void start_match(App *app)
{
    uint64_t seed = rng_splitmix64(app->base_seed + app->match_counter++);
    event_queue_clear(&app->events);
    animation_reset(&app->animation);
    sim_begin_match(&app->sim, seed, &app->events);
    app->mode = GAME_PLAYING;
    (void)snprintf(app->status, sizeof(app->status), "Puzzle started (seed %016llx)",
                   (unsigned long long)seed);
    LOG_GAME("match started; seed=%016llx", (unsigned long long)seed);
}

void app_init(App *app, uint64_t base_seed)
{
    if (!app) return;
    memset(app, 0, sizeof(*app));
    app->mode = GAME_TITLE;
    app->base_seed = base_seed;
    event_queue_clear(&app->events);
    animation_reset(&app->animation);
    set_status(app, "Press Enter or Space to start");
}

void app_shutdown(App *app)
{
    if (!app) return;
    sim_shutdown(&app->sim);
    animation_reset(&app->animation);
}
/**
 * @brief Updates the application state for one frame.
 *
 * Processes game input, manages game mode transitions, updates tile
 * animations, and forwards valid directional input to the simulation.
 *
 * - Starts a new match from GAME_TITLE or GAME_OVER.
 * - Pauses and resumes the game.
 * - Updates active animations using the clamped frame time.
 * - Prevents new moves while a tile animation is active.
 * - Transitions to GAME_OVER when the puzzle is solved.
 * - Processes directional moves through the simulation.
 * - Handles frozen tile unlocking and starts animations for successful slides.
 *
 * @param app        Pointer to the application state.
 * @param input      Pointer to the input state for the current frame.
 * @param frame_time Elapsed frame time in seconds.
 *
 * @return void
 *
 * @note Does nothing if app or input is NULL.
 */
void app_frame(App *app, const GameInput *input, float frame_time)
{
    if (input->quit) {
      app->quit_requested = true;
      return;
    }

    Direction direction;
    MoveResult move = {0};

    if (!app || !input) return;

    if ((app->mode == GAME_TITLE || app->mode == GAME_OVER) && input->start) {
        start_match(app);
        return;
    }

    if (app->mode == GAME_PLAYING && input->pause) {
        app->mode = GAME_PAUSED;
        set_status(app, "Paused");
        return;
    }

    if (app->mode == GAME_PAUSED) {
        if (input->pause) {
            app->mode = GAME_PLAYING;
            set_status(app, "Resumed");
        }
        return;
    }

    if (app->mode != GAME_PLAYING) return;

    if (frame_time < 0.0f) frame_time = 0.0f;
    if (frame_time > MAX_FRAME_TIME) frame_time = MAX_FRAME_TIME;
    animation_update(&app->animation, frame_time);

    /* Simulation moves immediately; the app serializes visual transitions. */
    if (app->animation.active) return;

    if (app->sim.match_over) {
        app->mode = GAME_OVER;
        set_status(app, "Puzzle solved");
        LOG_GAME("match completed in %u moves", app->sim.move_count);
        return;
    }

    direction = input_direction(input);
    if (direction == DIR_NONE) return;

    if (!sim_move(&app->sim, direction, &move, &app->events)) {
        return;
    }

    if (move.kind == MOVE_KIND_UNLOCKED) {
        (void)snprintf(app->status, sizeof(app->status),
                       "Tile %u thawed; move it again", (unsigned)move.tile_value);
        LOG_SIMULATION("tile=%u type=%s unlocked",
                       (unsigned)move.tile_value,
                       tile_type_name(app->sim.tile_type[move.tile_value]));
        return;
    }

    if (move.kind == MOVE_KIND_SLID) {
        animation_start(&app->animation, &move, TILE_ANIMATION_DURATION);
        (void)snprintf(app->status, sizeof(app->status), "Moved tile %u",
                       (unsigned)move.tile_value);
        LOG_SIMULATION("tile=%u type=%s from=%u to=%u moves=%u",
                       (unsigned)move.tile_value,
                       tile_type_name(app->sim.tile_type[move.tile_value]),
                       (unsigned)move.from_index,
                       (unsigned)move.to_index,
                       app->sim.move_count);
    }
}

AppView app_view(const App *app)
{
    AppView view = {0};
    if (!app) return view;

    view.mode      = app->mode;
    view.sim       = &app->sim;
    view.animation = &app->animation;
    view.status    = app->status;
    return view;
}
