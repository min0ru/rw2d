# Robot Warfare 2D — Cross-Platform Porting Plan

---

## AI Agent Execution Protocol

Follow this protocol for every step. Keep it mechanical and sequential.

### 1. Orient
- Read this file top to bottom.
- Identify which step is current (first step whose **Execution Log** is still empty).
- Create the step's branch from `port/cross-platform` (always, not from the previous step):
  ```sh
  git checkout port/cross-platform
  git checkout -b port/<this-step>
  ```

### 2. Plan
- Re-read the step's **Goal**, **Scope**, and **Completion Criteria**.
- If scope is non-trivial, write a short sub-task list directly into the step's
  **Execution Log** section before touching any code.
- Keep sub-tasks small and concrete (one action each).
- Identify every new file this step will add and list them — they will become `PORTING_FILES`.

### 3. Implement
- Work through sub-tasks one at a time.
- Prefer the smallest change that satisfies the criteria — do not over-engineer.
- After each meaningful change: build and run tests to catch regressions early.
- **Do not touch legacy source files** (`robotwar.c`, `rw1_duel.c`, `my_text.c`,
  `rw1_win.c`, `rw1_win.h`) unless the step explicitly requires it.
- When writing a `makefile`, use Python or a dedicated tool to write the file —
  shell heredocs silently strip tabs and cause `missing separator` errors.
- When adding new source files to the step, add them to `PORTING_FILES` in the
  `makefile` so that `make lint` and `make format` cover them automatically.
- `rw1_win.c` and `rw1_win.h` are Windows-only and cannot compile on Linux;
  never add them to `PORTING_FILES` or `LINT_FILES`.

### 4. Verify
Run all of these in order and fix any failure before proceeding:

```sh
make format   # format new porting files (PORTING_FILES must be set if any exist)
make build    # must succeed with zero errors
make test     # all tests must pass
make lint     # must produce zero warnings on PORTING_FILES
```

- **Manually launch each produced binary** with representative arguments and verify the
  exit code is 0. CTest alone is not sufficient — a binary can segfault after "passing"
  a CTest if the test's assertions are too weak:
  ```sh
  ./build/rw1_arena_headless robots/compiled/nsimple.rw0 robots/compiled/nsimple.rw0 -t50        # must exit 0
  env SDL_VIDEODRIVER=offscreen ./build/rw1_arena_sdl robots/compiled/nsimple.rw0 robots/compiled/nsimple.rw0 -t50  # must exit 0
  ```
- Check every **Completion Criteria** bullet explicitly — do not guess.
- If a criterion is not met, fix it before moving on.

### 5. Log, Merge & Branch
- Fill in the step's **Execution Log** with 3–8 bullet points:
  what was done, what problems were hit, what was decided.
- Commit any remaining changes on the step branch:
  ```
  feat(step-N): <short description>

  Co-authored-by: Copilot <223556219+Copilot@users.noreply.github.com>
  ```
- Squash-merge the step branch into `port/cross-platform` (the integration branch):
  ```sh
  git checkout port/cross-platform
  git merge --squash port/<this-step>
  git commit -m "feat(step-N): <short description>

  Co-authored-by: Copilot <223556219+Copilot@users.noreply.github.com>"
  ```
- Create the next step's branch from the updated `port/cross-platform`:
  ```sh
  git checkout -b port/<next-step>
  ```
- Do **not** merge `port/cross-platform` into `master` — leave that for human review.

### Rules
- One step = one branch = one logical unit of work.
- Every step branch forks from `port/cross-platform` and squash-merges back into it.
- Stop and ask if something is unclear or has a project-wide impact.
- Do not start the next step until all criteria for the current one pass.

---

> See also: [GUIDELINES.md](GUIDELINES.md) — code style and quality rules.

---

## Target Platform

**Ubuntu 24.04 LTS (x86-64)**

```sh
sudo apt install build-essential cmake clang clang-format clang-tidy libsdl2-dev
```

---

## Project Analysis

### Overview

Robot Warfare 2D is a C-based 2D robot battle simulation game originally written
for Windows using the Borland C++ compiler (BCC32 / ILINK32). The game simulates
programmable robots fighting on a tile-based arena. A separate command-line tool
(`rw1_comp`) compiles robot programs from source files.

### Source Files

| File | Lines | Role | Portability |
|---|---|---|---|
| `robotwar.c/.h` | ~3350 | Robot virtual machine / interpreter | ✅ Pure C, portable |
| `rw1_duel.c/.h` | ~2385 | Arena / duel / game-tick logic | ✅ Pure C, portable |
| `my_text.c/.h` | ~708 | Generic linked-list text data structure | ✅ Pure C, portable |
| `rw1_comp.c` | ~44 | Stand-alone robot compiler binary | ✅ Pure C, portable |
| `rw1_win.c/.h` | ~771 | Win32 GUI frontend (window, GDI rendering) | ❌ Windows-only |
| `rw1_win.rc` | — | Windows resource file (embeds BMP tiles) | ❌ Windows-only |
| `makefile` | — | Build script | ❌ Borland `make` / BCC32 |

