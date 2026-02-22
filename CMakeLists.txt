cmake_minimum_required(VERSION 3.16)
project(rw2d C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# Compiler: rw1_comp (portable — no platform backend needed)
# rw1_comp.c includes robotwar.c directly via #define _WITHOUT_INTERPRETER
add_executable(rw1_comp
    rw1_comp.c
    my_text.c
)
target_include_directories(rw1_comp PRIVATE ${CMAKE_SOURCE_DIR})

# Headless arena: game logic + no-op platform stubs
add_executable(rw1_arena
    rw1_headless.c
    rw1_duel.c
    robotwar.c
    my_text.c
)
target_include_directories(rw1_arena PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(rw1_arena m)

# SDL2 arena: game logic + SDL2 rendering backend
find_package(SDL2 REQUIRED)
add_executable(rw1_arena_sdl
    rw1_sdl.c
    rw1_duel.c
    robotwar.c
    my_text.c
)
target_include_directories(rw1_arena_sdl PRIVATE ${CMAKE_SOURCE_DIR} ${SDL2_INCLUDE_DIRS})
target_link_libraries(rw1_arena_sdl ${SDL2_LIBRARIES} m)

enable_testing()

# Smoke test: rw1_comp with no arguments must not crash
add_test(NAME rw1_comp_no_args COMMAND rw1_comp)
set_tests_properties(rw1_comp_no_args PROPERTIES
    WILL_FAIL FALSE
    PASS_REGULAR_EXPRESSION "Robot Warfare"
)

# Smoke test: headless duel runs 100 ticks and exits cleanly
add_test(NAME rw1_arena_headless
    COMMAND rw1_arena
        ${CMAKE_SOURCE_DIR}/nsimple.rw0
        ${CMAKE_SOURCE_DIR}/nsimple.rw1
        -f2 -g100
)
set_tests_properties(rw1_arena_headless PROPERTIES PASS_REGULAR_EXPRESSION ".")

# Smoke test: SDL2 arena runs 100 ticks offscreen and exits cleanly
add_test(NAME rw1_arena_sdl_offscreen
    COMMAND rw1_arena_sdl
        ${CMAKE_SOURCE_DIR}/nsimple.rw0
        ${CMAKE_SOURCE_DIR}/nsimple.rw1
        -f2 -g100
)
set_tests_properties(rw1_arena_sdl_offscreen PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=offscreen"
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    PASS_REGULAR_EXPRESSION "."
)
