cmake_minimum_required(VERSION 3.12)
project(15_puzzle_physics C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)


set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/raylib)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(15_puzzle_physics
   src/main.c
   src/animation.c
   src/app.c
   src/debug.c
   src/events.c
   src/input.c
   src/log.c
   src/render.c
   src/render.h
   src/rng.c
   src/simulation.c
)
target_include_directories(
   15_puzzle_physics PRIVATE src third_party
 )
target_link_libraries(15_puzzle_physics PRIVATE raylib)

#  src/app.c src/simulation.c src/render.c src/events.c src/input.c src/input_source.c src/rng.c src/log.c src/debug.c