### Windows-Specific Dependencies

All platform-specific code is concentrated in a single file, `rw1_win.c`:

- `<windows.h>` — Win32 API types and functions
- `<direct.h>` — `_getcwd`, `_chdir` (POSIX equivalents exist)
- `HWND`, `HDC`, `HBITMAP` — window and GDI handles
- `BitBlt`, `StretchBlt` — GDI bitmap blitting
- `SetTimer` / `WM_TIMER` — Windows timer for game loop
- `WinMain`, `WindowFunc` (WNDPROC) — Windows entry point and message loop
- `rw1_win.rc` — Windows resource compiler embeds `.bmp` tile assets

### Interface Between GUI and Game Logic

`rw1_win.h` already defines a clean, narrow interface that game logic calls into:

```c
int WriteShell(char *str);      // print text to a debug console
int WriteShellInt(int i);
int WriteFatal(char *str);      // fatal error display
int WritePixel(int x, int y, long c);   // draw one pixel
int WriteSprite(char *image);           // blit a robot sprite
int WriteTile(int x, int y, int t, int s); // blit a tile
```

This means only `rw1_win.c` needs to be replaced; all other files stay unchanged.

### Asset Resources

Tile bitmaps exist on disk as plain `.bmp` files in `resources/` (they were also
embedded via `rw1_win.rc`). On Linux these can be loaded directly from the
filesystem — no resource compiler needed.

---

## Porting Strategy

Replace `rw1_win.c` with an SDL2 backend (`rw1_sdl.c`) that implements the same
`rw1_win.h` interface. SDL2 is widely available on Ubuntu (`libsdl2-dev`), provides
cross-platform window management, BMP loading, and a 2D renderer.

Replace the Borland makefile with CMake. Add clang-format and clang-tidy for code
quality, and CTest smoke tests.

**No changes** are needed in `robotwar.c`, `rw1_duel.c`, `my_text.c`, or `rw1_comp.c`.

---

## Steps

---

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
- `.clang-format` and `.clang-tidy` files exist and are valid (tools parse them without error)

**Execution Log:**
- Added `CMakeLists.txt` building `rw1_comp` from portable sources (`rw1_comp.c`, `my_text.c`)
- Added `.clang-format` (BasedOnStyle: LLVM, IndentWidth: 4, ColumnLimit: 100)
- Added `.clang-tidy` (clang-diagnostic-* and clang-analyzer-* checks)
- Added CTest smoke test: `rw1_comp` with no arguments exits cleanly and prints expected banner
- Added `build/` to `.gitignore`
- Replaced Borland `makefile` with CMake-based Linux wrapper (`build`, `test`, `lint`, `format`, `clean` targets)
- `lint`/`format` targets cover only new porting files; legacy code is left untouched per GUIDELINES
- Added "Building on Linux" section to `README.md`
- All completion criteria verified: build succeeds, test passes, clang-format and clang-tidy configs are valid

---

### Step 2 — Headless / Stub Platform Backend

**Branch:** `port/headless-backend`

**Goal:** Introduce a proper platform abstraction so the game logic compiles and
runs on Linux in a fully headless mode (no window, no rendering). This validates
that all portable code works correctly on the target platform before any SDL2 work.

**Scope:**
- Create `rw1_headless.c` implementing every function from `rw1_win.h` as a no-op
  stub (`WritePixel` → nothing, `WriteTile` → nothing, `WriteShell` → `printf`, etc.)
  and a plain `main()` entry point that calls into the duel logic
- Extend `CMakeLists.txt` to build the arena binary (`rw1_arena`) using
  `rw1_headless.c` as the platform backend
- Fix the `<direct.h>` portability issue in any file that includes it
  (guard with `#ifdef _WIN32`, use `<unistd.h>` on Linux)
- Add a CTest smoke test: run `rw1_arena nsimple.rw0 nsimple.rw1 -f2 -g100`
  (100 ticks, no rendering) and assert it exits cleanly (exit code 0)

**Completion Criteria:**
- `cmake -B build && cmake --build build` produces both `rw1_comp` and `rw1_arena`
- Headless duel smoke test passes (exits 0, no crash)
- No `direct.h`-related errors or warnings on Linux

