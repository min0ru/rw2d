# Linux build — delegates to CMake.
# Windows/Borland build is no longer supported via this makefile.

BUILD_DIR ?= build
CROSS_BUILD_DIR ?= build-windows
TOOLCHAIN ?= cmake/toolchain-mingw64.cmake

# Only new files introduced during porting are formatted and linted.
# Legacy source files (robotwar.c, rw1_duel.c, my_text.c, rw1_win.c, etc.)
# are left untouched by these targets.
PORTING_FILES = rw1_headless.c rw1_sdl.c

.PHONY: all build test lint format clean cross clean-cross test-wine

all: build

build:
	cmake -B $(BUILD_DIR)
	cmake --build $(BUILD_DIR)

test: build
	ctest --test-dir $(BUILD_DIR) --output-on-failure

lint:
	@if [ -n "$(PORTING_FILES)" ]; then clang-tidy $(PORTING_FILES) -- -I.; fi

format:
	@if [ -n "$(PORTING_FILES)" ]; then clang-format -i $(PORTING_FILES); fi

clean:
	rm -rf $(BUILD_DIR)

# Cross-compile for 64-bit Windows using MinGW-w64.
# Produces build-windows/rw1_comp.exe, build-windows/rw1_arena_headless.exe,
# and build-windows/rw1_arena_win.exe.
cross:
	cmake -B $(CROSS_BUILD_DIR) -DCMAKE_TOOLCHAIN_FILE=$(TOOLCHAIN)
	cmake --build $(CROSS_BUILD_DIR)

clean-cross:
	rm -rf $(CROSS_BUILD_DIR)

# Smoke-test Windows binaries under wine64.
# WINEDEBUG=-all suppresses the spurious "wine32 is missing" hint on stderr.
# Requires: sudo apt install wine64   (no i386 libraries needed)
WINE64 ?= /usr/lib/wine/wine64
test-wine: cross
	WINEDEBUG=-all $(WINE64) $(CROSS_BUILD_DIR)/rw1_comp.exe || true
	WINEDEBUG=-all $(WINE64) $(CROSS_BUILD_DIR)/rw1_arena_headless.exe \
		robots/compiled/nsimple.rw0 robots/compiled/nsimple.rw0 -t50
	timeout 10 env WINEDEBUG=-all $(WINE64) $(CROSS_BUILD_DIR)/rw1_arena_win.exe \
		robots/compiled/nsimple.rw0 robots/compiled/nsimple.rw0 || true
