# Firmware CI Pipeline — Handoff

**Status as of 2026-08-19.** The pipeline works end to end: the runner has the
toolchain, and both configurations compile on it. One loose end remains — the
terraform that provisions the toolchain is applied but **not committed**.

---

## What this is

`.github/workflows/build-firmware.yml` compiles both configurations of the
STM32F429 firmware (`make release` and `make debug`) through the root Makefile,
exactly as a developer does locally, and publishes the stamped
`SR_<config>_<hash>.{bin,hex,elf}` artifacts plus `firmware.map` and the build
log.

It runs on the **arm64 self-hosted fleet** (`runs-on: ["self-hosted", "ARM64"]`)
provisioned by the sibling repo `bwroast`, at
`terraform/gcp/core/ce/startup-img-runner.sh`. That is the only arm64 pool in
the org: one `t2a-standard-4` VM in `us-central1-a`, named `ci-a0-gh-instance`,
running **two** runner users. It is shared with the much longer device image
builds, which is why the workflow builds both configs in one job (a two-entry
matrix would occupy the entire fleet), caps parallelism at `nproc/2`, and sets
`cancel-in-progress`.

### The dependency that was missing

That host bakes in Go, Node, Python, protoc and grpcurl — but **no
`arm-none-eabi` cross-toolchain**. The build would have failed on the first
line. `Makefile.common` invokes `arm-none-eabi-gcc / -g++ / -objcopy / -size`
by bare name and installs nothing, which is the same contract every other
workflow on this fleet has: *the host owns the toolchain version.*

So the toolchain is installed by the provisioner, pinned as a terraform
variable, not installed from the workflow. The workflow's "Verify build
toolchain" step exists to say so out loud: if it fails, the **host** is out of
date and should be reprovisioned — patching around it with an install step
would silently build this firmware with a different compiler than the rest of
the fleet.

Not Debian's `gcc-arm-none-eabi`: trixie ships no `arm-none-eabi-g++` with a
matching target libstdc++, and this firmware is C++ (`-std=gnu++20`) linked
against `-lstdc++ -lsupc++`. It is Arm's own **aarch64-host tarball targeting
arm-none-eabi**, pinned at `15.2.rel1` to match what developers run locally
(`15.2.Rel1` in `--version`; `15.2.1` to `-dumpversion` — the download path uses
the lowercase `rel` spelling).

---

## Pending work

### Commit the terraform change in `bwroast`

The change is **applied and the host is rebooted** — the runner compiles the
firmware today — but the three files are still staged-and-uncommitted on `main`
in `bwroast/terraform/gcp/core/ce`:

| File | Change |
| --- | --- |
| `variables.tf` | new `arm_gnu_toolchain_version` (default `15.2.rel1`) |
| `ci0.tf` | passes it into the arm64 `templatefile` branch |
| `startup-img-runner.sh` | installs the toolchain to `/usr/local/arm-none-eabi`, adds it to the profile.d PATH, symlinks `arm-none-eabi-*` into `/usr/local/bin` |

Until they land, the pin lives in one working tree. The startup script
re-executes on **every boot**, so the next person to apply from a clean checkout
silently strips the toolchain off the host and every firmware build starts
failing at "Verify build toolchain".

The install is keyed on a stamp file (`/usr/local/arm-none-eabi/.bw-version`),
not on the compiler's own `--version`, so reboots after the first skip the
150 MB download and a version bump is an edit to `variables.tf` plus a reboot.

## Already done — no action needed

- **The runner is provisioned.** Terraform applied, `ci-a0-gh-instance`
  rebooted, `arm-none-eabi-gcc` 15.2.Rel1 present and in use.
- **`build-firmware.yml`** is committed on `gcc-transition-luis` (`283b6078`),
  with `17aca5ee` narrowing the push trigger to this branch while it is being
  validated — **restore the `sStaging` trigger before merging**.
