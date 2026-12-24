cmake_minimum_required(VERSION 3.13)
project(15_puzzle_physics C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)


set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

add_subdirectory(third_party/raylib)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


find_program(CTAGS_EXECUTABLE ctags REQUIRED)

add_custom_target(tags
    COMMAND ${CTAGS_EXECUTABLE}
        -R
        --languages=C
        -f ${CMAKE_SOURCE_DIR}/tags
        ${CMAKE_SOURCE_DIR}
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Generating Ctags index"
)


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
   src/tile_behaviors.c
   src/simulation.c
)
target_include_directories(
   15_puzzle_physics PRIVATE src third_party
 )
target_link_libraries(15_puzzle_physics PRIVATE raylib)


#  src/app.c src/simulation.c src/render.c src/events.c src/input.c src/input_source.c src/rng.c src/log.c src/debug.c

# cmake -S . -B build
# cmake --build build --target tags

# cmake -S . -B build && cmake --build build
#clang -std=c99 -g -O0 -Wall -Wextra \
#  -fsanitize=address,undefined -fno-omit-frame-pointer \
#  -Isrc -Ithird_party -Ithird_party/raylib/src \
#  src/*.c "$(find build -name libraylib.a)" \
#  -framework Cocoa -framework IOKit -framework CoreVideo \
#  -framework CoreAudio -framework AudioToolbox -framework OpenGL \
#  -o 15_puzzle_debug

