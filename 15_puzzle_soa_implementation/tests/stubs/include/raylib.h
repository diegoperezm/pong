#ifndef RAYLIB_H
#define RAYLIB_H
#include <stdbool.h>
typedef struct Color { unsigned char r, g, b, a; } Color;
#define BLACK ((Color){0, 0, 0, 255})
#define GRAY ((Color){130, 130, 130, 255})
#define LIGHTGRAY ((Color){200, 200, 200, 255})
#define YELLOW ((Color){253, 249, 0, 255})
#define GREEN ((Color){0, 228, 48, 255})
#define RAYWHITE ((Color){245, 245, 245, 255})
#define SKYBLUE ((Color){102, 191, 255, 255})
#define RED ((Color){230, 41, 55, 255})
#define KEY_NULL 0
#define KEY_UP 1
#define KEY_DOWN 2
#define KEY_LEFT 3
#define KEY_RIGHT 4
#define KEY_W 5
#define KEY_S 6
#define KEY_A 7
#define KEY_D 8
#define KEY_ENTER 9
#define KEY_SPACE 10
#define KEY_P 11
#define KEY_ESCAPE 12
#define KEY_F3 13
void DrawRectangle(int x, int y, int width, int height, Color color);
void DrawRectangleLines(int x, int y, int width, int height, Color color);
void DrawText(const char *text, int x, int y, int fontSize, Color color);
int MeasureText(const char *text, int fontSize);
Color Fade(Color color, float alpha);
void ClearBackground(Color color);
const char *TextFormat(const char *text, ...);
void InitWindow(int width, int height, const char *title);
void SetExitKey(int key);
void SetTargetFPS(int fps);
bool WindowShouldClose(void);
float GetFrameTime(void);
bool IsKeyPressed(int key);
void BeginDrawing(void);
void EndDrawing(void);
void CloseWindow(void);
#endif
