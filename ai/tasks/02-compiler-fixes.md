# Task 02 — Fix Robot Compiler Errors

**Branch:** `feat/compiler-fixes`

**Goal:** The robot compiler (`rw1_comp`) currently fails to compile 102 of 174
robot sources. This task investigates each class of error against the language
specification (to be added to the repository), determines whether the error is a
compiler bug or a source file bug, and implements targeted fixes. The compiler
must not regress on any robot that currently compiles correctly.

**Prerequisites:**
- Language specification document must be added to the repository (by the user)
  before implementation begins. Expected location: `docs/rw1-language.md` or
  similar. The agent should check for it at Orient time.

**Scope:**
- Collect all distinct error classes from the 102 currently-failing
  `smoke_compile_*` CTests (see Known Errors below).
- For each error class, read the language spec and determine root cause:
  - Compiler bug (missing feature, wrong parsing, wrong opcode) → fix compiler
  - Source file bug (genuinely invalid code) → mark as expected-fail (WILL_FAIL)
- Add regression tests for any behaviour being changed before making changes.
- Fix compiler bugs one error class at a time, each on its own sub-branch.
- Verify no previously-passing `compile_*`, `smoke_compile_*`, or `run_*`
  tests regress after each fix.

**Completion Criteria:**
- [ ] All error classes categorised (compiler bug vs source bug)
- [ ] All compiler bugs fixed (or explicitly deferred with a comment)
- [ ] Source-file bugs marked `WILL_FAIL TRUE` in CMakeLists.txt so they do not
      pollute the test failure count
- [ ] `make test` passes with 0 unexpected failures
- [ ] Execution log below documents every decision and fix

---

## Known Errors (at task-creation time)

Collected from `ctest -R '^smoke_compile_'` on 2026-02-23.
102 robots fail; 72 pass. Distinct error codes observed in a sample:

| Error | Message | Example robot | Likely cause |
|---|---|---|---|
| ERROR 8 | Command before START | nsimple, nsimple2, nsimple3, quicklin, … | `+include` directive not implemented |
| ERROR 12 | Register is read only | a1, a2, … | Assignment to read-only hardware register |
| ERROR 99 | Unknown error | xep1, xep2, 5lab3, … | Unimplemented opcode or parse path |
| ERROR 4 | Syntax error | spina3de, spina3dt, … | Unknown syntax construct |
| *(silent exit 0)* | No output, exit 1 | myxomop3, pac | Compiler crash / unhandled state |

Full failing robot list (102 names):
5lab3, a1, a2, alex1, alex2, alleye2, alwe_da, ant_5a, asp, asp_,
cfool, cfool103, cfool104, chestbu2, chestbus, coolsho2, coolshot,
cr, death_l2, deathlig, desyv10, desyv102, desyv103, desyv104,
doc_evil, drakon2, eveloppe, evil1, fisher, freebota, freebotb,
frol4, gamma, ilya, kenny3, krb1_6, m_3e_01, m_3e_02, m_3e_021,
m40, madchik, mimino1, monst6, monst7, morpex, mouse, myxomop3,
myxomop5, nina, nina2, nina2a, nina3, nina3a, nina5b, nina5c,
nina6a, nina7, nina7b, nsimple, nsimple2, nsimple3, oak, oberon1,
oberon2, oberon3, oberon6, old_n_10, pac, pi2, pi3, primus0,
quicklin, r12, r23, raith1m, raith2, raith2r, robocop, roby01,
s1, scaner2, screw, slipp04, spar2a, spartak, spartak2,
spina3de, spina3dt, spina4a, spina4e, spina4t, spina6c, spina6d,
spina6l, spina6o, telo, test4, thfold-1, thfold-2, thfold-3,
xep1, xep2

---

## Execution Log

*(fill in during/after implementation)*
