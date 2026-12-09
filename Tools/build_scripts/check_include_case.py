#!/usr/bin/env python3
"""Report #include directives whose case does not match the file on disk.

macOS is case-insensitive, so `#include "TempSensor.h"` opens tempSensor.h on a
developer's machine and stops the build on the Linux CI runner. The compiler
reports one such include per run and gives up, which turns a handful of typos
into a handful of push-wait-fail cycles. This finds all of them at once, in
about a second, without compiling anything.

An include is only reported when the SAME path exists in the tree under a
different case. Anything that matches nothing is left alone: system headers,
and dead #ifdef branches in vendored code (FreeRTOS's deprecated_definitions.h
names three dozen ports that were never vendored here) would otherwise drown
the real findings.

Exits 1 if there is anything to fix.
"""

import os
import re
import subprocess
import sys

SOURCE_EXTS = (".c", ".cpp", ".cc", ".h", ".hpp", ".inc", ".s", ".S")
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^">]+)[">]')


def main() -> int:
    root = subprocess.run(
        ["git", "rev-parse", "--show-toplevel"],
        capture_output=True, text=True, check=True,
    ).stdout.strip()

    tracked = subprocess.run(
        ["git", "ls-files"], cwd=root,
        capture_output=True, text=True, check=True,
    ).stdout.split("\n")
    tracked = [f for f in tracked if f]
    by_lower = {f.lower(): f for f in tracked}

    # Includes resolve either against the including file's own directory or
    # against one of the -I roots in Makefile.common. Rather than reproduce that
    # search path, match on the tail: an include of "a/b.h" is satisfied by any
    # tracked path ending in "/a/b.h". Suffixes are precomputed lowercased, so a
    # lookup gives the real spelling to compare against.
    by_lower_suffix = {}
    for path in tracked:
        parts = path.split("/")
        for i in range(len(parts)):
            by_lower_suffix.setdefault("/".join(parts[i:]).lower(), set()).add(path)

    tracked_set = set(tracked)

    def resolve(including_file: str, included: str):
        """(real tracked path this include reaches, whether the case matches).

        Returns (None, True) when the include names nothing in the tree.
        """
        # A relative include (../ff.h) is anchored to the including file, so it
        # is compared as a resolved path rather than as a suffix.
        if ".." in included.split("/"):
            joined = os.path.normpath(
                os.path.join(os.path.dirname(including_file), included))
            actual = by_lower.get(joined.lower())
            return actual, (joined in tracked_set)
        candidates = by_lower_suffix.get(included.lower())
        if not candidates:
            return None, True
        exact = any(c == included or c.endswith("/" + included) for c in candidates)
        return sorted(candidates)[0], exact

    problems = []
    for path in tracked:
        if not path.endswith(SOURCE_EXTS):
            continue
        with open(os.path.join(root, path), encoding="utf-8", errors="replace") as fh:
            lines = fh.read().split("\n")
        for lineno, line in enumerate(lines, 1):
            match = INCLUDE_RE.match(line)
            if not match:
                continue
            included = match.group(1)
            actual, case_ok = resolve(path, included)
            if actual is None or case_ok:
                continue          # system header, not vendored, or already fine
            problems.append((path, lineno, included, actual))

    for path, lineno, included, actual in problems:
        # Rendered as an annotation on the offending line when run in Actions.
        print(f"::error file={path},line={lineno}::"
              f'#include "{included}" does not match {actual} -- '
              f"builds on macOS, fails on Linux")
        print(f"{path}:{lineno}: #include \"{included}\"  ->  {actual}",
              file=sys.stderr)

    if problems:
        print(f"\n{len(problems)} case-mismatched include(s)", file=sys.stderr)
        return 1
    print("include case: OK", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
