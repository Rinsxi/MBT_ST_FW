#!/usr/bin/env python3
"""Pre-build hook for firmware build pipeline."""

from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

# Maps the Makefile BUILD_CONFIG to the BWCONFIG tag stamped into version.inc.
# Release candidates are cut from the Release config; everything else (Debug,
# UNKNOWN, ...) is stamped as a DEV build.
BWCONFIG_BY_BUILD_CONFIG = {
    "Release": "RC",
}
DEFAULT_BWCONFIG = "DEV"


def clean_old_artifacts(
    build_dir: Path, board_name: str, build_config: str, product_name: str
) -> None:
    # Current stamp is <product>_<config>_<hash>; the other patterns sweep
    # stale artifacts from earlier naming schemes.
    patterns = (
        f"{product_name}_{build_config}_*",
        f"{build_config}_*",
        f"{board_name}_{build_config}_*",
    )
    for pattern in patterns:
        for ext in ("elf", "hex", "bin"):
            for f in build_dir.glob(f"{pattern}.{ext}"):
                f.unlink()
                print(f"[pre-build] removed {f.name}")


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


def compute_git_version(repo_root: Path) -> str:
    describe = run_git(
        ["describe", "--always", "--dirty=+", "--abbrev=10", "--long"], repo_root
    )
    if not describe:
        return "nogit"
    # describe looks like "<tag>-<count>-g<hash>[+]"; keep only the hash (+ dirty suffix).
    match = re.search(r"-g([0-9a-f]+\+?)$", describe)
    return match.group(1) if match else describe


def read_semantic_version(repo_root: Path) -> str:
    version_file = repo_root / "VERSION"
    if version_file.exists():
        return version_file.read_text().strip()
    return "0.0.0"


def update_version_inc(
    repo_root: Path, board_name: str, build_config: str
) -> None:
    bwconfig = BWCONFIG_BY_BUILD_CONFIG.get(build_config, DEFAULT_BWCONFIG)
    rfw_str = f"RFW-{bwconfig}"
    semantic_version = read_semantic_version(repo_root)
    git_version = compute_git_version(repo_root)

    if bwconfig == "RC":
        ver_str = f"BW_{bwconfig}-{semantic_version}-{git_version}"
    else:
        # Debug builds churn too fast for a semantic version to be meaningful;
        # the short git hash alone is enough to identify the build.
        ver_str = f"{bwconfig}-{git_version}"

    git_tool_version = run_git(["version"], repo_root)

    contents = (
        "// version.inc\n"
        "// Build generated file DO NOT EDIT!\n"
        "// Auto-generated for GCC build\n"
        "//\n"
        f"// Version BW-{ver_str}\n"
        "//\n"
        f"// {git_tool_version}\n"
        "//\n"
        f'#define BWCONFIG          "{bwconfig}"\n'
        f'#define RFW_STR           "{rfw_str}"\n'
        f'#define SEMANTIC_VERSION  "{semantic_version}"\n'
        f'#define GIT_VERSION       "{git_version}"\n'
        f'#define VER_STR           "{ver_str}"\n'
    )

    version_inc = repo_root / board_name / "User" / "include" / "version.inc"
    version_inc.parent.mkdir(parents=True, exist_ok=True)
    # Only touch the file (and its mtime) when the stamp actually changes,
    # otherwise make sees a newer version.inc on every build and recompiles
    # every source that depends on it.
    if version_inc.exists() and version_inc.read_text() == contents:
        print(f"[pre-build] {version_inc} unchanged ({ver_str})")
        return

    version_inc.write_text(contents)
    print(f"[pre-build] wrote {version_inc} ({ver_str})")


def main() -> int:
    build_dir = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else Path.cwd()
    board_name = sys.argv[2] if len(sys.argv) > 2 else "unknown_board"
    build_config = sys.argv[3] if len(sys.argv) > 3 else "UNKNOWN"
    target_base = sys.argv[4] if len(sys.argv) > 4 else "firmware"
    product_name = sys.argv[5] if len(sys.argv) > 5 else "SR"

    print(
        f"[pre-build] dir={build_dir} board={board_name} "
        f"config={build_config} target={target_base} product={product_name}"
    )
    clean_old_artifacts(build_dir, board_name, build_config, product_name)
    update_version_inc(resolve_repo_root(build_dir), board_name, build_config)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
