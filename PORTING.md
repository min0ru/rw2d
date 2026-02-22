# Robot Warfare 2D — Cross-Platform Porting Plan

---

## AI Agent Execution Protocol

Follow this protocol for every step. Keep it mechanical and sequential.

### 1. Orient
- Read this file top to bottom.
- Identify which step is current (first step whose **Execution Log** is still empty).
- Check out or create the step's branch from the **previous step's branch** (or
  `master` for Step 1):
  ```
  git checkout -b port/<step-branch> port/<previous-step-branch>
  ```

### 2. Plan
- Re-read the step's **Goal**, **Scope**, and **Completion Criteria**.
- If scope is non-trivial, write a short sub-task list directly into the step's
  **Execution Log** section before touching any code.
- Keep sub-tasks small and concrete (one action each).

### 3. Implement
- Work through sub-tasks one at a time.
- Prefer the smallest change that satisfies the criteria — do not over-engineer.
- After each meaningful change: build and run tests to catch regressions early.

### 4. Verify
- Run the full build: `cmake -B build && cmake --build build`
- Run all tests: `ctest --test-dir build --output-on-failure`
- Check every **Completion Criteria** bullet explicitly — do not guess.
- If a criterion is not met, fix it before moving on.

### 5. Log & Commit
- Fill in the step's **Execution Log** with 3–8 bullet points:
  what was done, what problems were hit, what was decided.
- Stage all changes: `git add -A`
- Commit with a clear message referencing the step:
  ```
  feat(step-N): <short description>

  Co-authored-by: Copilot <223556219+Copilot@users.noreply.github.com>
  ```
- Do **not** merge into `master` — leave that for human review.

### Rules
- One step = one branch = one commit (or a small series of tidy commits).
- Each branch is created from the **previous step's branch**, forming a chain.
- If something is unclear or a decision has project-wide impact, stop and ask.
- Do not start the next step until all criteria for the current one pass.

---

> See also: [GUIDELINES.md](GUIDELINES.md) — code style and quality rules.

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
- Write `CMakeLists.txt` targeting the portable sources:
  `robotwar.c`, `rw1_duel.c`, `my_text.c`, `rw1_comp.c`
- Add a stub / no-op implementation of the `rw1_win.h` interface so that
  `rw1_win.exe` equivalent can at least link (headless, no real rendering yet)
- Add `.clang-format` (LLVM / Google style) and `.clang-tidy` config
- Add one CTest smoke test: run `rw1_comp` with no arguments and assert it exits
  without crashing (exit code check)
- Update `.gitignore` for CMake build artefacts

**Completion Criteria:**
- `cmake -B build && cmake --build build` succeeds with zero errors on Ubuntu 24.04
- `cmake --build build --target test` (or `ctest`) passes the smoke test
- `clang-format --dry-run` and `clang-tidy` run without blocking errors

**Execution Log:**
> _To be filled in during implementation._

---

### Step 2 — Headless / Stub Platform Backend

**Branch:** `port/headless-backend`

**Goal:** Introduce a proper platform abstraction so the game logic compiles and
runs on Linux in a fully headless mode (no window, no rendering). This validates
that all portable code works correctly on the target platform before any SDL2 work.

**Scope:**
- Create `rw1_headless.c` implementing the `rw1_win.h` interface with no-op stubs
  (`WritePixel` → nothing, `WriteTile` → nothing, etc.)
- Wire `rw1_headless.c` into CMake as a selectable backend (`-DPLATFORM=headless`)
- Add a CTest smoke test: run a short headless duel (load `nsimple.rw0` / `nsimple.rw1`,
  simulate N ticks via `-f2` / `-gN` flag) and assert it exits cleanly
- Fix `<direct.h>` → `<unistd.h>` portability issue (guarded with `#ifdef _WIN32`)

**Completion Criteria:**
- `cmake -DPLATFORM=headless -B build && cmake --build build` succeeds on Ubuntu
- Headless duel smoke test passes (runs without crash or sanitizer error)
- No `direct.h` include warnings on Linux

**Execution Log:**
> _To be filled in during implementation._

---

### Step 3 — SDL2 Rendering Backend

**Branch:** `port/sdl2-backend`

**Goal:** Implement a functional SDL2 backend (`rw1_sdl.c`) that replaces `rw1_win.c`.
The game should open a window, render the arena using tile bitmaps loaded from
`resources/`, and handle quit events.

**Scope:**
- Add SDL2 as a required dependency in CMake (`find_package(SDL2 REQUIRED)`)
- Write `rw1_sdl.c` implementing all functions from `rw1_win.h`:
  - Load tile BMP assets from `resources/` at startup
  - `WriteTile` → `SDL_RenderCopy` with the appropriate texture
  - `WritePixel` → `SDL_RenderDrawPoint`
  - `WriteSprite` → render robot sprite (8×8 pixel image from `Robot.image`)
  - `WriteShell` / `WriteShellInt` → `printf` to stdout for now
  - `WriteFatal` → `fprintf(stderr, ...)` + `SDL_ShowSimpleMessageBox`
  - Main entry point: SDL event loop replacing `WinMain` / `WindowFunc`
  - Timer-based game tick replacing `SetTimer` / `WM_TIMER`
- Wire `rw1_sdl.c` into CMake as `-DPLATFORM=sdl2` (default on Linux)
- Smoke test: launch the SDL2 binary with `-f2 -g100` (100 ticks, no rendering
  wait), assert it exits cleanly

**Completion Criteria:**
- `cmake -DPLATFORM=sdl2 -B build && cmake --build build` succeeds on Ubuntu
- Application window opens, arena tiles are visible
- Quitting the window exits cleanly (no crash, no leak reported by sanitizers)
- Smoke test passes in CI (headless SDL via `SDL_VIDEODRIVER=offscreen`)

**Execution Log:**
> _To be filled in during implementation._

---

### Step 4 — Cleanup & Documentation

**Branch:** `port/cleanup`

**Goal:** Final polish pass. Ensure the project is clean, documented, and ready for
contributors on Linux.

**Scope:**
- Fix all clang-tidy warnings introduced in previous steps
- Apply clang-format to all modified/new `.c`/`.h` files
- Update `README.md` with Linux build instructions (dependencies, cmake commands)
- Verify the original Borland `makefile` still works conceptually (add a comment
  that it is Windows/Borland-only and unchanged intentionally)
- Optionally: add a simple `Dockerfile` or CI workflow stub for Ubuntu builds

**Completion Criteria:**
- `clang-tidy` reports zero issues on new/modified files
- `clang-format --dry-run` reports no diffs on new/modified files
- `README.md` contains a "Building on Linux" section with working commands
- All CTest tests pass on a clean Ubuntu 24.04 environment

**Execution Log:**
> _To be filled in during implementation._

---

## Branch Summary

| Branch | Purpose |
|---|---|
| `port/cross-platform` | Planning branch — this document |
| `port/cmake-build-system` | Step 1: CMake + clang-format + clang-tidy + CTest |
| `port/headless-backend` | Step 2: Stub backend, headless duel smoke test |
| `port/sdl2-backend` | Step 3: SDL2 window + rendering |
| `port/cleanup` | Step 4: Warnings, formatting, README |

## Target Platform

**Ubuntu 24.04 LTS (x86-64)**

Dependencies to install:
```sh
apt install build-essential cmake clang clang-format clang-tidy libsdl2-dev
```
