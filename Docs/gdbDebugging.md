# GDB Debugging in VS Code (STM32F429ZI)

## Prerequisites

### 1. VS Code Extension

Install the **Cortex-Debug** extension by Marus25:
- Extension ID: `marus25.cortex-debug`
- Install via the Extensions panel or: `code --install-extension marus25.cortex-debug`

### 2. Toolchain

Ensure `arm-none-eabi-gdb` is on your PATH. Cortex-Debug uses `arm-none-eabi` as the default toolchain prefix.

```sh
arm-none-eabi-gdb --version
```

### 3. OpenOCD

Install via Homebrew (do **not** use the binary bundled inside STM32CubeIDE — it lacks the scripts directory and causes version mismatches):

```sh
brew install open-ocd
```

Verify:

```sh
openocd --version
# Open On-Chip Debugger 0.12.0
```

### 4. ST-Link Firmware

The on-board ST-Link on the Nucleo-144 must be up to date. Update via [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html) if needed.

---

## launch.json

The debug configuration lives in [.vscode/launch.json](../.vscode/launch.json):

```json
{
    "version": "0.2.0",
    "configurations": [
        {
            "name": "Debug STM32",
            "type": "cortex-debug",
            "request": "launch",
            "servertype": "openocd",
            "executable": "${workspaceFolder}/Release/firmware.elf",
            "device": "STM32F429ZI",
            "configFiles": [
                "interface/stlink.cfg",
                "target/stm32f4x.cfg"
            ],
            "showDevDebugOutput": "raw"
        }
    ]
}
```

| Field | Value | Notes |
|---|---|---|
| `servertype` | `openocd` | Uses the Homebrew OpenOCD binary |
| `executable` | `Release/firmware.elf` | Built by the Release Makefile |
| `device` | `STM32F429ZI` | Target MCU |
| `configFiles` | stlink + stm32f4x | Resolved from OpenOCD's built-in scripts dir |
| `showDevDebugOutput` | `raw` | Prints verbose GDB/MI transactions in the Debug Console — useful for troubleshooting |

---

## Starting a Debug Session

1. Build the firmware: `make -C Release`
2. Connect the Nucleo board via USB (ST-Link port)
3. Press **F5** in VS Code (or **Run → Start Debugging**)
4. OpenOCD will start in the **gdb-server** terminal tab
5. GDB will connect, flash the ELF, reset, and halt at `main`

---

## Verifying OpenOCD Manually

To confirm the probe and board are detected before launching from VS Code:

```sh
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg
```

Expected output:

```
Info : STLINK V2J33M25 (API v2) VID:PID 0483:374B
Info : Target voltage: 3.24V
Info : [stm32f4x.cpu] Cortex-M4 r0p1 processor detected
Info : [stm32f4x.cpu] target has 6 breakpoints, 4 watchpoints
Info : Listening on port 3333 for gdb connections
```

Press `Ctrl+C` to stop.

---

## Troubleshooting

### `spawn openocd ENOENT`
OpenOCD is not on the PATH visible to VS Code. Install via Homebrew (`brew install open-ocd`) rather than relying on the CubeIDE-bundled binary.

### `Infinite eval recursion` in OpenOCD
This occurs when the CubeIDE OpenOCD binary (0.12.0+dev) is paired with the older ST `st_scripts`. Use the Homebrew OpenOCD which ships its own consistent scripts directory.

### `invalid option -- c` from `st-util`
Cortex-Debug passes `-cp <path>` when `servertype` is set to `stlink`, which `st-util` does not accept. Use `servertype: openocd` instead.

### GDB connects but no symbols
Ensure the ELF was built with debug info (`-g` flag). Check the Release Makefile for `CFLAGS` containing `-g` or `-g3`.
