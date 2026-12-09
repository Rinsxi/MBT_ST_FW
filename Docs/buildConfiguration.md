# Build Configuration Architecture

## Overview

The build system uses a **hybrid approach** to support multiple build configurations without code duplication. It consists of:

1. **Makefile.common** - Shared build logic (sources, rules, toolchain)
2. **Release/Makefile** - Release-specific flags
3. **Debug/Makefile** - Debug-specific flags
4. **Root Makefile** - Orchestrates builds across configurations

## Directory Structure

```
gcc-transition/
├── Makefile                    # Root: orchestrates Release & Debug builds
├── Makefile.common             # Shared build rules and source definitions
├── Release/
│   ├── Makefile                # Release config: -O2, -g0, -DRELEASE
│   ├── obj/                    # Release object files (generated)
│   ├── dep/                    # Release dependency files (generated)
│   └── su/                     # Release .su files (generated)
├── Debug/
│   ├── Makefile                # Debug config: -O0, -g3, -DDEBUG
│   ├── obj/                    # Debug object files (generated)
│   ├── dep/                    # Debug dependency files (generated)
│   └── su/                     # Debug .su files (generated)
├── Nucleo-144-FrankenBeta/     # Source code
│   ├── Cube/                   # STM32CubeMX generated files
│   ├── User/                   # User application code
│   └── ...
└── Docs/
    └── buildConfiguration.md   # This file
```

## Configuration Differences

### Release Build
- **Optimization:** `-O2` (balanced optimization)
- **Debug Info:** `-g0` (no debug symbols, smaller binary)
- **Define:** `-DRELEASE`
- **Use Case:** Production deployment, final release builds
- **Build Time:** Fast
- **Binary Size:** Small

### Debug Build
- **Optimization:** `-O0` (no optimization)
- **Debug Info:** `-g3` (full debug symbols)
- **Define:** `-DDEBUG`
- **Use Case:** Development, GDB debugging, testing
- **Build Time:** Slower due to full symbols
- **Binary Size:** Larger

## Usage

### Build Release
```bash
make release
# or from the root directory
cd Release && make all
```

### Build Debug
```bash
make debug
# or from the root directory
cd Debug && make all
```

### Clean All
```bash
make clean
```

### Show Help
```bash
make help
```

## How It Works

### Include Mechanism

Each config-specific Makefile (Release/Makefile, Debug/Makefile) follows this pattern:

```makefile
# Configuration-specific flags
OPTIMIZATION := -O2
DEBUG_INFO := -g0
BUILD := -DRELEASE

# Include shared build rules
include ../Makefile.common
```

When Make processes `include ../Makefile.common`, it:
1. Sets the config-specific variables first
2. Includes Makefile.common which references those variables
3. Inherits all build rules, targets, and compilation logic
4. Builds with the correct flags for that configuration

### Shared Variables

Makefile.common depends on the following being defined **before** inclusion:

| Variable | Example | Purpose |
|----------|---------|---------|
| `OPTIMIZATION` | `-O2` or `-O0` | Compiler optimization level |
| `DEBUG_INFO` | `-g0` or `-g3` | Debug symbol generation |
| `BUILD` | `-DRELEASE` or `-DDEBUG` | Preprocessor define for conditional compilation |

### Shared Build Artifacts

All build artifacts stay in their respective config directory:

- **Release/obj/** - Release object files
- **Release/dep/** - Release dependency files
- **Release/su/** - Release stack usage files
- **Debug/obj/** - Debug object files
- **Debug/dep/** - Debug dependency files
- **Debug/su/** - Debug stack usage files

This isolation prevents cross-config contamination and allows independent builds.

## Adding a New Configuration

To add a new configuration (e.g., `Test`):

1. Create a new directory:
   ```bash
   mkdir Test
   ```

2. Create `Test/Makefile`:
   ```makefile
   # Test Configuration
   # For CI/CD and automated testing
   
   OPTIMIZATION := -O1
   DEBUG_INFO := -g1
   BUILD := -DTEST
   
   include ../Makefile.common
   ```

3. Update the root `Makefile` to add a target:
   ```makefile
   test:
       $(MAKE) -C Test all
   
   clean:
       $(MAKE) -C Release clean
       $(MAKE) -C Debug clean
       $(MAKE) -C Test clean
   ```

## Build Rules

All compilation rules are defined in **Makefile.common**:

- **Pattern Rules:** Generic `.c`, `.cpp`, `.s` → `.o` compilation
- **Explicit Rules:** Special cases (e.g., files that must be compiled as C++ despite `.c` extension)
- **Link Rule:** Combines all `.o` files into `.elf`
- **Hex Rule:** Converts `.elf` to `.hex` for flashing

Artifacts are generated in the config-specific subdirectories (`obj/`, `dep/`, `su/`).

## Clean Behavior

`make clean` (from root) or `make clean` (from Release/Debug):

1. Removes object files, dependency files, and `.su` files from config directories
2. Recursively cleans source trees of any stray artifacts
3. Removes intermediate binaries (`.elf`, `.hex`, `.map`)
4. Deletes empty directories

Since builds are isolated by config, cleaning one doesn't affect the other.

## Advantages

✅ **No Duplication** - Build rules defined once in Makefile.common  
✅ **Easy Maintenance** - Update logic in one place  
✅ **Independent Builds** - Release and Debug artifacts don't interfere  
✅ **Scalable** - Add new configs without copying files  
✅ **Clear Separation** - Config differences are explicit and minimal  
✅ **Fast Iteration** - Build one config while keeping others intact  

## Disadvantages

⚠ **Make Complexity** - Requires understanding `include` mechanism  
⚠ **Separate Dirs** - Artifacts live in different places per config  

## Troubleshooting

### Build uses wrong flags
- Ensure config flags are set **before** `include ../Makefile.common`
- Run `make clean` to remove stale artifacts

### Changes to Makefile.common not taking effect
- Run `make clean` first
- Make caches file modification times

### Cannot find Makefile.common
- Ensure you're running `make` from Release/, Debug/, or root
- Path `../Makefile.common` must be valid from your working directory

## Future Enhancements

- Add configuration variable for optimization levels and flags
- Support cross-platform builds (different toolchains)
- Parallel builds with `make -j`
- CI/CD integration with separate configurations for testing, coverage, etc.
