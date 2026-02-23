# AI Agent Execution Protocol

Universal protocol for every task in this repository. Follow it mechanically and sequentially.

> See also: [GUIDELINES.md](../GUIDELINES.md) — code style and quality rules.

---

## 1. Orient

- Read `ai/README.md` to understand the task system.
- Find the task file to work on (the lowest-numbered `ai/tasks/NN-*.md` whose work is not complete).
- Read that task file top to bottom: **Goal**, **Scope**, **Completion Criteria**, **Execution Log**.
- Create the task's branch from the integration branch (always from `port/cross-platform`, not from
  a previous task branch):
  ```sh
  git checkout port/cross-platform
  git checkout -b <task-branch-name>
  ```

## 2. Plan

- Re-read the task's **Goal**, **Scope**, and **Completion Criteria**.
- If scope is non-trivial, write a short sub-task list directly into the task's
  **Execution Log** section before touching any code.
- Keep sub-tasks small and concrete (one action each).
- Identify every new file this task will add and list them — they will become `PORTING_FILES`.

## 3. Implement

- Work through sub-tasks one at a time.
- Prefer the smallest change that satisfies the criteria — do not over-engineer.
- After each meaningful change: build and run tests to catch regressions early.
- **Do not touch legacy source files** (`robotwar.c`, `rw1_duel.c`, `my_text.c`,
  `rw1_win.c`, `rw1_win.h`) unless the task explicitly requires it.
- When writing a `Makefile`, use Python or a dedicated tool to write the file —
  shell heredocs silently strip tabs and cause `missing separator` errors.
- When adding new source files to the task, add them to `PORTING_FILES` in the
  `Makefile` so that `make lint` and `make format` cover them automatically.
- `rw1_win.c` and `rw1_win.h` are Windows-only and cannot compile on Linux;
  never add them to `PORTING_FILES` or `LINT_FILES`.

## 4. Verify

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
  ./build/rw1_arena_headless robots/compiled/nsimple.rw0 robots/compiled/nsimple.rw0 -t50
  env SDL_VIDEODRIVER=offscreen ./build/rw1_arena_sdl robots/compiled/nsimple.rw0 robots/compiled/nsimple.rw0 -t50
  ```
- Check every **Completion Criteria** bullet explicitly — do not guess.
- If a criterion is not met, fix it before moving on.

## 5. Log, Merge & Branch

- Fill in the task's **Execution Log** with 3–8 bullet points:
  what was done, what problems were hit, what was decided.
- Commit any remaining changes on the task branch:
  ```
  feat(<task-slug>): <short description>

  Co-authored-by: Copilot <223556219+Copilot@users.noreply.github.com>
  ```
- Squash-merge the task branch into `port/cross-platform` (the integration branch):
  ```sh
  git checkout port/cross-platform
  git merge --squash <task-branch>
  git commit -m "feat(<task-slug>): <short description>

  Co-authored-by: Copilot <223556219+Copilot@users.noreply.github.com>"
  ```
- Do **not** merge `port/cross-platform` into `master` — leave that for human review.

---

## Rules

- One task = one branch = one logical unit of work.
- Every task branch forks from `port/cross-platform` and squash-merges back into it.
- Stop and ask if something is unclear or has a project-wide impact.
- Do not start the next task until all criteria for the current one pass.
- Commit messages use the slug of the task file: `feat(cross-platform): ...`,
  `feat(02-some-feature): ...`, etc.
