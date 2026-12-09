#!/bin/bash
# Builds the firmware the way CI builds it, before pushing.
#
#   Tools/podman/buildCotainer.sh    # once
#   Tools/podman/runContainer.sh     # both configs
#   Tools/podman/runContainer.sh debug
#
# WHY NOT BIND-MOUNT THE WORK TREE: a bind mount of a macOS directory keeps
# macOS's case-insensitivity inside the container, so `#include "TempSensor.h"`
# would still resolve to tempSensor.h and the build would pass here and fail on
# the Linux runner -- the exact bug this script exists to catch. The tree is
# copied into the container's own (case-sensitive) filesystem instead.
#
# The copy is one-way. Artifacts stay in the container and are gone when it
# exits; this checks whether the build is sound, it does not produce a binary
# to flash. Use `make release` on your own machine for that.
set -euo pipefail

REPO_ROOT=$(cd "$(dirname "$0")/../.." && pwd)
IMAGE=${IMAGE:-bw-firmware-ci:local}
CONFIGS=${*:-release debug}

if ! podman info >/dev/null 2>&1; then
  echo "error: podman is not responding." >&2
  echo "  macOS: podman machine start   (first time: podman machine init)" >&2
  echo "  Linux: check the podman installation" >&2
  exit 1
fi

# `podman image exists` is the purpose-built test: 0 if present, 1 if not.
if ! podman image exists "$IMAGE"; then
  echo "error: image $IMAGE not found -- run Tools/podman/buildCotainer.sh first" >&2
  exit 1
fi

# On macOS the source path has to sit inside a directory the podman machine
# shares, which by default means somewhere under $HOME. A checkout outside it
# mounts as empty and the build fails on a missing Makefile rather than on
# anything to do with the code.
case "$REPO_ROOT" in
  "$HOME"/*) ;;
  *) if [ "$(uname -s)" = "Darwin" ]; then
       echo "warning: $REPO_ROOT is outside \$HOME; the podman machine may not share it" >&2
     fi ;;
esac

# Uncommitted work is included on purpose: the point is to test what you are
# about to push, not what is already committed. Untracked build output under
# Release/ and Debug/ is dropped, because objects compiled by a different
# compiler on a different OS would otherwise be picked up as up to date.
#
# :ro,z relabels nothing but lets a SELinux host (Fedora, RHEL) read the mount;
# it is accepted and ignored where SELinux is not in play, macOS included.
podman run --rm -i \
  -v "$REPO_ROOT":/src:ro,z \
  -e CONFIGS="$CONFIGS" \
  "$IMAGE" bash -s <<'INNER'
set -euo pipefail

cp -a /src/. /work/
cd /work
# The copy is not the repo git owns, so git refuses to read it without this.
# pre_build.py needs `git describe` to stamp version.inc.
git config --global --add safe.directory /work
make clean >/dev/null 2>&1 || true

status=0
for cfg in $CONFIGS; do
  echo "===== make $cfg ====="
  if make -j"$(nproc)" "$cfg" > "/tmp/$cfg.log" 2>&1; then
    echo "PASS  ($(grep -c 'warning:' "/tmp/$cfg.log" || true) warnings)"
    grep -E '^ *(RAM|FLASH|CCMRAM):' "/tmp/$cfg.log" || true
  else
    echo "FAIL"
    grep -E 'error:|Error [0-9]' "/tmp/$cfg.log" | head -20
    status=1
  fi
done
exit $status
INNER
