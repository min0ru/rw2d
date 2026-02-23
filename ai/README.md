# AI Tasks

This directory contains task plans and execution logs for AI agent work in this project.

---

## How Tasks Work

Each task is a numbered Markdown file in `ai/tasks/`:

```
ai/tasks/
  01-cross-platform.md   ← done
  02-some-feature.md     ← next (create when needed)
```

**Naming:** `NN-short-slug.md` where `NN` is a zero-padded sequence number.
The lowest-numbered task with an empty **Execution Log** is the current task.

**Starting a task:** Read [PROTOCOL.md](PROTOCOL.md) first — it defines the
full agent execution protocol (branch, implement, verify, squash-merge).

**Creating a new task:** Copy the template below into a new `NN-*.md` file.
Fill in Goal, Scope, and Completion Criteria. Leave Execution Log empty.

---

## Task Index

| File | Status | Summary |
|---|---|---|
| [01-cross-platform.md](tasks/01-cross-platform.md) | ✅ Done | Linux port, SDL2 backend, MinGW cross-compile |
| [02-compiler-fixes.md](tasks/02-compiler-fixes.md) | 🔜 Pending | Fix robot compiler errors (102/174 sources fail) |

---

## New Task Template

```markdown
# Task NN — Title

**Branch:** `port/short-slug`

**Goal:** One paragraph describing the desired end state.

**Scope:**
- Concrete deliverable 1
- Concrete deliverable 2

**Completion Criteria:**
- [ ] Measurable criterion 1
- [ ] Measurable criterion 2

**Execution Log:**

*(fill in during/after implementation)*
```
