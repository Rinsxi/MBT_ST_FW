# Build the Firmware Locally in Podman

Use this before you push. It builds the firmware the same way CI builds it.
It finds errors that your Mac cannot find.

## Why You Need This

macOS ignores letter case in file names. Linux does not.

Your Mac opens the file `tempSensor.h` when the code asks for `TempSensor.h`.
The CI runner uses Linux. Linux does not find the file. The build stops.

The compiler reports only one bad `#include` in each run. It then stops. If
your code has four bad includes, you need four pushes to find them all. Each
push takes about two minutes.

Podman runs Linux. Podman finds all the errors before you push.

## Prerequisites

Install Podman:

```sh
brew install podman
```

Podman needs a Linux virtual machine on macOS. Create it one time:

```sh
podman machine init
podman machine start
```

Then check that Podman answers:

```sh
podman info
```

Start the machine again after you restart your Mac:

```sh
podman machine start
```

## Step 1: Build the Image (One Time)

```sh
Tools/podman/buildCotainer.sh
```

This command creates a Linux image. The image contains the same compiler that
CI uses: Arm GNU Toolchain 15.2.rel1.

The command downloads about 150 MB. It takes about one minute.

Run this command again only when the toolchain version changes in
`Tools/podman/Containerfile`.

## Step 2: Build the Firmware

```sh
Tools/podman/runContainer.sh
```

This command builds both configurations: Release and Debug.

To build only one configuration:

```sh
Tools/podman/runContainer.sh debug
```

## Read the Result

A good build prints this:

```
===== make release =====
PASS  (16691 warnings)
          CCMRAM:           0 B        64 KB      0.00%
             RAM:      167960 B       192 KB     85.43%
           FLASH:      218644 B      1920 KB     11.12%
```

A bad build prints `FAIL` and the first errors:

```
===== make release =====
FAIL
../Nucleo-144-FrankenBeta/User/source/adam.cpp:11:10: fatal error: V1TempSensor.h: No such file or directory
```

The script exits with code 0 after a good build. It exits with code 1 after a
bad build.

The build prints many warnings today. This is normal during the GCC
transition. See `Docs/gcc-transition.md` and `Docs/warnings.md`. Warnings do
not stop the build. Only errors stop the build.

## Fix a File Name Error

The example above shows a case error. The code asks for `V1TempSensor.h`. The
real file is `v1TempSensor.h`.

**Change the `#include` line. Do not rename the file.**

A rename is risky on macOS. Git can miss a change of letter case only. The
file names in this repository start with a small letter, such as
`tempSensor.h` and `units.h`.

## Find All Case Errors Fast

The Podman build takes about twenty seconds. This check takes about one second:

```sh
python3 Tools/build_scripts/check_include_case.py
```

The script reads every `#include` line. It reports each name that does not
match the real file. It reports all of them at the same time. It does not
compile the code.

CI runs this same script after the checkout step. A case error stops the job
in a few seconds.

Run this script first. Run the Podman build after you fix the errors it finds.

## Important Notes

### The Container Does Not Share Your Folder

The script copies your files into the container. It does not mount your folder
as the build directory.

This is deliberate. A mounted macOS folder keeps the macOS rules about letter
case. The build would pass in the container and still fail on the CI runner.
The copy uses the Linux filesystem, so the case rules are correct.

### The Build Files Stay in the Container

The container deletes the `.elf`, `.hex` and `.bin` files when it stops.

This build only answers one question: is the code correct for Linux? To get a
file for the board, build on your Mac:

```sh
make release
```

### The Container Builds Your Current Files

The copy includes files that you did not commit. This is correct. You want to
test the code that you will push.

### Keep the Two Toolchain Versions Equal

Two files name the compiler version:

| File | Repository |
| --- | --- |
| `Tools/podman/Containerfile` | `bwroast/firmware` |
| `terraform/gcp/core/ce/variables.tf` | `bwroast/bwroast` |

Change both files in the same change. If the versions are different, a build
can pass on your machine and fail on the CI runner.

## Problems

### `error: image bw-firmware-ci:local not found`

Run Step 1 first.

### `error getting credentials` or a message about `gcloud auth login`

Podman reads the Docker configuration file `~/.docker/config.json`. That file
can name a credential helper for a cloud registry, such as Google or AWS. If
the token for that helper is expired, Podman fails. It fails even when the
image is public and needs no login.

`Tools/podman/buildCotainer.sh` avoids this problem. It uses an empty
credential file, because this build needs only one public image.

If you see this error from another Podman command, refresh your login:

```sh
gcloud auth login
```

### The Build Is Very Slow

Check the architecture of your machine:

```sh
uname -m
```

`arm64` is correct for an Apple Silicon Mac. The container then runs at full
speed. Podman uses emulation on other machines, and emulation is slow.

### `podman: command not found`

Install Podman. See Prerequisites.

### `error: podman is not responding`

The Linux virtual machine is not running. Start it:

```sh
podman machine start
```

## Related Documents

- `Docs/ciPipelineHandoff.md` — how the CI pipeline works and how the runner
  gets the compiler.
- `Docs/buildConfiguration.md` — the Release and Debug configurations.
