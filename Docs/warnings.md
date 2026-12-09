# Build Warnings — Severity & Hazard Assessment

Generated from `warnings.log` (Debug build). Use this to triage which warnings must be resolved before merging into main.

---

## Summary

| Flag | Count | Severity |
|------|-------|----------|
| `-Wswitch` | 12,286 | Medium |
| `-Wwrite-strings` | 3,162 | Medium |
| `-Winvalid-constexpr` | 851 | Medium |
| `-Wreorder` | 249 | Medium |
| `-Wsign-compare` | ~~3~~ **0 ✓** | High |
| `-Wformat=` | 126 | High |
| `-Wvolatile` | 117 | Medium |
| `-Wuninitialized` | ~~1~~ **0 ✓** | High |
| `-Wmaybe-uninitialized` | ~~6~~ **0 ✓** | High |
| `-Wunused-variable` | 3 | Low |
| `-Wpragma-once-outside-header` | 4 | Low |
| `-Wparentheses` | 2 | Medium |
| `-Wformat-truncation=` | 2 | High |
| `-Wstringop-overflow=` | 1 | High |
| `-Wunknown-pragmas` | 1 | Low |
| `-Wtrigraphs` | 1 | Low |
| `-Wformat-zero-length` | 1 | Low |
| `-Wcomment` | 1 | Low |

---

## High — Must fix before merge

These have a direct path to undefined behavior, memory corruption, or silent logic errors at runtime on the target hardware.

---

### `-Wuninitialized` — ✓ Resolved (0 remaining)

**What it is:** A variable or member is read before it is ever assigned a value.

**Hazard:** Undefined behavior — the value is whatever was in that stack or heap location at the time. On an embedded target with no OS memory zeroing, this is garbage. Accessing uninitialized hardware-control members can drive peripherals into unknown states.

---

### `-Wmaybe-uninitialized` — ✓ Resolved (0 remaining)

**What it is:** GCC's control-flow analysis cannot guarantee a variable is initialized on all paths before it is read.

**Hazard:** Same class of risk as `-Wuninitialized` but conditional on runtime code path. On embedded, error-path branches are often the least-tested, making these likely to surface only under fault conditions — the worst time for undefined behavior.

---

### `-Wsign-compare` — ✓ Resolved (0 remaining)

**What it is:** Comparing a signed integer and an unsigned integer directly.

**Hazard:** When a signed value is negative, the implicit conversion to unsigned wraps it to a large positive number, flipping the comparison result. In embedded firmware this commonly manifests as loop-overshoot or a bounds check that never triggers, silently allowing out-of-range access.

---

### `-Wformat=` — 126 occurrences

**What it is:** The format specifier in a `printf`-style call does not match the type of the argument (`%ld` given an `unsigned int`).

**Hazard:** Technically undefined behavior. On ARM Cortex-M4 `long` and `int` are both 32-bit, so this may appear to work, but large unsigned values will be printed as negative and any toolchain or libc change can break it silently. Wrong output in debug/telemetry logs can mask real issues.

**Key location:** `User/include/config.h:341` (included widely — 126 hits are from the same line)

---

### `-Wformat-truncation=` — 2 occurrences

**What it is:** `snprintf` / `sprintf` output is provably or possibly truncated — the destination buffer is smaller than the maximum formatted output size.

**Hazard:** Truncated strings corrupt structured output (protocol fields, log lines, display strings). On embedded, if the truncated buffer is then passed to downstream parsing, it can cause parse failures or invalid state transitions.

**Key locations:**
- `User/source/kioskTask.cpp:1096` — `%02d` directive, destination may be too small
- `User/source/selfTest.cpp:617` — `%s` up to 31 bytes into region of 24–26 bytes

---

### `-Wstringop-overflow=` — 1 occurrence

**What it is:** `strncat` is called with a bound equal to the total destination buffer size, leaving no room for the null terminator under certain inputs.

**Hazard:** Buffer overflow. `strncat(dst, src, N)` should be called with `N = sizeof(dst) - strlen(dst) - 1`. Passing `sizeof(dst)` as the bound means if `dst` is already non-empty, the append can write past the end of the buffer, corrupting adjacent stack or global memory.

**Key location:** `User/source/kioskTask.cpp:1212`

---

## Medium — Fix before release, acceptable during active development

These are not guaranteed crashes but represent correctness risks or deprecated behavior that should not accumulate.

---

### `-Wswitch` — 13,746 occurrences

**What it is:** A `switch` on `Config::MODEL` has `case` values that are not members of that enum type.

**Hazard:** The case values are raw integer literals that are not reflected in the `Config::MODEL` enum. If a new hardware ID is added and the enum is not updated, or if the enum is updated and the switch is not, GCC cannot enforce exhaustiveness. The compiler will silently fall through to `default:` (or fall out of the switch if there is no default) for any unmatched model. On hardware that depends on model-specific dispatch, this means wrong behavior on unrecognized boards with no diagnostic at runtime.

