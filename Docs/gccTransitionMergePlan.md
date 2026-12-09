# GCC Transition — merge plan and handoff

Splitting [PR #88](https://github.com/bwroast/firmware/pull/88) (`gcc-transition` → `sStaging`) into reviewable PRs.

---

## START HERE — current state as of 2026-08-21

All three PRs are built, pushed, and linked as a **gh-stack** (stack #183).

| | Status |
|---|---|
| **PR #180** `gcc/01-infrastructure` | ✅ Pushed, **ready for review**, base `sStaging` |
| **PR #181** `gcc/02-portability` | ✅ Pushed, **draft**, base `gcc/01-infrastructure` |
| **PR #182** `gcc/03-behavior` | ✅ Pushed, **draft**, base `gcc/02-portability` |
| **PR #178** `alarmCache` heap-overrun fix | ✅ Merged into `sStaging` as `40395a85` (squash) |
| **Luis's work** | ✅ Merged into `gcc-transition` (`b5dddcd3`) |

- `sStaging` = `9965ee05` (#174 Combo Board Clock Support landed 2026-08-20)
- Full stack vs `sStaging`: **194 files, +4176/−35245**
- #88 is **OPEN and MERGEABLE** — the emergency fallback still works
- `gcc/00-alarmcache-fix` has been **deleted** from the remote (content is in
  `sStaging` via the squash-merge; both files verified byte-identical first)

B and C are drafts on purpose: neither has been built in IAR or run on hardware.

### CI status

**PR #182 is fully green — the GCC binary builds end to end in CI** (`Build
Release`, `Build Debug`, artifacts `SR_Release_<sha>` / `SR_Debug_<sha>`
published). That is the first time this has been true.

#180 and #181 are red on the `Check include case` gate only:

- **#180** — 11 case-mismatched includes; the fixes live in B and C.
- **#181** — 1, `spi.cpp`. That file also carries the SPI bus-handle change, so
  the no-file-splits rule puts it wholly in C. The boundary was kept rather than
  broken for a green check.

Neither is fixable inside its own PR. Do not block on them.

### Next action — validate in IAR

The PRs are no longer the bottleneck; **the IAR reference is.** Build all three
in IAR and work the exit gate below. Two specifics:

- **`stmGpio`'s constexpr `std::array` construction is still UNVERIFIED under
  IAR's C++ mode.** It is the single item most likely to force rework. Check it
  first, not last.
- **PR B is the first PR that must be built in IAR _after_ the change**, not
  just before — it edits `Nucleo_STM32F4.ewp`.

## Why this is split at all

PR #88 is **193 files, +3990/−35220** across 25 commits. Its commit boundaries are not usable as review units — the first commit alone bundles CMake, the linker script, the Makefile, Docker, docs, and C++20 fixes, and later commits titled just `GCCTransition` or `NullPtrFixes` interleave build changes with source fixes.

The split is derived from the **final diff, grouped by what testing has to verify**, not from the commit history. Each layer is built forward from `sStaging` by *path* (`git checkout <ref> -- <paths>`), rather than untangling the commits.

## The deadline drives everything

**The IAR license expires ~2026-09-07.**

The IAR build is the *known-good reference* — the only way to tell whether the GCC binary behaves correctly is to build both and compare. **That reference disappears Sept 7.** Any GCC work not validated against IAR before then is validated against nothing.

Each PR is built in IAR and handed to testing before the next starts. With a
testing round-trip per PR, **the number of PRs is the budget.** Three is what
fits; an earlier 11-chunk version did not.

**All three are now built and pushed (2026-08-21).** Writing them is no longer
on the critical path — IAR validation is the only thing left, and it is the
thing that expires.

### Go / no-go — 2026-09-01

The original trigger was "if PRs A and B are not merged by Sept 1, stop
splitting and merge #88 whole." **Splitting is done, so that trigger has
lapsed** — there is nothing left to stop doing.

The live question is now narrower: **if the three PRs have not been built in IAR
and validated by Sept 1, stop reviewing and spend the remaining days on the exit
gate below.** A reviewed-but-unvalidated transition is worse than a validated one
that got less review. Do not discover on Sept 6 that the runway is gone.

⚠️ And do **not** fall back to merging #88 without reading "Closing out PR #88"
first — the stack is deliberately not identical to it.

### Exit gate — the actual deliverable

PRs merging is not the goal. **Before the license lapses, prove GCC ≡ IAR:**

1. Build `Release` in both toolchains from the same commit.
2. Compare size and section layout (`arm-none-eabi-size`, map files) — not byte-identity, which won't hold across compilers.
3. Run the full test suite on the **GCC** binary on hardware.
4. Record the results somewhere durable. After Sept 7 this is the only evidence GCC was ever validated.

If only one thing gets finished, make it this.

### Emergency hatch and its shelf life

Every PR here is a new commit built on `sStaging`, so #88 stays mergeable as a fallback. It decays: `mergeable` is evaluated against `sStaging` *as it is now*, so each merged PR moves the base and can flip #88 to conflicting. The `__ICCARM__` guard in PR C makes this worse on purpose — `sStaging` gets the guarded version while `gcc-transition` keeps the unguarded one. Cheapest today, more expensive with each PR.

---

## The PRs

Each is stacked on the previous. Boundaries are chosen so **no file is split across PRs** — every file lands wholly in one, so there is no hunk-level surgery.

| PR | Branch | Files | Churn | IAR impact | Testing burden |
|---|---|---|---|---|---|
| **A** #180 | `gcc/01-infrastructure` | 91 | +2717/−33910 | **none** | **Binary compare only — no test pass** |
| **B** #181 | `gcc/02-portability` | 77 | +294/−389 | wide, shallow | Smoke test + boot |
| **C** #182 | `gcc/03-behavior` | 26 | +1165/−946 | deep | **Full regression + deep review** |

PR B + C together are **103 files, +1459/−1335**. The B/C boundary was re-derived after Luis's merge and reconciles exactly: 77 + 26 = 103.

The churn column is the point: **PR A is ~90% of the line count and ~0% of the risk**; PR C is a fraction of the lines and nearly all of it. This puts reviewer attention where it belongs — the inverse of how #88 reads today.

### PR A — Infrastructure

`Makefile`, `Makefile.common`, `Release/`, `Debug/`, `STM32F429ZITX_FLASH.ld`, `VERSION`, `.gitignore`, `Tools/`, `Cube/Src/syscalls.c`, `Docs/`, and the CMSIS template prune.

Now also carries, via Luis's merge:
- **Docker → Podman migration** (`Tools/podman/` added, `Tools/docker/` removed)
- `Tools/build_scripts/check_include_case.py` — catches case-sensitive include failures locally

**Zero IAR impact — verified, not assumed.** None of these files appear among the 169 compile entries in `Nucleo_STM32F4.ewp`. The CMSIS prune deletes unused vendor startup templates; the only two the `.ewp` references — `Templates/iar/startup_stm32f429xx.s` and `Templates/system_stm32f4xx.c` — both survive. −33908 of the deletions are those templates: ~96% of the whole transition's deletions, reviewable in one sentence.

**Testing:** build in IAR, confirm the binary matches a `sStaging` build. No test pass needed.

Binaries will **not** be byte-identical — `version.sh` `#define`s `GIT_VERSION` into `version.inc`, compiled in via `version.h`, `config.h`, `version.cpp`. Both hashes are the same length (`--abbrev=10`), so expect **identical section sizes** with differences confined to the version string. A changed section size means something is not inert.

**Note:** `build-firmware.yml` builds the GCC binary, and PR A is what first
supplies the Makefiles it needs. PR A also completes the port of `b5dddcd3`'s
workflow changes (`Resolve short commit` → `SHORT_SHA` artifact naming, and the
`Check include case` step), leaving that file identical to `gcc-transition`'s
copy — **no workflow delta remains for B or C.**

Do not block PR A on a red GCC build. The source tree is not GCC-clean until
PR C, so #180's CI is red no matter what; it goes green at #182.

### PR B — Portability, dead-code archive, case-sensitivity

Shallow, mechanical, spread wide:

- Missing `<cstdint>` / `<cstring>` / `<stdint.h>` includes
- `int` → `int32_t` / `uint32_t`, ambiguous type fixes
- `const_cast<char*>` for string literals
- `long` / `int32_t` overloads in `units.h`, `nvStore.h` (arm-none-eabi has `int32_t == long`)
- **20 file renames** `source/` + `include/` → `archive/` for dead modules
- `hardfault_analyzer.py` retargeted IAR → GCC (tooling only, not compiled)
- Luis's include-case fixes in `i2cBus.cpp`, `mcp960x.cpp`, `v1TempSensor.cpp`

⚠️ **Re-derive the B/C file split before building.** Luis's merge changed which files are touched — `spi.cpp` now carries an include-case fix in addition to its behavioral change, and `mcp960x.cpp` is newly modified. Since no file splits across PRs, `spi.cpp` goes wholly to **PR C** and carries Luis's fix with it.

**Also edit `Nucleo_STM32F4.ewp` in this PR.** ✅ **Done.**

⚠️ An earlier draft of this plan said the `.ewp` referenced **four** archived
sources. It references **nine**:

```
ModBlowerEaton.cpp   ModDevice.cpp        ModVFD_GS1.cpp
ModWatlow.cpp        drumAgitatorKB.cpp   drumAgitatorVFD.cpp
drv8801.cpp          mbComms.cpp          watlowLimiter.cpp
```

Dropping only the four originally named would have broken the IAR build on the
other five. `bypassTic` is the one archived module the `.ewp` never referenced.
169 file entries → 160; XML re-validated and CRLF endings preserved.

#88 never touches the `.ewp`. These are dead code, not relocations.
**Build the IAR project after this PR, not just before.**

**Testing:** smoke test + boot.

#### ✅ `pid.cpp` — the GH-169 hazard is gone

Earlier drafts warned that copying `pid.cpp` would silently re-apply GH-169 and
undo `sStaging`'s revert `5070bb25`. **That is no longer true.** `gcc-transition`
merged `sStaging` at `12de94f7`, which carried the revert in. Both sides now hold:

```cpp
out = 0;
_cs.intPErr = 0;
```

Verified by reading the cutoff branch on both refs. Nothing to re-apply.

The file's only remaining delta is `PID::nameStr[]` converting from designated
to positional initializers. Checked against `enum Name`: `NUM_PIDS == 4`, `[0]`
is the removed diverter (`nullptr` — the designated form left it null too), and
`[1..3]` map to `ROAST_LIMITER`, `AIR_CONTROLLER`, `BLOWER_LIMITER` in order.

#### ⚠️ The real hazard was #174, not GH-169

**This is the generalized warning, and it bit for real.** Copying files from
`gcc-transition` reintroduces anything that landed on `sStaging` *after*
`gcc-transition` last merged it. #174 (Combo Board Clock Support) merged to
`sStaging` on 2026-08-20, after that point. Two files were affected:

| File | What a blind copy would have done | Resolution |
|---|---|---|
| `system_stm32f4xx.c` | Reverted #174's `VECT_TAB_OFFSET` rework. The file's **entire** delta was that reversal — no GCC content at all | **Excluded from PR B.** `sStaging`'s version kept |
| `Cube/Src/main.c` | Deleted `BoardHasHseCrystal()`, the HSE gating and the HSI fallback — 91 lines of #174 | **Merged by hand in PR C.** Only the two stepper-gate null guards taken |

Neither would have shown up as a conflict. Both would have merged silently.

**Before every future PR, run this — and read it, don't skim it:**

```bash
# what is on sStaging but NOT in gcc-transition — this is the risk set
git log --oneline origin/sStaging ^origin/gcc-transition
for c in $(git log --format=%H origin/sStaging ^origin/gcc-transition); do
  git show --name-only --format= $c
done | sort -u
```

Any file in that list that a PR also touches must be **merged, not copied.**

### PR C — Behavior and risky rewrites

Where the scrutiny goes.

**Three high-risk rewrites:**

| Change | Files | Risk |
|---|---|---|
| Designated → positional array init | `msgTables.{h,cpp}` | ⚠️ Silent misalignment if order drifts from the enum. `static_assert`s added — **see the trap below**; still spot-check event IDs end-to-end |
| x-macro → `std::array` compile-time tables | `stmGpio.{h,cpp}` | ⚠️ **Verify IAR's C++ mode accepts the constexpr construction** — unresolved, check early. If it rejects it, this needs a guard too, which is materially more work |
| `__iar_dlmalloc_stats_bwc` → `mallinfo()` | `kioskTask.cpp` | ⚠️ IAR-only API. **Must be guarded** |

#### ⚠️ The obvious `static_assert` on table size is vacuous

The first attempt at the recommended size assert **silently passed on a short
table**. The array bound came from the *header declaration*
(`_eventTable[size_t(EventID::NumItems)]`), so `sizeof` always reported the
declared size no matter how many initializers the definition actually had. Too
many initializers is a compile error; too few is silently zero-filled.

Making it real required moving the bound **off the declaration and onto the
definition** (`static EventConsts const _eventTable[];` in the header). The
asserts then live in `MsgTables::_assertTablesMatchEnums()` — a never-called
member function, because the tables are private and a namespace-scope
`static_assert` cannot see them. All four tables are covered: `_eventTable`,
`_typeTable`, `_idStatusStr`, `_changeCounterData`.

**Verified by deleting a row and confirming the build fails.** If you touch
this, re-run that negative test — an assert that cannot fail is worse than none,
because it reads as coverage.

They check **SIZE, not ORDER.** A row inserted in the wrong place keeps the
count correct and still passes. The end-to-end event-ID spot-check is still
required.

**Null-pointer guards** across `kiosk.cpp`, `kioskTask.cpp`, `Cube/Src/main.c`, `BluCoolingTray`, and the SubStateMachines — hardening on `_heaterBypassStepperGate`, `_bluCoolingTrayStepperGate` and friends. Exercise the paths that previously deref'd null.

**Genuine functional changes — review deliberately, do not skim as compiler noise:**

| Change | File | Why |
|---|---|---|
| `_halHandle = g_halHandles->spiHandle` → `spi3BusHandle` | `spi.cpp` | Points the SPI driver at a different bus. Confirm intent and that nothing depended on the old handle |
| `// BlowerTC = 5` uncommented | `msgTables.h` | Re-enables a disabled event ID. Confirm downstream tables/masks expect it live |
| `getEventMask` gains `if (eventId >= EventID::NumItems) return 0;` | `msgTables.cpp` | New bounds check; previously read out of bounds. Confirm `0` is the right sentinel |
| `config.{cpp,h}` | `config.cpp` | Largest single behavioral delta — review in full |
| `tempSensor.cpp`, `v2TempSensor.{cpp,h}` | — | Sensor-path changes; verify against bench readings |
| WatlowTC removal | `selfTest.cpp` | Removes a self-test subtest |

**Testing:** full regression on hardware.

#### The guards worth writing

```cpp
#if defined(__ICCARM__)
    auto const stats = __iar_dlmalloc_stats_bwc();   // unchanged, still what ships
    heapUsed = stats.used;
#else
    auto const info = mallinfo();                    // GCC / newlib
    heapUsed = size_t(info.uordblks);
#endif
```

Key on `__ICCARM__` with GCC as the `#else`, so retiring IAR is a mechanical delete of the `#if` branch.

⚠️ **`kioskTask.cpp` needed two guards, not one.** The second is
`logHeapWatermark()` — new code that calls `sbrk()` and reads `end` and
`_sstack` from `STM32F429ZITX_FLASH.ld`. IAR links `stm32f429xx_flash.icf`,
which defines **neither symbol**, so this would not have linked under IAR at
all. It has two live call sites (`kiosk.cpp`, `kioskTask.cpp`), so it could not
just be dropped.

It is guarded to a **no-op** under IAR rather than given a second real
implementation, on this section's own logic: maintaining two implementations for
a toolchain with weeks left is poor value.

**Do not** guard `stmGpio` unless IAR forces it, for the same reason. And never
use a guard to paper over a behavioral change — those must be identical in both
toolchains.

Once IAR is retired, delete every guard: each one is keyed on `__ICCARM__` with
GCC as the `#else`, so retirement is a mechanical delete of the `#if` branch.

---

## Mechanics — the repo no longer uses jj

⚠️ **The `.jj` directory is gone.** Every `jj` command in earlier drafts of this
plan now fails with `Error: There is no jj repo in "."`. The stack is managed
with plain git plus the **`gh stack`** extension (`github/gh-stack`).

The build-stamp warning that used to live here is **moot without jj** — git HEAD
is no longer parked at a parent commit, so `git describe` stamps the commit you
are actually on. Still worth a glance before an IAR build:

```bash
git status -sb                                        # expect the branch, no modified files
git describe --always --dirty=+ --abbrev=10 --long    # must NOT end in '+'
```

If it ends in `+`, stop — the stamp will be wrong.

### gh-stack setup

```bash
gh extension install github/gh-stack
git config rerere.enabled true        # remember conflict resolutions
git config remote.pushDefault origin  # skip the remote picker
```

Run every command non-interactively: `gh stack view --json` (never bare — it
opens a TUI), `gh stack submit --auto`, and always pass branch names explicitly.

### ⚠️ Check the trunk before rebasing anything

Local `sStaging` was **not** a copy of the remote — it was an unpushed local
big-bang merge of `gcc-transition`, 27 commits ahead. As a gh-stack trunk that
would have rebased every layer onto a tree that already contained the entire
transition.

It is preserved as `backup/sStaging-local-bigbang-merge` (`836f7b09`) and
`sStaging` now tracks `origin/sStaging`. **Verify this before any rebase:**

```bash
git rev-list --left-right --count sStaging...origin/sStaging   # want 0  0
```

### Restoring files without jj

`jj restore --from X <paths>` becomes:

```bash
git checkout origin/gcc-transition -- <paths>
```

Renames are delete + create, and `git checkout` only creates. Remove the sources
explicitly, then let git detect the rename:

```bash
git checkout origin/gcc-transition -- 'Nucleo-144-FrankenBeta/User/archive/*'
git rm -q -- <the old source/ and include/ paths>
```

Note macOS `xargs` has no `-a`; use `$(cat file | tr '\n' ' ')` instead.

### Ignore rules

`sStaging`'s `.gitignore` is 5 lines and does not cover build artifacts that `gcc-transition` ignores. Local-only excludes for `*.bin` and `version.inc` live in `.git/info/exclude` — these keep IAR output and the generated version header out of the PRs. `EWARM/.gitignore` already covers IAR's own output (`Nucleo_STM32F4`, `Debug`, `settings`, `*.dep`, `*.log`).

### Building a layer (for reference — all three are already built)

```bash
gh stack add gcc/NN-name                              # branch on top of the stack
git checkout origin/gcc-transition -- <paths>         # copy the intended paths
git rm -q -- <rename sources / deletions>
git status --porcelain | grep -v '^??' | wc -l        # only the intended paths
git commit
```

PRs B and C are **not** straight copies. Each needs hand edits before committing:
the `.ewp` in B; the two `__ICCARM__` guards, the `main.c` merge and the
`static_assert`s in C.

To change a lower layer after the fact:

```bash
gh stack down                  # or: gh stack checkout gcc/01-infrastructure
# ... edit, commit ...
gh stack rebase --upstack      # replay the layers above
gh stack submit --auto         # push and sync the PRs
```

### Per-PR checklist

1. `git diff --stat <lower-branch> HEAD` — only the intended paths, counts match.
2. **Check for resurrected reverts** — see "The real hazard was #174". This is
   not optional and it is not theoretical; it caught two files.
3. `git status -sb`; confirm `git describe` does not end in `+`.
4. `python3 Tools/build_scripts/check_include_case.py` and `make release`.
5. Build in IAR. PR A: binary-compare against `sStaging` instead of a test pass.
   PR B: build the IAR project **after** the change too — it edits the `.ewp`.
6. Hand to testing with the "Testing burden" row.
7. On pass: mark the draft ready for review.

### Verify the stack against #88

```bash
git diff --shortstat sStaging gcc/03-behavior
git diff --stat gcc/03-behavior origin/gcc-transition
```

The second must show **only** this plan's deliberate additions on top of #88.
As of 2026-08-21 that is **seven** files and nothing else — six code files, plus
this document, which #88 still carries in its uncorrected form:

| File | Why it differs from #88 |
|---|---|
| `system_stm32f4xx.c` | #174 preserved — `gcc-transition`'s version is a pure revert |
| `Cube/Src/main.c` | #174 preserved; only the two null guards taken |
| `Nucleo_STM32F4.ewp` | 9 archived sources dropped |
| `kioskTask.cpp` | the two `__ICCARM__` guards |
| `msgTables.h` | table bounds moved to the definition |
| `msgTables.cpp` | `_assertTablesMatchEnums()` |

| `Docs/gccTransitionMergePlan.md` | this file, corrected against what happened |

Anything beyond these seven means a layer dropped or double-counted a change.

## Closing out PR #88

#88 will not close itself — no branch in the stack shares its head. Once #182 is
in, close it manually with a comment pointing at #180 / #181 / #182.

Note the stack is **not** identical to #88: it deliberately differs in the six
files listed under "Verify the stack against #88". #88 is a fallback, not a
reference — if you ever merge it instead, you lose #174's clock support, the
`.ewp` fix and both `__ICCARM__` guards.
