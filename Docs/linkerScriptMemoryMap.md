# STM32F429ZITx Linker Script Memory Map

Memory layout defined in `STM32F429ZITX_FLASH.ld` for the NUCLEO-F429ZI board.

---

## FLASH — `0x08000000` | 1920 KB | Read / Execute

Holds all code and read-only data. Also stores the load-time initializers for `.data` and `.ccmram` that the startup code copies to RAM at boot.

```mermaid
block-beta
  columns 1
  block:FLASH:1
    columns 1
    title_flash["FLASH — 0x08000000 to 0x081DFFFF — 1920 KB — rx"]
    A[".isr_vector — Interrupt vector table, entry: Reset_Handler\nStart: 0x08000000 (fixed) | End: variable"]
    B[".text — Program code, ARM/Thumb glue, .init/.fini, .eh_frame\nStart: variable | End: variable (_etext)"]
    C[".rodata — Read-only constants and string literals\nStart: variable | End: variable"]
    D[".ARM.extab — C++ exception unwinding tables\nStart: variable | End: variable"]
    E[".ARM exidx — ARM unwind index table\nStart: variable (__exidx_start) | End: variable (__exidx_end)"]
    F[".preinit_array — Pre-init function pointers\nStart: variable (__preinit_array_start) | End: variable (__preinit_array_end)"]
    G[".init_array — C++ global constructor pointers\nStart: variable (__init_array_start) | End: variable (__init_array_end)"]
    H[".fini_array — C++ global destructor pointers\nStart: variable (__fini_array_start) | End: variable (__fini_array_end)"]
    I[".data LMA — Init values for RAM .data, copied at startup\nStart: variable (_sidata) | End: variable"]
    J[".ccmram LMA — Init values for CCMRAM, copied at startup\nStart: variable (_siccmram) | End: variable"]
    K["SECTOR 23 — NOT LINKED — reserved for NvStore\nStart: 0x081E0000 (fixed) | End: 0x081FFFFF (fixed)"]
  end
  classDef header fill:#93c5fd,font-weight:bold
  class title_flash header
```

---

## RAM — `0x20000000` | 192 KB | Read / Write / Execute

Main SRAM. Holds runtime data, zero-initialized globals, the heap, and the stack.

```mermaid
block-beta
  columns 1
  block:RAM:1
    columns 1
    title_ram["RAM — 0x20000000 to 0x2002FFFF — 192 KB — xrw"]
    A[".data VMA — Initialized globals, statics, RamFunc\nStart: 0x20000000 (fixed, _sdata) | End: variable (_edata)"]
    B[".bss — Zero-initialized globals, statics, COMMON symbols\nStart: variable (_sbss) | End: variable (_ebss)"]
    C["Heap — 55 KB minimum (0xD800)\nStart: variable (_end, after .bss) | End: variable (_end + 0xD800 min)"]
    D["Stack — 8 KB (0x2000) — grows downward\nBottom: 0x2002E000 (fixed, _sstack) | Top: 0x20030000 (fixed, _estack)"]
  end
  classDef header fill:#93c5fd,font-weight:bold
  class title_ram header
```

---

## CCMRAM — `0x10000000` | 64 KB | Read / Write / Execute

Core-Coupled Memory RAM — tightly coupled to the CPU for zero-wait-state access. **DMA cannot reach this region.**

```mermaid
block-beta
  columns 1
  block:CCMRAM:1
    columns 1
    title_ccm["CCMRAM — 0x10000000 to 0x1000FFFF — 64 KB — xrw — CPU only, no DMA"]
    A[".ccmram VMA — Tightly coupled data, no DMA access\nStart: 0x10000000 (fixed, _sccmram) | End: variable (_eccmram)"]
  end
  classDef header fill:#93c5fd,font-weight:bold
  class title_ccm header
```

---

## Symbols Reference

| Symbol | Value | Description |
|---|---|---|
| `_estack` | `0x20030000` (fixed) | Top of RAM — initial stack pointer |
| `_sstack` | `0x2002E000` (fixed) | Bottom of stack — overflow sentinel |
| `_Min_Stack_Size` | `0x2000` (8 KB) | Minimum reserved stack size |
| `_Min_Heap_Size` | `0xD800` (55 KB) | Minimum reserved heap size |
| `_sidata` | variable | FLASH load address of `.data` initializers |
| `_siccmram` | variable | FLASH load address of `.ccmram` initializers |
| `_sdata` | `0x20000000` (fixed) | Start of `.data` in RAM |
| `_edata` | variable | End of `.data` in RAM |
| `_sbss` | variable | Start of `.bss` in RAM |
| `_ebss` | variable | End of `.bss` in RAM |
| `end` / `_end` | variable | Start of heap (immediately after `.bss`) |
| `_sccmram` | `0x10000000` (fixed) | Start of `.ccmram` in CCMRAM |
| `_eccmram` | variable | End of `.ccmram` in CCMRAM |