**Execution Log:**
- Created `rw1_headless.c`: implements all six `rw1_win.h` functions as no-op stubs; `main()` calls `rw1_init()` then loops on `rw1_step()` until `EndFight`
- Extended `CMakeLists.txt`: added `rw1_arena` target (headless backend + duel + VM + text libs); linked `-lm`
- Fixed `rw1_duel.c` Linux portability issues: added `<time.h>`, `<inttypes.h>`, POSIX `strcasecmp` shim for `stricmp`, `<unistd.h>` for `unlink`; fixed format strings (`void*` via `PRIxPTR`, `long` color fields cast to `unsigned int`); enlarged `exits()` buffer and switched to `snprintf`; added NULL check for `strrchr()` result before `stricmp`
- Fixed `rw1_win.c`: guarded `#include <direct.h>` with `#ifdef _WIN32` / `#include <unistd.h>`
- Added `PORTING_FILES = rw1_headless.c` to makefile; lint produces zero warnings
- Added `-t<N>` max-ticks flag to `rw1_headless.c` (processed before `rw1_init` so legacy code never sees it); CTest uses `-t500`
- **Key pitfall**: `rw1_draw()` must be called before `rw1_step()` — `RobotSetMap()` lives inside `rw1_draw()`; skipping it leaves `r[k]->map = NULL` and segfaults in `RobotStep()`
- Added CTest smoke test: `rw1_arena nsimple.rw0 nsimple.rw0 -t500` passes (exit 0)

---

### Step 3 — SDL2 Rendering Backend

**Branch:** `port/sdl2-backend`

**Goal:** Implement a functional SDL2 backend (`rw1_sdl.c`) that replaces `rw1_win.c`.
The game should open a window, render the arena using tile bitmaps loaded from
`resources/`, and handle quit events.

**Scope:**
- Add SDL2 as a required dependency in CMake (`find_package(SDL2 REQUIRED)`)
- Write `rw1_sdl.c` implementing all functions from `rw1_win.h`:
  - Load tile BMP assets from `resources/` at startup using `SDL_LoadBMP`
  - `WriteTile` → `SDL_RenderCopy` with the appropriate texture
  - `WritePixel` → `SDL_RenderDrawPoint`
  - `WriteSprite` → draw the robot's 8×8 pixel image onto the renderer
  - `WriteShell` / `WriteShellInt` → `printf` to stdout
  - `WriteFatal` → `fprintf(stderr, ...)` + `SDL_ShowSimpleMessageBox`
  - Replace `WinMain` / Windows message loop with `SDL_PollEvent` + a fixed-interval
    game tick (e.g. `SDL_Delay`)
- Add `rw1_sdl.c` as an alternative backend target in CMake (`rw1_arena_sdl`)
- Smoke test: `SDL_VIDEODRIVER=offscreen rw1_arena_sdl nsimple.rw0 nsimple.rw1 -f2 -g100`,
  assert exit code 0

**Completion Criteria:**
- `cmake -B build && cmake --build build` produces `rw1_arena_sdl` on Ubuntu
- Application window opens, arena tiles are visible when run normally
- Window close exits cleanly (exit code 0)
- Offscreen smoke test passes

**Execution Log:**
- Created `rw1_sdl.c`: SDL2 backend implementing all six `rw1_win.h` functions plus `main()`
- `WriteTile`: renders pre-loaded BMP tile textures or previously registered sprite textures
- `WritePixel`: draws a single pixel using COLORREF (0x00BBGGRR) → SDL RGB extraction
- `WriteSprite`: builds an SDL_Texture from the 8×8 palette-index image (3-bit palette, bit2=R bit1=G bit0=B)
- Sprite index encoding mirrors Windows version: index = ((-t) & (SPR_BEG-1)) / SPR_STP
- Resources loaded relative to cwd (`"resources"`); do not derive from argv[0] (binary may be in a different directory)
- SDL initialised after `rw1_init()` so DDX/DDY are known for window sizing; falls back to software renderer for offscreen mode
- Added `-t<N>` max-ticks flag (same pattern as headless backend) so CTest can terminate; `-t50` used for SDL test (50 × 36ms ≈ 2s)
- Extended `CMakeLists.txt`: `rw1_arena_sdl` target with `find_package(SDL2 REQUIRED)`; offscreen CTest with `SDL_VIDEODRIVER=offscreen` and `WORKING_DIRECTORY` set to source dir
- **Key pitfall**: `PASS_REGULAR_EXPRESSION "."` in CTest matches any output including error messages — tests falsely passed even when `rw1_init` failed; fixed by relying on exit code (no regex) and verifying binaries launch cleanly with manual runs

---

### Step 4 — Cleanup & Documentation

**Branch:** `port/cleanup`

**Goal:** Final polish pass. Ensure the project is clean, documented, and ready for
contributors on Linux.

**Scope:**
- Fix all clang-tidy warnings introduced in previous steps (new/modified files only)
- Apply clang-format to all new/modified `.c` and `.h` files
- Update `README.md` with a "Building on Linux" section (install command + cmake commands)
- Add a minimal GitHub Actions workflow (`.github/workflows/build.yml`) that
  installs dependencies and runs `cmake --build` + `ctest` on Ubuntu 24.04

