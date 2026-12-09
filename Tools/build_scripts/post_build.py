#!/usr/bin/env python3
"""Post-build hook to stamp firmware artifacts with board/config/git state."""

from __future__ import annotations

import subprocess
import sys
import shutil
from pathlib import Path


def run_git(args: list[str], cwd: Path) -> str:
    try:
        result = subprocess.run(
            ["git", *args],
            cwd=str(cwd),
            check=True,
            capture_output=True,
            text=True,
        )
        return result.stdout.strip()
    except (subprocess.CalledProcessError, FileNotFoundError):
        return ""


def resolve_repo_root(build_dir: Path) -> Path:
    top = run_git(["rev-parse", "--show-toplevel"], build_dir)
    return Path(top) if top else build_dir


def compute_git_stamp(repo_root: Path) -> tuple[str, str]:
    commit_hash = run_git(["rev-parse", "--short", "HEAD"], repo_root) or "nogit"
    dirty = run_git(["status", "--porcelain", "--untracked-files=no"], repo_root)
    dirty_suffix = "+" if dirty else ""
    return commit_hash, dirty_suffix


def stamp_artifact(build_dir: Path, source_name: str, stamped_name: str) -> None:
    src = build_dir / source_name
    dst = build_dir / stamped_name

    if not src.exists():
        print(f"[post-build] skipped missing {src}")
        return

    src.replace(dst)
    shutil.copy2(dst, build_dir / source_name)
    print(f"[post-build] wrote {dst}")


def main() -> int:
    build_dir = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path.cwd()
    board_name = sys.argv[2] if len(sys.argv) > 2 else "unknown_board"
    build_config = sys.argv[3] if len(sys.argv) > 3 else "UNKNOWN"
    target_base = sys.argv[4] if len(sys.argv) > 4 else "firmware"
    product_name = sys.argv[5] if len(sys.argv) > 5 else "SR"

    repo_root = resolve_repo_root(build_dir)
    commit_hash, dirty_suffix = compute_git_stamp(repo_root)

    # board_name is the source directory name, not a product name; the stamp
    # uses PRODUCT_NAME from the Makefile (SR = Shop Roaster) instead.
    stamped_base = f"{product_name}_{build_config}_{commit_hash}{dirty_suffix}"
    stamp_artifact(build_dir, f"{target_base}.elf", f"{stamped_base}.elf")
    stamp_artifact(build_dir, f"{target_base}.hex", f"{stamped_base}.hex")
    stamp_artifact(build_dir, f"{target_base}.bin", f"{stamped_base}.bin")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
