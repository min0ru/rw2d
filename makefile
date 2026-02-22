# Linux build — delegates to CMake.
# Windows/Borland build is no longer supported via this makefile.

BUILD_DIR ?= build

# Only new files introduced during porting are formatted and linted.
# Legacy source files (robotwar.c, rw1_duel.c, my_text.c, rw1_win.c, etc.)
# are left untouched by these targets.
PORTING_FILES = rw1_headless.c rw1_sdl.c

.PHONY: all build test lint format clean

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
