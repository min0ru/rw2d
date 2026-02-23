rw2d
====

Game for programmers "Robot Warfare 2D" is based on source code of shareware game "Robot Warfare 1 for Windows"

Copyright (c) 1998-2013 A.A.Shabarshin <me@shaos.net>

Released under MIT license (see file LICENSE) in 2013

https://gitlab.com/shaos/rw2d

Old source code for DOS could be found here:

https://gitlab.com/shaos/rw1o

## Building on Linux

Install dependencies (Debian/Ubuntu):

```sh
sudo apt install build-essential cmake clang clang-format clang-tidy libsdl2-dev
```

Build:

```sh
make
```

Run tests:

```sh
make test
```

Format and lint new porting source files:

```sh
make format
make lint
```

## Cross-Compiling for Windows (from Linux)

Install MinGW-w64 (Debian/Ubuntu):

```sh
sudo apt install mingw-w64
```

Build Windows binaries (`rw1_comp.exe`, `rw1_arena_headless.exe`, `rw1_arena_win.exe`):

```sh
make cross
```

Output is placed in `build-windows/`. Three binaries are produced:

| Binary | Description |
|---|---|
| `rw1_comp.exe` | Robot source compiler (`.rw1` → `.rw0`) |
| `rw1_arena_headless.exe` | Headless arena — console only, no window |
| `rw1_arena_win.exe` | **Windowed arena** — original Win32/GDI frontend |

The SDL2 rendering backend (`rw1_arena_sdl.exe`) is omitted from the
cross-build because SDL2 Windows development libraries require separate setup
(download from [libsdl.org](https://libsdl.org/)).

To smoke-test the Windows binaries locally using wine64 (no i386 required):

```sh
sudo apt install wine64
make test-wine
```

`make test-wine` launches `rw1_arena_win.exe` in the background — close the
window manually when done. It sets `WINEDEBUG=-all` to suppress the spurious
`wine32 is missing` warning that the wine launcher prints on stderr even for
64-bit executables.
