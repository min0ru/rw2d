# Copilot Instructions for rw2d

## Project Overview

Robot Warfare 2D is a C-based 2D robot battle simulation game, originally written for Windows with Borland C++. Programmable robots fight on a tile-based arena; a separate CLI tool (`rw1_comp`) compiles robot programs (`.rw1` source → `.rw0` bytecode).

The project has been ported to Linux/SDL2 and can be cross-compiled for Windows with MinGW-w64.

## Build Commands

Install dependencies (Debian/Ubuntu):
```sh
sudo apt install build-essential cmake clang clang-format clang-tidy libsdl2-dev
```

Build (Linux):
```sh
make          # cmake -B build && cmake --build build
make test     # ctest --test-dir build --output-on-failure
make lint     # clang-tidy on new/porting files only
make format   # clang-format on new/porting files only
```

Cross-compile for Windows (requires `sudo apt install mingw-w64`):
```sh
make cross      # produces build-windows/*.exe
make test-wine  # smoke-test Windows binaries under wine64
```

Run a single test by name:
```sh
ctest --test-dir build -R compile_wsimple --output-on-failure
```

Compile a single robot program:
```sh
./build/rw1_comp robots/src/wsimple.rw1
```

## Produced Binaries

| Binary | Description |
|---|---|
| `build/rw1_comp` | Robot compiler (`.rw1` → `.rw0`) |
| `build/rw1_arena_headless` | Headless arena — console only, no window |
| `build/rw1_arena_sdl` | SDL2 windowed arena (Linux) |
| `build-windows/rw1_comp.exe` | Robot compiler (Windows) |
| `build-windows/rw1_arena_headless.exe` | Headless arena (Windows) |
| `build-windows/rw1_arena_win.exe` | Win32/GDI windowed arena (Windows) |

## Architecture

### Core (fully portable — do not modify unless the task explicitly requires it)
| File | Role |
|---|---|
| `robotwar.c/.h` | Robot virtual machine / interpreter (~3350 lines) |
| `rw1_duel.c/.h` | Arena, game-tick logic, duel management (~2385 lines) |
| `my_text.c/.h` | Generic linked-list text/line data structure |
| `rw1_comp.c` | Standalone robot compiler — `#include`s `robotwar.c` with `#define _WITHOUT_INTERPRETER` |

### Platform backends
| File | Role |
|---|---|
| `rw1_headless.c` | No-op stubs + `main()` for headless/testing use |
| `rw1_sdl.c` | SDL2 rendering backend (Linux) |
| `rw1_win.c/.h` | Win32/GDI frontend (cross-compiled for Windows with MinGW) |
| `rw1_win.rc` / `cmake/rw1_win_cross.rc` | Windows resources (original / windres-compatible) |

### Platform interface (the seam)
`rw1_win.h` declares the only 6 functions backends must implement:
```c
int WriteShell(char *str);
int WriteShellInt(int i);
int WriteFatal(char *str);
int WritePixel(int x, int y, long c);
int WriteSprite(char *image);
int WriteTile(int x, int y, int t, int s);
```

### Robot files
- `robots/src/` — `.rw1` source files (160+ robots)
- `robots/compiled/` — `.rw0` reference binaries (72 compilable robots, used in CTest)

## Key Conventions

See [`GUIDELINES.md`](../GUIDELINES.md) for code style rules. Summary:
- Apply style/lint **only to new or modified files** — never reformat legacy code.
- `snake_case` functions/variables, `UPPER_SNAKE_CASE` macros/constants.
- Every error return checked or explicitly ignored with a comment.
- `clang-format` before committing; zero `clang-tidy` warnings on new/modified files.
- `rw1_win.c/h` are legacy Windows-only — never add to `PORTING_FILES` or lint targets.

## AI Tasks

Task plans, execution logs, and the agent protocol live in `ai/`:

- [`ai/README.md`](../ai/README.md) — task index and how the numbering system works
- [`ai/PROTOCOL.md`](../ai/PROTOCOL.md) — step-by-step agent execution protocol
- [`ai/tasks/01-cross-platform.md`](../ai/tasks/01-cross-platform.md) — porting task (complete)

**To start a new task:** read `ai/README.md`, create `ai/tasks/NN-name.md`, follow `ai/PROTOCOL.md`.

## Critical Gotchas

- `rw1_draw()` **must** be called before `rw1_step()` — `RobotSetMap()` lives inside `rw1_draw()`. Skipping it leaves `r[k]->map = NULL` → segfault in `RobotStep()`.
- `rw1_init()` returns **1 on success**, 0 on failure (inverted from convention).
- SDL2 renderer is NOT retained — use a `SDL_TEXTUREACCESS_TARGET` framebuffer.
- `WriteConsole` under wine always spawns wineconsole. Use `printf`/`fputs` instead.
- `windres` on Linux is case-sensitive; use `cmake/rw1_win_cross.rc` (not `rw1_win.rc`) for cross-compilation.


