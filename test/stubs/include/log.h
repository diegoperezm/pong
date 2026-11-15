#ifndef LOG_H
#define LOG_H
#include <stdint.h>
typedef enum { PUZZLE_LOG_GAME = 0, PUZZLE_LOG_SIMULATION, PUZZLE_LOG_RENDER, LOG_COUNT } LogCategory;
void log_init(void);
void log_enable(LogCategory category);
void log_disable(LogCategory category);
int log_is_enabled(LogCategory category);
void log_message(LogCategory category, const char *file, int line, const char *format, ...);
#define LOG_GAME(...)       log_message(PUZZLE_LOG_GAME, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_SIMULATION(...) log_message(PUZZLE_LOG_SIMULATION, __FILE__, __LINE__, __VA_ARGS__)
#define LOG_RENDER(...)     log_message(PUZZLE_LOG_RENDER, __FILE__, __LINE__, __VA_ARGS__)
#endif
