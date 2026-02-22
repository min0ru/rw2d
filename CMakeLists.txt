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

set(ROBOTS_COMPILED ${CMAKE_SOURCE_DIR}/robots/compiled)

# Smoke test: rw1_comp with no arguments must not crash
add_test(NAME rw1_comp_no_args COMMAND rw1_comp)
set_tests_properties(rw1_comp_no_args PROPERTIES
    WILL_FAIL FALSE
    PASS_REGULAR_EXPRESSION "Robot Warfare"
)

# Compiler output tests: compile each .rw1 source and compare to reference .rw0.
# Only robots that don't require RW1_STD.RWI can be tested this way.
foreach(robot follower wsimple)
    add_test(NAME compile_${robot}
        COMMAND ${CMAKE_COMMAND}
            -DCOMPILER=$<TARGET_FILE:rw1_comp>
            -DSOURCE=${CMAKE_SOURCE_DIR}/robots/src/${robot}.rw1
            -DREFERENCE=${ROBOTS_COMPILED}/${robot}.rw0
            -DWORKDIR=${CMAKE_BINARY_DIR}
            -P ${CMAKE_SOURCE_DIR}/cmake/test_compile_robot.cmake
    )
    set_tests_properties(compile_${robot} PROPERTIES
        DEPENDS rw1_comp
    )
endforeach()

# Smoke test: headless duel — two pre-compiled robots, 500 ticks, must exit 0
add_test(NAME rw1_arena_headless
    COMMAND rw1_arena
        ${ROBOTS_COMPILED}/nsimple.rw0
        ${ROBOTS_COMPILED}/nsimple.rw0
        -t500
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

# Smoke test: SDL2 arena — offscreen, two pre-compiled robots, 50 ticks, must exit 0
add_test(NAME rw1_arena_sdl_offscreen
    COMMAND rw1_arena_sdl
        ${ROBOTS_COMPILED}/nsimple.rw0
        ${ROBOTS_COMPILED}/nsimple.rw0
        -t50
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
set_tests_properties(rw1_arena_sdl_offscreen PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=offscreen"
)

# Render check: verify the framebuffer has non-black pixels after rw1_draw().
# A fully-black result means tiles were not painted (retained-rendering regression).
add_test(NAME rw1_arena_sdl_render_check
    COMMAND rw1_arena_sdl
        ${ROBOTS_COMPILED}/nsimple.rw0
        ${ROBOTS_COMPILED}/nsimple.rw0
        --check-render
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
set_tests_properties(rw1_arena_sdl_render_check PROPERTIES
    ENVIRONMENT "SDL_VIDEODRIVER=offscreen"
    PASS_REGULAR_EXPRESSION "RENDER CHECK OK"
)