The extremely high count (13,746) is because this switch exists in a widely-included header (`User/include/constants.h`), and every translation unit that includes it re-emits the warnings.

**Key location:** `User/include/constants.h:38+`

---

### `-Wwrite-strings` — 3,482 occurrences

**What it is:** A string literal (stored in read-only flash) is assigned to a `char*` instead of `const char*`.

**Hazard:** If any code path writes through one of these pointers, it produces a hard fault (write to flash/read-only memory) on Cortex-M with MPU active, or silent corruption without MPU. The high count is because `config.h:260–264` is included in nearly every translation unit; only a small number of source lines are actually involved.

**Key location:** `User/include/config.h:260–264`

---

### `-Winvalid-constexpr` — 899 occurrences

**What it is:** A `constexpr` function calls a non-`constexpr` function, or references a non-`constexpr` variable, making compile-time evaluation impossible.

**Hazard:** The `constexpr` annotation is effectively a no-op — evaluation is deferred to runtime. If any caller depends on these being evaluated at compile time (e.g., use in `static_assert`, template parameters, or array sizes), the build will fail elsewhere. The large count is again header-inclusion amplification from `config.h`.

**Key location:** `User/include/config.h:166, 235, 245`

---

### `-Wreorder` — 288 occurrences

**What it is:** Member initializers in a constructor initializer list appear in a different order than the order members are declared in the class.

**Hazard:** C++ always initializes members in declaration order, regardless of initializer-list order. If any member's initialization depends on another member's value, the wrong member gets the uninitialized value. This is a common source of subtle bugs that only appear under specific initial conditions.

**Key location:** `User/lib/BluLoader/BluLoader.h:303–336`

---

### `-Wvolatile` — 118 occurrences

**What it is:** Use of `++` or `--` on `volatile`-qualified variables, which is deprecated in C++20.

**Hazard:** In C++20, compound operations on `volatile` (read-modify-write as one expression) are deprecated because they imply atomicity that the language does not guarantee. For hardware registers this is almost never atomic. Deprecated features may be removed in a future standard revision. In the meantime, the operations still compile and run, but the intent should be made explicit with separate read/modify/write steps.

**Key locations:**
- `User/lib/BluLoader/BluLoader.h:113, 202`
- `Cube/Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c:1102`

---

### `-Wparentheses` — 2 occurrences

**What it is:** An assignment (`=`) is used as the condition in an `if` statement without explicit parentheses, which GCC flags because it is a common typo for `==`.

**Hazard:** If the intent was equality comparison (`==`), this is a silent logic bug — the condition always evaluates to the assigned value rather than comparing. The fix is either to add explicit outer parentheses if intentional, or change to `==`.

**Key locations:**
- `User/source/i2cBus.cpp:113`
- `User/source/log.cpp:36`

---

## Low — Clean up opportunistically

No immediate correctness or safety risk. Fix during normal code cleanup or as part of touching the relevant file.

---

### `-Wunused-variable` — 4 occurrences

Variables declared but never read. Dead code that suggests incomplete refactoring.

**Key location:** `User/source/kiosk.cpp:1074, 2077, 2908` and one other

---

### `-Wpragma-once-outside-header` — 4 occurrences

`#pragma once` used in `.cpp` files. The pragma is only meaningful in headers; in a `.cpp` file it is a no-op but indicates a structural mistake (e.g., a `.cpp` being `#include`d directly, or a misnamed file).

**Key locations:** `FifoParser.cpp:7`, `cmdParser.cpp:7`, `cmdQueue.cpp:7`

---

### `-Wformat-zero-length` — 1 occurrence

A `printf`-style call with a zero-length format string (`""`). Harmless but likely a leftover from debugging.

**Key location:** `User/source/kioskTask.cpp:1199`

---

### `-Wunknown-pragmas` — 1 occurrence

A `#pragma location` directive is not recognized by GCC and is silently ignored. This pragma is IAR-specific and has no effect in a GCC build.

**Key location:** `User/include/servoHistory.h:55`

---

### `-Wtrigraphs` — 1 occurrence

A trigraph sequence (`??/`) appears in source but is ignored because trigraph support is off. Harmless — likely a stray character in a comment or string.

**Key location:** `User/source/highVoltage.cpp:210`

---

### `-Wcomment` — 1 occurrence

A multi-line comment sequence appears inside a comment (e.g., `/*` inside a `//` comment, or a `//` inside a `/* */` block). Harmless, but can indicate an accidentally commented-out block.

**Key location:** `User/source/kiosk.cpp:2479`
