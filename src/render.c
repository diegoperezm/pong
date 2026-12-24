#include "render.h"

#include "config.h"
#include "raylib.h"
#include "tile_types.h"

#include <stddef.h>

#define TILE_SIZE 88
#define TILE_GAP 8
#define BOARD_PIXEL_SIZE (BOARD_SIZE * (TILE_SIZE + TILE_GAP) - TILE_GAP)
#define BOARD_OFFSET_X ((SCREEN_WIDTH - BOARD_PIXEL_SIZE) / 2)
#define BOARD_OFFSET_Y ((SCREEN_HEIGHT - BOARD_PIXEL_SIZE) / 2 + 18)

static const Color COLOR_BACKGROUND = { 18, 20, 27, 255 };
static const Color COLOR_PANEL = { 32, 36, 47, 255 };
static const Color COLOR_TEXT = { 235, 238, 244, 255 };
static const Color COLOR_FROZEN = { 94, 190, 238, 255 };
static const Color COLOR_MAGNETIC = { 190, 120, 255, 255 };

static float lerp(float a, float b, float t)
{
    return a + (b - a) * t;
}

static void draw_centered(const char *text, int y, int font_size, Color color)
{
    int width = MeasureText(text, font_size);
    DrawText(text, (SCREEN_WIDTH - width) / 2, y, font_size, color);
}

static void draw_title(void)
{
    draw_centered("15-PUZZLE", 145, 48, COLOR_TEXT);
    draw_centered("DISCRETE LOGIC / SPECIAL TILES", 206, 18, LIGHTGRAY);
    draw_centered("PRESS ENTER OR SPACE", 290, 22, YELLOW);
    draw_centered("Arrow keys or WASD to move", 336, 18, COLOR_TEXT);
    draw_centered("FROZEN: movement blocked     MAGNETIC: remote slide",
                  374, 15, LIGHTGRAY);
}

static Texture2D tile_texture(TileType type, const GameAssets *assets)
{
    switch (type) {
        case TILE_GRASS: return assets->grass;
        case TILE_ROCK:  return assets->rock;
        case TILE_PLAYER:
        default:         return assets->player;
    }
}

static void draw_tile_effects(const Tile *tile, int x, int y)
{
    if ((tile->effects & EFFECT_FROZEN) != 0u) {
        DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, Fade(COLOR_FROZEN, 0.28f));
        DrawRectangleLines(x, y, TILE_SIZE, TILE_SIZE, COLOR_FROZEN);
        DrawText("ICE", x + 5, y + 5, 12, WHITE);
    }

    if ((tile->effects & EFFECT_MAGNETIC) != 0u) {
        DrawRectangleLines(x + 3, y + 3, TILE_SIZE - 6, TILE_SIZE - 6,
                           COLOR_MAGNETIC);
        DrawText("MAG", x + 5, y + TILE_SIZE - 17, 12, COLOR_MAGNETIC);
    }
}

static void draw_tile(const SimulationState *sim, uint8_t value,
                      float row, float col, const GameAssets *assets)
{
    int x = BOARD_OFFSET_X + (int)(col * (float)(TILE_SIZE + TILE_GAP));
    int y = BOARD_OFFSET_Y + (int)(row * (float)(TILE_SIZE + TILE_GAP));
    const Tile *tile = &sim->tiles[value];

    DrawTexture(tile_texture(tile->type, assets), x, y, WHITE);
    draw_tile_effects(tile, x, y);
}

static void draw_board(const AppView *view, const GameAssets *assets)
{
    const SimulationState *sim = view->sim;
    const TileAnimation *animation = view->animation;

    DrawRectangle(BOARD_OFFSET_X - 14, BOARD_OFFSET_Y - 14,
                  BOARD_PIXEL_SIZE + 28, BOARD_PIXEL_SIZE + 28, COLOR_PANEL);
    DrawRectangleLines(BOARD_OFFSET_X - 14, BOARD_OFFSET_Y - 14,
                       BOARD_PIXEL_SIZE + 28, BOARD_PIXEL_SIZE + 28, GRAY);

    for (int i = 0; i < TOTAL_TILES; ++i) {
        int row = i / BOARD_SIZE;
        int col = i % BOARD_SIZE;
        int x = BOARD_OFFSET_X + col * (TILE_SIZE + TILE_GAP);
        int y = BOARD_OFFSET_Y + row * (TILE_SIZE + TILE_GAP);
        DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, Fade(BLACK, 0.35f));
    }

    for (int i = 0; i < TOTAL_TILES; ++i) {
        uint8_t value = sim->board[i];
        if (value == 0u) continue;
        if (animation && animation->active && value == animation->tile_value) continue;
        draw_tile(sim, value, (float)(i / BOARD_SIZE),
                  (float)(i % BOARD_SIZE), assets);
    }

    if (animation && animation->active) {
        float t = animation_progress(animation);
        float from_row = (float)(animation->from_index / BOARD_SIZE);
        float from_col = (float)(animation->from_index % BOARD_SIZE);
        float to_row = (float)(animation->to_index / BOARD_SIZE);
        float to_col = (float)(animation->to_index % BOARD_SIZE);
        draw_tile(sim, animation->tile_value,
                  lerp(from_row, to_row, t), lerp(from_col, to_col, t), assets);
    }

    DrawText(TextFormat("MOVES  %u", sim->move_count), BOARD_OFFSET_X,
             BOARD_OFFSET_Y - 43, 20, COLOR_TEXT);
    DrawText("ARROWS / WASD: MOVE     P / ESC: PAUSE     F3: DEBUG",
             BOARD_OFFSET_X, BOARD_OFFSET_Y + BOARD_PIXEL_SIZE + 29,
             14, LIGHTGRAY);
}

static void draw_pause(void)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.68f));
    draw_centered("PAUSED", SCREEN_HEIGHT / 2 - 16, 34, COLOR_TEXT);
    draw_centered("PRESS P OR ESC TO RESUME", SCREEN_HEIGHT / 2 + 28, 17, YELLOW);
}

static void draw_game_over(const AppView *view)
{
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.72f));
    draw_centered("PUZZLE SOLVED!", SCREEN_HEIGHT / 2 - 54, 38, GREEN);
    draw_centered(TextFormat("TOTAL MOVES: %u", view->sim->move_count),
                  SCREEN_HEIGHT / 2 + 2, 22, COLOR_TEXT);
    draw_centered("PRESS ENTER TO PLAY AGAIN", SCREEN_HEIGHT / 2 + 52, 18, YELLOW);
}

void render_frame(const AppView *view, const GameAssets *assets)
{
    if (!view || !assets) return;
    ClearBackground(COLOR_BACKGROUND);

    switch (view->mode) {
        case GAME_TITLE:
            draw_title();
            break;
        case GAME_PLAYING:
            draw_board(view, assets);
            break;
        case GAME_PAUSED:
            draw_board(view, assets);
            draw_pause();
            break;
        case GAME_OVER:
            draw_board(view, assets);
            draw_game_over(view);
            break;
        default:
            draw_centered("INVALID GAME STATE", SCREEN_HEIGHT / 2, 24, RED);
            break;
    }
}
