# Compiler Flags Reference

Flags used in [Makefile.common](../Makefile.common) and the config-specific Makefiles ([Debug/Makefile](../Debug/Makefile), [Release/Makefile](../Release/Makefile)).

---

## Architecture / Target

| Flag | What it does | Why it's needed |
|---|---|---|
| `-mcpu=cortex-m4` | Targets the ARM Cortex-M4 CPU | Tells GCC to emit instructions and tune for the STM32F429 core |
| `-mthumb` | Use the Thumb-2 instruction set | Cortex-M cores only support Thumb mode; ARM mode is unavailable |
| `-mfpu=fpv4-sp-d16` | Enable the FPv4-SP-D16 hardware FPU | STM32F4 has this FPU; enables hardware float instructions instead of slow software emulation |
| `-mfloat-abi=hard` | Pass floats in FPU registers (hardware ABI) | Required to actually use the FPU; `soft`/`softfp` would call software float routines instead |

---

## Language Standard

| Flag | What it does | Why it's needed |
|---|---|---|
| `-std=gnu11` | C11 + GNU extensions | Modern C with `_Generic`, atomics, etc.; GNU extensions needed for some HAL/CMSIS idioms |
| `-std=gnu++20` | C++20 + GNU extensions | Enables concepts, ranges, `std::span`, etc. for application code |

---

## Preprocessor Defines

| Flag | What it does | Why it's needed |
|---|---|---|
| `-DUSE_HAL_DRIVER` | Activates STM32 HAL driver code paths | Required by STM32 HAL headers to include the peripheral driver declarations |
| `-DSTM32F429xx` | Selects the STM32F429 chip variant | CMSIS headers use this to `#include` the correct register-map header |
| `-DDEBUG` / `-DRELEASE` | Build configuration macro | Allows conditional compilation (`#ifdef DEBUG`) in application and library code |

---

## Optimization

| Flag | Config | What it does | Why it's needed |
|---|---|---|---|
| `-Og` | Debug | Optimize for debuggability | Minimal transforms so stepping through code matches source lines |
| `-O2` | Release | Optimize for performance | Production firmware; reduces execution time and flash size |

---

## Debug Information

| Flag | Config | What it does | Why it's needed |
|---|---|---|---|
| `-g3` | Debug | Maximum DWARF debug info including macros | Required by GDB/OpenOCD to show source, variables, and macro values |
| `-g0` | Release | No debug info | Keeps the ELF smaller; debug info is stripped from release firmware |

---

## Code Generation

| Flag | What it does | Why it's needed |
|---|---|---|
| `-ffunction-sections` | Places each function in its own ELF section | Lets the linker's `--gc-sections` remove uncalled functions |
| `-fdata-sections` | Places each data item in its own ELF section | Same as above for global/static data; reduces final flash size |
| `-fno-exceptions` | Disables C++ exception handling | Exceptions require unwinding tables and runtime support; saves ~10–30 KB on bare metal |
| `-fno-rtti` | Disables C++ RTTI (`dynamic_cast`, `typeid`) | RTTI tables add size; not needed when we control all types |
| `-fno-use-cxa-atexit` | Disables `__cxa_atexit` destructor registration | No OS to run global destructors at exit; avoids a weak-symbol link error |
| `-fstack-usage` | Emits a `.su` file with per-function stack usage | Enables static stack analysis to verify worst-case stack depth |

---

## Warnings

| Flag | What it does | Why it's needed |
|---|---|---|
| `-w` | Suppress all warnings *(currently active)* | Silences noisy third-party HAL/CMSIS warnings to speed up iteration |
| `-Wall` | Enable common warnings *(commented out)* | Should be enabled once HAL warnings are suppressed; catches real bugs |

---

## Specs / Runtime Selection

| Flag | What it does | Why it's needed |
|---|---|---|
| `--specs=nano.specs` | Use Newlib-nano C library | Smaller than standard Newlib; fits in microcontroller flash |
| `--specs=nosys.specs` | Use stub syscalls (no OS) | Provides no-op `_read`, `_write`, etc. so Newlib links without a POSIX OS |

---

## Dependency Generation

| Flag | What it does | Why it's needed |
|---|---|---|
| `-MMD` | Generate `.d` dependency files, skipping system headers | Allows `make` to rebuild a `.o` when any included user header changes |
| `-MP` | Add phony targets for each header in the `.d` file | Prevents `make` errors when a header is deleted (stale dependency) |
| `-MF <file>` | Write dependency output to a specific file | Puts `.d` files in `dep/` instead of alongside sources |

---

## Assembler

| Flag | What it does | Why it's needed |
|---|---|---|
| `-x assembler-with-cpp` | Run the C preprocessor on `.s` files before assembling | STM32 startup files use `#include` and `#ifdef` directives |

---

## Linker Flags

| Flag | What it does | Why it's needed |
|---|---|---|
| `-Wl,--gc-sections` | Remove unused sections from the final image | Works with `-ffunction-sections`/`-fdata-sections` to strip dead code |
| `-Wl,--print-memory-usage` | Print flash/RAM usage breakdown after link | Quick sanity check that firmware fits in target memory |
| `-Wl,-Map=<file>` | Write a `.map` file | Shows where every symbol lands in memory; essential for debugging size issues |
| `-Wl,-u,_printf_float` | Force-include the float `printf` implementation | Newlib-nano excludes `%f` support by default to save space; this opts it back in |
| `-Wl,--start-group ... --end-group` | Resolve circular references between libraries | `libstdc++` and `libc` reference each other; the group makes the linker iterate until all symbols resolve |
| `-static` | No shared libraries | Bare metal has no dynamic linker; everything must be statically linked |
| `-T $(LDSCRIPT)` | Specify the linker script | Defines flash/RAM regions and section placement for the STM32F429 |
| `-lc -lm -lstdc++ -lsupc++` | Link C lib, math lib, C++ stdlib, C++ support | Standard runtime libraries for C and C++ |

---

## objcopy Output Flags

| Flag | What it does | Why it's needed |
|---|---|---|
| `-O ihex` | Convert ELF to Intel HEX format | Required by most STM32 flash tools (STM32CubeProgrammer, st-flash) |
| `-O binary` | Convert ELF to raw binary | Used for direct flash writes or DFU uploads |

---

## Notes

**`-fcyclomatic-complexity`** ([Makefile.common:152](../Makefile.common#L152)) — currently commented out. When enabled, annotates `.su` files with a cyclomatic complexity metric per function. Useful for identifying overly complex functions, but requires a patched GCC toolchain and is not part of standard arm-none-eabi-gcc.

**`-Wall` vs `-w`** — `-Wall` is commented out in `OTHER_OTHER_FLAGS` in favor of `-w` to keep build output clean while working with noisy STM32 HAL sources. Re-enable `-Wall` and remove `-w` once those warnings are addressed or suppressed with more targeted flags.