**Completion Criteria:**
- `clang-tidy` reports zero issues on new/modified files
- `clang-format --dry-run --Werror` reports no diffs on new/modified files
- `README.md` has a working "Building on Linux" section
- GitHub Actions workflow file is present and syntactically valid (`yamllint`)

**Execution Log:**
- Added `libsdl2-dev` to the `README.md` install command (was missing from the original entry)
- Created `.github/workflows/build.yml`: Ubuntu 24.04 CI that installs deps, builds with CMake, runs CTest, checks lint and format on push/PR to `port/cross-platform` and `port/**` branches
- Lint and format already clean from previous steps; `make lint` and `make format` produce no changes on `rw1_headless.c` and `rw1_sdl.c`
- All 6 CTests pass; YAML validated with Python `yaml.safe_load`

---

### Step 5 — MinGW Windows Cross-Compilation

**Branch:** `port/mingw-cross-compile`

**Goal:** Enable cross-compiling the project for 64-bit Windows from Linux using
the MinGW-w64 toolchain. Produce `rw1_comp.exe` and `rw1_arena.exe` (headless)
without requiring a Windows host. Also clean up legacy Windows batch files that
are no longer needed.

**Scope:**
- Create `cmake/toolchain-mingw64.cmake` — CMake toolchain file for `x86_64-w64-mingw32`
- Make SDL2 a soft dependency in `CMakeLists.txt` (`OPTIONAL` component or conditional
  `find_package`) — SDL2 Windows dev libs are rarely pre-installed; the SDL2 target
  should be silently skipped rather than cause a build error
- Add `make cross` target to `makefile`: configures and builds into `build-windows/`
  using the toolchain file
- Remove legacy Windows-only files: `clean.bat`, `make.bat`, `run.bat`, `run1.run`
- Update `README.md` with cross-compilation instructions

**Completion Criteria:**
- `cmake -B build-windows -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-mingw64.cmake && cmake --build build-windows` succeeds
- `build-windows/rw1_comp.exe` and `build-windows/rw1_arena_headless.exe` exist as valid PE binaries (`file` command shows "PE32+")
- `make build` (Linux native) still succeeds — SDL2 still builds for native target
- `make test` still passes all tests
- `clean.bat`, `make.bat`, `run.bat`, `run1.run` are gone from the repository

**Execution Log:**
- Created `cmake/toolchain-mingw64.cmake`: targets `x86_64-w64-mingw32-gcc`, sets `CMAKE_FIND_ROOT_PATH` to `/usr/x86_64-w64-mingw32`
- Changed `find_package(SDL2 REQUIRED)` → `find_package(SDL2 QUIET)` + conditional block; `rw1_arena_sdl` is skipped when cross-compiling or SDL2 is absent; SDL2 tests are wrapped in `if(TARGET rw1_arena_sdl)`
- Added `make cross` and `make clean-cross` targets to `makefile` (outputs to `build-windows/`)
- Verified: `make cross` produces `build-windows/rw1_comp.exe` and `build-windows/rw1_arena.exe` as valid PE32+ x86-64 binaries
- Native Linux build and all 76 tests continue to pass unchanged
- Removed legacy files: `clean.bat`, `make.bat`, `run.bat`, `run1.run`
- Updated `README.md` with cross-compilation instructions
- Updated `.github/workflows/build.yml` to install `mingw-w64` and run `make cross` in CI

## Branch Strategy

`port/cross-platform` is the **integration branch** — all step work accumulates here
via squash merges. Each step gets its own short-lived branch forked from it.

```
master  (original Windows code — do not touch)
  └── port/cross-platform  (integration — all porting work lands here)
        ├── port/cmake-build-system    ──squash──▶ port/cross-platform  (Step 1)
        ├── port/headless-backend      ──squash──▶ port/cross-platform  (Step 2)
        ├── port/sdl2-backend          ──squash──▶ port/cross-platform  (Step 3)
        ├── port/cleanup               ──squash──▶ port/cross-platform  (Step 4)
        └── port/mingw-cross-compile   ──squash──▶ port/cross-platform  (Step 5)
```

| Branch | Purpose |
|---|---|
| `port/cross-platform` | Integration branch — accumulates all porting work |
| `port/cmake-build-system` | Step 1: CMake + clang-format + clang-tidy + CTest |
| `port/headless-backend` | Step 2: Stub backend, headless duel smoke test |
| `port/sdl2-backend` | Step 3: SDL2 window + rendering |
| `port/cleanup` | Step 4: Warnings, formatting, README, CI |
| `port/mingw-cross-compile` | Step 5: MinGW-w64 cross-compilation toolchain |