- **`build_firmware_for_mender.yml` was deleted** in the same commit.
- **Runner group access** to the `firmware` repo is confirmed by the repo owner.
- **The case-sensitivity failures are fixed** — see below.

### The case-sensitivity failures

The runner's filesystem is case-sensitive; macOS is not. So
`#include "TempSensor.h"` opened `tempSensor.h` at a desk and stopped the build
on the runner. gcc reports **one** such include per run and gives up, which is
why this cost several push-wait-fail cycles rather than one fix.

Four remained and are fixed by matching the include to the file (not by
renaming files — renaming on a case-insensitive filesystem is its own hazard):
`V1TempSensor.h` in `adam.cpp` and `v1TempSensor.cpp`, `Units.h` in
`mcp960x.cpp`, `TempSensor.h` in `spi.cpp`.

Two things now keep it from coming back:

- **`Tools/build_scripts/check_include_case.py`** finds every mismatch in the
  tree at once, in about a second, without compiling. It runs in CI right after
  checkout — before the toolchain check — so a case typo fails in seconds with
  a line annotation on each offender instead of after a two-minute build. It
  only reports an include that names a file the tree really has under a
  different case, so vendored dead `#ifdef` branches (FreeRTOS's
  `deprecated_definitions.h` names three dozen ports that were never vendored)
  stay quiet.
- **`Tools/podman/`** now builds on a case-sensitive filesystem with the same
  compiler as CI:

  ```sh
  Tools/podman/buildCotainer.sh   # once, ~150MB toolchain download
  Tools/podman/runContainer.sh    # both configs, before pushing
  ```

  Note it does **not** bind-mount the work tree, deliberately: a bind mount of
  a macOS directory stays case-insensitive inside the container, so the build
  would pass locally and still fail on the runner — the exact bug it exists to
  catch. The tree is copied into the container's own filesystem instead, which
  also means artifacts stay in the container; use `make release` on your own
  machine when you need something to flash.

  The toolchain pin in `Tools/podman/Containerfile` and the one in `bwroast`'s
  `variables.tf` have to move together, or a build can be green locally and
  fail on the runner.

### Verification performed locally

- `make release` (~31 s) and `make -j4 release` (~8.5 s) both succeed under
  15.2.Rel1 — RAM 85.43 %, FLASH 11.12 %.
- The `15.2.rel1` aarch64 tarball URL resolves (149 029 088 B, sha256
  `d061559d…eb20c`). `15.1.rel1` 404s — the URL scheme is not stable across
  releases, hence the `curl -fsI` check documented in `variables.tf`.
- `terraform fmt` and `terraform validate` pass; the 13 template placeholders in
  `startup-img-runner.sh` match the 13 arguments passed from `ci0.tf` exactly.
- The install block was dry-run twice against a stand-in tarball
  (INSTALLED → SKIPPED) with the symlinks landing correctly.
- Every `run` block in the workflow passes `bash -n`, and the summary-table
  logic was run against real build output (Release 218 644 B flash /
  167 988 B RAM; Debug 214 608 B / 167 964 B).

---

## Things worth knowing before editing this workflow

- **Keep the steps rootless.** The runner users on that host have passwordless
  sudo (the device image builds need root) and share the `github-ci-sa` service
  account. A workflow edit on any branch runs on a machine where root is one
  `sudo` away. Nothing in this build needs it.
- **`fetch-depth: 0` with `fetch-tags: true` is load-bearing.**
  `Tools/build_scripts/pre_build.py` stamps `version.inc` from
  `git describe --long`; on a shallow clone the version string silently degrades
  from `BW_RC-<semver>-<hash>` to a bare hash.
- The build is still warning-heavy during the gcc transition (~16.7 k warnings
  per config). The logs are uploaded and the counts land in the job summary, so
  the number is visible per-run and can be driven down — see
  `Docs/gcc-transition.md` and `Docs/warnings.md`.
