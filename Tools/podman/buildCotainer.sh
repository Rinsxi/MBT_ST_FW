#!/bin/bash
# Builds the CI-equivalent image. Run once; rerun after a toolchain bump in
# Tools/podman/Containerfile. The toolchain download is ~150MB and is cached in
# the image layer, so runContainer.sh costs nothing extra afterwards.
set -euo pipefail

cd "$(dirname "$0")"

# On macOS podman runs the containers inside a Linux VM, and every podman
# command fails with a connection error until that VM is up. Say so plainly --
# the raw error names a socket, not the fix.
if ! podman info >/dev/null 2>&1; then
  echo "error: podman is not responding." >&2
  echo "  macOS: podman machine start   (first time: podman machine init)" >&2
  echo "  Linux: check the podman installation" >&2
  exit 1
fi

# This build pulls exactly one public image (debian:trixie-slim) and needs no
# registry credentials. Point podman at an empty auth file so it does not read
# ~/.docker/config.json, because podman honours the credential helpers it finds
# there: with a cloud registry helper configured (gcloud, ECR), an EXPIRED
# token makes podman fail an anonymous Docker Hub pull with "error getting
# credentials", which reads as a network problem and is not one.
AUTH_FILE=$(mktemp -t bw-firmware-auth)
trap 'rm -f "$AUTH_FILE"' EXIT
echo '{"auths":{}}' > "$AUTH_FILE"

# Podman reads Containerfile from this directory without being told.
podman build --authfile "$AUTH_FILE" -t bw-firmware-ci:local .
podman run --rm bw-firmware-ci:local arm-none-eabi-gcc --version | head -1
