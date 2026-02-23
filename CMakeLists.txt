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
add_executable(rw1_arena_headless
    rw1_headless.c
    rw1_duel.c
    robotwar.c
    my_text.c
)
target_include_directories(rw1_arena_headless PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(rw1_arena_headless m)

# Windows GDI arena: original Win32 frontend cross-compiled with MinGW-w64.
# Embeds tile bitmaps via windres and links against GDI32/User32.
# Only built when targeting Windows (e.g. via cmake/toolchain-mingw64.cmake).
if(WIN32)
    add_executable(rw1_arena_win WIN32
        rw1_win.c
        rw1_duel.c
        robotwar.c
        my_text.c
        cmake/rw1_win_cross.rc
    )
    target_include_directories(rw1_arena_win PRIVATE ${CMAKE_SOURCE_DIR})
    target_link_libraries(rw1_arena_win gdi32 user32 m)
    # windres resolves bitmap paths relative to CMAKE_SOURCE_DIR
    set_source_files_properties(cmake/rw1_win_cross.rc PROPERTIES
        COMPILE_FLAGS "--include-dir ${CMAKE_SOURCE_DIR}"
    )
endif()

# SDL2 arena: game logic + SDL2 rendering backend (skipped when cross-compiling
# or when SDL2 is not available — Windows SDL2 dev libs require separate setup)
find_package(SDL2 QUIET)
if(SDL2_FOUND AND NOT CMAKE_CROSSCOMPILING)
    add_executable(rw1_arena_sdl
        rw1_sdl.c
        rw1_duel.c
        robotwar.c
        my_text.c
    )
    target_include_directories(rw1_arena_sdl PRIVATE ${CMAKE_SOURCE_DIR} ${SDL2_INCLUDE_DIRS})
    target_link_libraries(rw1_arena_sdl ${SDL2_LIBRARIES} m)
else()
    message(STATUS "SDL2 not found or cross-compiling — skipping rw1_arena_sdl target")
endif()

enable_testing()

set(ROBOTS_COMPILED ${CMAKE_SOURCE_DIR}/robots/compiled)

# Smoke test: rw1_comp with no arguments must not crash
add_test(NAME rw1_comp_no_args COMMAND rw1_comp)
set_tests_properties(rw1_comp_no_args PROPERTIES
    WILL_FAIL FALSE
    PASS_REGULAR_EXPRESSION "Robot Warfare"
)

# Compiler output tests: compile each .rw1 source and compare to reference .rw0.
# Robots requiring RW1_STD.RWI are included now that the file is in robots/src/.
# Robots with no source (killer) or compiler crashes (pac, myxomop3) are excluded.
foreach(robot
    ammofag1 ammofag2 bersek_1 beta blooder bob btr crystalp
    demon denni denni2 denni3 devil1 drakon3 drtron04
    egor egor2 egor3 eye follower f_spider ghost0a giant2
    harveste ht ht2 htk htkv2 htkv21 igor ik1-001 ironma10
    kenny2 konstant leopard light2 lighting loser mam monst2 most
    mover2 myrobot newbie old_n_03 old_n_05 old_n_06 old_n_07
    proto1 random rbot saratoga slipp05 slug sman2s speeder spider
    srider surkov2 surkov3 t21 t22 ter thinker tormoz_c
    varlong1 virus virus1 wsimple yeobot4 yeoda1 zorch
)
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
    COMMAND rw1_arena_headless
        ${ROBOTS_COMPILED}/nsimple.rw0
        ${ROBOTS_COMPILED}/nsimple.rw0
        -t500
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

# Runtime tests: run each compiled robot vs nsimple for 50 ticks.
# Verifies that every robot binary is valid and the VM handles it without crashing.
foreach(robot
    ammofag1 ammofag2 bersek_1 beta blooder bob btr crystalp
    demon denni denni2 denni3 devil1 drakon3 drtron04
    egor egor2 egor3 eye follower f_spider ghost0a giant2
    harveste ht ht2 htk htkv2 htkv21 igor ik1-001 ironma10
    kenny2 killer konstant leopard light2 lighting loser mam monst2 most
    mover2 myrobot newbie nsimple old_n_03 old_n_05 old_n_06 old_n_07
    proto1 random rbot saratoga slipp05 slug sman2s speeder spider
    srider surkov2 surkov3 t21 t22 ter thinker tormoz_c
    varlong1 virus virus1 wsimple yeobot4 yeoda1 zorch
)
    add_test(NAME run_${robot}
        COMMAND rw1_arena_headless
            ${ROBOTS_COMPILED}/${robot}.rw0
            ${ROBOTS_COMPILED}/nsimple.rw0
            -t50
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    )
endforeach()

# Multi-robot battles: verify the VM handles 3 and 5 robots without crashing.
add_test(NAME run_multi_3robots
    COMMAND rw1_arena_headless
        ${ROBOTS_COMPILED}/killer.rw0
        ${ROBOTS_COMPILED}/egor.rw0
        ${ROBOTS_COMPILED}/nsimple.rw0
        -t200
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(NAME run_multi_5robots
    COMMAND rw1_arena_headless
        ${ROBOTS_COMPILED}/killer.rw0
        ${ROBOTS_COMPILED}/egor.rw0
        ${ROBOTS_COMPILED}/beta.rw0
        ${ROBOTS_COMPILED}/nsimple.rw0
        ${ROBOTS_COMPILED}/follower.rw0
        -t200
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

# Smoke test: SDL2 arena — offscreen, two pre-compiled robots, 50 ticks, must exit 0
if(TARGET rw1_arena_sdl)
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
endif()
