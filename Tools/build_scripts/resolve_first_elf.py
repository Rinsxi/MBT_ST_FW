#!/usr/bin/env python3
"""Resolve first ELF in a build directory and copy it to a stable destination path."""

from __future__ import annotations

import shutil
import sys
from pathlib import Path


def main() -> int:
    if len(sys.argv) < 3:
        print("Usage: resolve_first_elf.py <search_dir> <output_elf>", file=sys.stderr)
        return 2

    search_dir = Path(sys.argv[1]).resolve()
    output_elf = Path(sys.argv[2]).resolve()

    if not search_dir.is_dir():
        print(f"[resolve-elf] search directory not found: {search_dir}", file=sys.stderr)
        return 1

    elf_files = sorted(
        p for p in search_dir.glob("*.elf") if p.is_file() and p.name != output_elf.name
    )

    if not elf_files:
        print(f"[resolve-elf] no .elf files found in: {search_dir}", file=sys.stderr)
        return 1

    chosen = elf_files[0]
    output_elf.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(chosen, output_elf)

    print(f"[resolve-elf] selected: {chosen}")
    print(f"[resolve-elf] copied to: {output_elf}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