## Project Overview

Robot Warfare 2D is a C-based 2D robot battle simulation game, originally written for Windows with Borland C++. It is being ported to Linux/SDL2. Programmable robots fight on a tile-based arena; a separate CLI tool (`rw1_comp`) compiles robot programs (`.rw1` source → `.rw0` bytecode).

## Build Commands

**Original (Windows/Borland — do not use on Linux):**
```
make
```

**Target (Linux — in-progress porting, see PORTING.md):**
```sh
sudo apt install build-essential cmake clang clang-format clang-tidy libsdl2-dev
cmake -B build && cmake --build build
```

**Run all tests:**
```sh
ctest --test-dir build --output-on-failure
```

**Compile a single robot program:**
```sh
./rw1_comp robot.rw1
```

**Format and lint (new/modified files only):**
```sh
clang-format -i <file.c>
clang-tidy <file.c> -- -I.
```

## Architecture

The codebase has a clean two-layer design:

### Core (fully portable, no changes needed during port)
| File | Role |
|---|---|
| `robotwar.c/.h` | Robot virtual machine / interpreter (~3350 lines) |
| `rw1_duel.c/.h` | Arena, game-tick logic, duel management (~2385 lines) |
| `my_text.c/.h` | Generic linked-list text/line data structure (used by compiler and VM) |
| `rw1_comp.c` | Standalone robot compiler binary — `#include`s `robotwar.c` directly with `#define _WITHOUT_INTERPRETER` |

### Platform backend (Windows-only, being replaced)
| File | Role |
|---|---|
| `rw1_win.c/.h` | Win32 GUI frontend: window, GDI rendering, game loop |
| `rw1_win.rc` | Windows resource file embedding BMP tiles |

### Platform interface (the seam)
`rw1_win.h` defines the **only** interface between game logic and the platform:
```c
int WriteShell(char *str);
int WriteShellInt(int i);
int WriteFatal(char *str);
int WritePixel(int x, int y, long c);
int WriteSprite(char *image);
int WriteTile(int x, int y, int t, int s);
```
To port: implement these six functions in a new file (`rw1_sdl.c` or `rw1_headless.c`). Do not modify the core files.

### Robot struct (`Robot` in `robotwar.h`)
The central data structure. Key fields: `X,Y,D` (position/direction), `E` (energy), `regs[16]` (registers), `code`/`var` (bytecode and variables), `map` (shared arena map), `rar`/`nrar` (array of all robots for inter-robot interaction). Map access uses the `MAP`, `MAPLO`, `MAPHI` macros with `DDX`/`DDY` global dimensions.

### Tile constants (`rw1_win.h`)
`TILE_PILE1`–`TILE_PILE5`, `TILE_EMPTY`, `TILE_STONE1`–`TILE_STONE5`, `TILE_REACTOR`, `TILE_HOLE`, `TILE_FIRE`, `TILE_BALL`. Tile BMP assets live in `resources/`.

## Key Conventions (GUIDELINES.md)

- Apply style rules and tooling **only to new/modified porting code** (files introduced or changed during the port). Do not reformat or lint legacy source files (`robotwar.c`, `rw1_duel.c`, `my_text.c`, `rw1_win.c`, etc.).
- `snake_case` for functions and variables; `UPPER_SNAKE_CASE` for macros and constants.
- Functions aim for under 40 lines; no magic numbers — use `#define`.
- Every error return value must be checked or explicitly ignored with a comment.
- No commented-out code in commits.
- Run `clang-format` before committing; fix all `clang-tidy` warnings on new/modified files (suppress only with an explanatory comment).

## Porting Workflow (PORTING.md)

The port follows a strict sequential step process on named branches:
```
master → port/cross-platform → port/cmake-build-system → port/headless-backend → port/sdl2-backend → port/cleanup
```
- One step = one branch = one logical unit of work.
- New source files introduced per step must be added to `PORTING_FILES` in the `makefile`.
- `rw1_win.c/h` are Windows-only — never add to `PORTING_FILES` or lint targets.
- Verify in this order before committing: `make format` → `make build` → `make test` → `make lint`
- All four must pass with zero errors/warnings on `PORTING_FILES`.
- Do **not** merge into `master` — leave for human review.
- Commit messages: `feat(step-N): <short description>`. Aim for one commit per step.
- When writing a `makefile`, use Python to write the file (heredocs strip tabs silently).
- See `PORTING.md` for full step goals, scope, and completion criteria.

## Robot Program Files
- `.rw1` — robot source code (human-readable, compiled by `rw1_comp`)
- `.rw0` — compiled robot bytecode (loaded by the arena at runtime)
- Sample robots: `robots/src/` (`.rw1` sources), `robots/compiled/` (`.rw0` bytecode). `nsimple`, `wsimple`, `follower`, `mouse` sources; `nsimple`, `wsimple`, `follower`, `killer` compiled.
