#include "app.h"
#include "game_assets.h"
#include "config.h"
#include "debug.h"
#include "input.h"
#include "log.h"
#include "raylib.h"
#include "render.h"

#include <time.h>

int main(void)
{
  App app;
  DebugState debug;
  GameAssets assets = {0};

  InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "15-Puzzle - Discrete Logic");

// NOTE: Textures MUST be loaded after Window initialization (OpenGL context is required)
  assets.player   = LoadTexture("resources/player.png");
  assets.grass    = LoadTexture("resources/grass.png");
  assets.rock     = LoadTexture("resources/rock.png");


  SetExitKey(KEY_NULL);
  SetTargetFPS(TARGET_FPS);

  log_init();
  log_enable(PUZZLE_LOG_GAME);
  log_enable(PUZZLE_LOG_SIMULATION);
  debug_init(&debug);
  app_init(&app, (uint64_t)time(NULL));

  while (!WindowShouldClose() && !app.quit_requested) {
      GameInput input = {0};
      float frame_time = GetFrameTime();
      AppView view;

      input_sample(&input);

      if (input.debug_toggle) debug.enabled = !debug.enabled;

      app_frame(&app, &input, frame_time);
      view = app_view(&app);

      debug_update(&debug, frame_time);

      BeginDrawing();
          render_frame(&view,&assets);
          debug_draw(&debug, &view, &app.events);
      EndDrawing();
  }
  UnloadTexture(assets.player);
  UnloadTexture(assets.grass);
  UnloadTexture(assets.rock);
  app_shutdown(&app);
  CloseWindow();
  return 0;
}
