# Code Guidelines

Simple rules for new and modified code in this project.
Do not apply these retroactively to untouched legacy code.

> **AI agents:** See [`ai/README.md`](ai/README.md) for the task system and
> [`ai/PROTOCOL.md`](ai/PROTOCOL.md) for the agent execution protocol.

---

## Principles

- **YAGNI** — only write code that is needed right now.
- **DRY** — if you write the same thing twice, extract it.
- **SRP** — each function does one thing. If you need "and" to describe it, split it.
- **Clarity over cleverness** — a future reader matters more than saving a line.

## C Style

- Functions are short — aim for under 40 lines. If it needs a comment block at the
  top explaining what it does, it's probably too long.
- No magic numbers — use named constants or `#define`.
- One variable declaration per line.
- Every error return value is checked; failures are handled or explicitly ignored
  with a comment explaining why.
- No commented-out code in commits — delete it or keep it.

## Naming

- `snake_case` for functions and variables.
- `UPPER_SNAKE_CASE` for macros and compile-time constants.
- Names describe what, not how: `load_tile()` not `do_sdl_bmp_thing()`.

## Tooling (enforced automatically)

- **clang-format** — formatting is not negotiated; run it before committing.
- **clang-tidy** — fix all warnings it raises on new/modified files; suppress
  only with an explanatory comment.

## What Not To Do

- Do not refactor code you are not otherwise changing.
- Do not add abstractions "for future use".
- Do not silently ignore return values from OS or library calls.
- Do not leave the build broken or tests failing in any commit.
