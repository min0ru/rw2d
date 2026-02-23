# Task 01 — Cross-Platform Linux Port

**Status:** ✅ Complete

**Integration branch:** `port/cross-platform`

---

## Goal

Port Robot Warfare 2D from Windows/Borland to Linux. Replace the Win32/GDI frontend
with an SDL2 backend, establish a modern CMake build system, add code quality tooling,
and enable cross-compilation back to Windows with MinGW-w64.

---

## Target Platform

**Ubuntu 24.04 LTS (x86-64)**

```sh
sudo apt install build-essential cmake clang clang-format clang-tidy libsdl2-dev
```

---

## Project Analysis

### Source Files

| File | Lines | Role | Portability |
|---|---|---|---|
| `robotwar.c/.h` | ~3350 | Robot virtual machine / interpreter | ✅ Pure C, portable |
| `rw1_duel.c/.h` | ~2385 | Arena / duel / game-tick logic | ✅ Pure C, portable |
| `my_text.c/.h` | ~708 | Generic linked-list text data structure | ✅ Pure C, portable |
| `rw1_comp.c` | ~44 | Stand-alone robot compiler binary | ✅ Pure C, portable |
| `rw1_win.c/.h` | ~771 | Win32 GUI frontend (window, GDI rendering) | ❌ Windows-only |
| `rw1_win.rc` | — | Windows resource file (embeds BMP tiles) | ❌ Windows-only |

### Platform Interface (the seam)

`rw1_win.h` defines the only interface between game logic and the platform:

```c
int WriteShell(char *str);
int WriteShellInt(int i);
int WriteFatal(char *str);
int WritePixel(int x, int y, long c);
int WriteSprite(char *image);
int WriteTile(int x, int y, int t, int s);
```

Only `rw1_win.c` needs to be replaced; all other files stay unchanged.

### Key Pitfalls (lessons learned)

- `rw1_draw()` **must** be called before `rw1_step()` — `RobotSetMap()` lives inside
  `rw1_draw()`; skipping it leaves `r[k]->map = NULL` and segfaults in `RobotStep()`.
- `rw1_init()` returns **1 on success**, 0 on failure (non-standard — easy to invert).
- SDL2 renderer is NOT retained: `SDL_RenderClear()` wipes the canvas each frame.
  Fix: use a `SDL_TEXTUREACCESS_TARGET` framebuffer as persistent canvas.
- `PASS_REGULAR_EXPRESSION "."` in CTest matches any output including errors —
  tests falsely pass even when `rw1_init` fails. Use exit code checks instead.
- `WriteConsole` under wine always routes through wineconsole regardless of how the
  handle was acquired. Use `printf`/`fputs` for terminal-visible output.
- MinGW cross-compile: `windres` on Linux is case-sensitive. The original `rw1_win.rc`
  uses uppercase Windows-style paths; use `cmake/rw1_win_cross.rc` with lowercase paths.

---

## Steps

### Step 1 — CMake Build System & Tooling

**Branch:** `port/cmake-build-system`

**Goal:** Replace the Borland makefile with a modern CMake build that compiles the
portable parts of the project on Linux. Set up code formatting (clang-format),
static analysis (clang-tidy), and a minimal smoke test via CTest.

**Scope:**
- Write `CMakeLists.txt` building only the portable sources for now:
  `robotwar.c`, `rw1_duel.c`, `my_text.c`, `rw1_comp.c` → produces `rw1_comp` binary
- Add `.clang-format` (BasedOnStyle: LLVM) and `.clang-tidy` config files
- Add one CTest smoke test: run `rw1_comp` with no arguments, assert it exits
  without crashing (any exit code is fine — just no crash/signal)
- Add `build/` to `.gitignore`

**Completion Criteria:**
- `cmake -B build && cmake --build build` succeeds with zero errors on Ubuntu 24.04
- `ctest --test-dir build --output-on-failure` passes
- `.clang-format` and `.clang-tidy` files exist and are valid

**Execution Log:**
- Added `CMakeLists.txt` building `rw1_comp` from portable sources (`rw1_comp.c`, `my_text.c`)
- Added `.clang-format` (BasedOnStyle: LLVM, IndentWidth: 4, ColumnLimit: 100)
- Added `.clang-tidy` (clang-diagnostic-* and clang-analyzer-* checks)
- Added CTest smoke test: `rw1_comp` with no arguments exits cleanly and prints expected banner
- Added `build/` to `.gitignore`
- Replaced Borland `makefile` with CMake-based Linux wrapper (`build`, `test`, `lint`, `format`, `clean` targets)
- `lint`/`format` targets cover only new porting files; legacy code is left untouched per GUIDELINES
- Added "Building on Linux" section to `README.md`

---

### Step 2 — Headless / Stub Platform Backend

**Branch:** `port/headless-backend`

**Goal:** Introduce a proper platform abstraction so the game logic compiles and
runs on Linux in a fully headless mode (no window, no rendering).

**Scope:**
- Create `rw1_headless.c` implementing every function from `rw1_win.h` as a no-op stub
- Extend `CMakeLists.txt` to build `rw1_arena_headless`
- Fix the `<direct.h>` portability issue (guard with `#ifdef _WIN32`)

**Completion Criteria:**
- `cmake -B build && cmake --build build` produces both `rw1_comp` and `rw1_arena_headless`
- Headless duel smoke test passes (exits 0, no crash)
- No `direct.h`-related errors or warnings on Linux

**Execution Log:**
- Created `rw1_headless.c`: implements all six `rw1_win.h` functions as no-op stubs
- Added `-t<N>` max-ticks flag (processed before `rw1_init` so legacy code never sees it)
- Fixed `rw1_duel.c` Linux portability: `stricmp` shim, format strings, NULL guard for `strrchr()`
- Fixed `rw1_win.c`: guarded `#include <direct.h>` with `#ifdef _WIN32`
- **Key pitfall**: `rw1_draw()` must precede `rw1_step()` — see pitfalls section above
- Added `setbuf(stdout, NULL)` so output is visible immediately under wine and pipes

---

### Step 3 — SDL2 Rendering Backend

**Branch:** `port/sdl2-backend`

**Goal:** Implement a functional SDL2 backend (`rw1_sdl.c`) that replaces `rw1_win.c`.
The game should open a window, render the arena using tile bitmaps, and handle quit events.

**Scope:**
- Write `rw1_sdl.c` implementing all functions from `rw1_win.h` using SDL2
- Add `rw1_arena_sdl` CMake target
- Add offscreen smoke test and render-check test via CTest

**Completion Criteria:**
- `cmake -B build && cmake --build build` produces `rw1_arena_sdl` on Ubuntu
- Application window opens, arena tiles are visible when run normally
- Window close exits cleanly (exit code 0)
- Offscreen smoke test passes; render check confirms non-black framebuffer

**Execution Log:**
- Created `rw1_sdl.c`: SDL2 backend, persistent `g_framebuffer` (retained rendering model)
- `WriteTile`/`WritePixel` draw into the framebuffer texture; game loop blits it each frame
- `WriteSprite`: 8×8 palette-index image (3-bit palette, bit2=R bit1=G bit0=B)
- Resources loaded relative to cwd (`"resources"`); do not derive from `argv[0]`
- SDL initialised after `rw1_init()` so DDX/DDY are known for window sizing
- Added `--check-render` flag: reads framebuffer pixels and fails if all-black

---

### Step 4 — Cleanup & Documentation

**Branch:** `port/cleanup`

**Goal:** Final polish pass. Ensure the project is clean, documented, and ready for contributors.

**Scope:**
- Apply clang-format and fix clang-tidy warnings on new/modified files
- Update `README.md` with "Building on Linux" section
- Add GitHub Actions workflow (`.github/workflows/build.yml`)

**Completion Criteria:**
- `clang-tidy` reports zero issues on new/modified files
- `README.md` has a working "Building on Linux" section
- GitHub Actions workflow is present and syntactically valid

**Execution Log:**
- Added `libsdl2-dev` to the `README.md` install command
- Created `.github/workflows/build.yml`: Ubuntu 24.04 CI (build, test, lint, format check)
- Lint and format already clean from previous steps

---

### Step 5 — MinGW Windows Cross-Compilation

**Branch:** `port/mingw-cross-compile`

**Goal:** Enable cross-compiling for 64-bit Windows from Linux using MinGW-w64.
Also add the original Win32/GDI frontend as a cross-compile target and clean up
legacy Windows batch files.

**Scope:**
- Create `cmake/toolchain-mingw64.cmake` for `x86_64-w64-mingw32`
- Make SDL2 a soft dependency (skipped when cross-compiling)
- Add `rw1_arena_win` CMake target: `rw1_win.c` + `cmake/rw1_win_cross.rc` (windres-compatible resource file)
- Add `make cross` / `make test-wine` Makefile targets
- Remove legacy files: `clean.bat`, `make.bat`, `run.bat`, `run1.run`

**Completion Criteria:**
- `make cross` produces `rw1_comp.exe`, `rw1_arena_headless.exe`, `rw1_arena_win.exe` as PE32+ binaries
- `make build` (Linux native) still succeeds; all tests pass
- `make test-wine` launches Windows binaries under wine64 without a separate console window

**Execution Log:**
- Created `cmake/toolchain-mingw64.cmake`; `cmake/rw1_win_cross.rc` with lowercase paths for windres
- `rw1_arena_win WIN32` target links `gdi32 user32`; `windres` compiles embedded bitmaps
- Made SDL2 `QUIET` + conditional; SDL2 tests wrapped in `if(TARGET rw1_arena_sdl)`
- Added `make cross`, `make clean-cross`, `make test-wine` (uses `WINE64=/usr/lib/wine/wine64`)
- Removed `clean.bat`, `make.bat`, `run.bat`, `run1.run`; added `build-windows/`, `.idea/` to `.gitignore`
- **Wine pitfall**: `WriteConsole` always spawns wineconsole regardless of `AttachConsole`.
  Fixed by replacing `WriteConsole`/`AllocConsole` with `printf`/`fputs` in `rw1_win.c`
- Renamed `rw1_arena` → `rw1_arena_headless` for clarity

---

## Branch Map

```
master  (original Windows code — do not touch)
  └── port/cross-platform  (integration branch)
        ├── port/cmake-build-system    ──squash──▶ port/cross-platform  (Step 1)
        ├── port/headless-backend      ──squash──▶ port/cross-platform  (Step 2)
        ├── port/sdl2-backend          ──squash──▶ port/cross-platform  (Step 3)
        ├── port/cleanup               ──squash──▶ port/cross-platform  (Step 4)
        └── port/mingw-cross-compile   ──squash──▶ port/cross-platform  (Step 5)
```
