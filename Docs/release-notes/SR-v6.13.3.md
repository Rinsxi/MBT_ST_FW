# Release Notes — August 31, 2026

## New Features
- Combo board clock support (RFW-1107): the system clock now starts
  correctly on Combo boards. Crystal configuration is gated on the
  detected board config, with an internal-oscillator (HSI) fallback
  that is reported if the external crystal fails to start. (#174)

## Bug Fixes
- Hot test no longer gets stuck in cooling: since a hot test runs with
  an empty drum, the cool cycle now ends at the bean-cooling-rise
  timeout instead of entering Cool In Drum, and the "cooling in drum
  completed" service event is not raised during hot tests. (#191)
- Tray Full and Tray Missing alarms no longer block roast progression
  during hot tests, and the Drum Empty alarm is suppressed since a hot
  test intentionally roasts an empty drum. (#191)
- alarmCache: fixed a heap overrun, a mismatched `delete[]`, and
  off-by-one range checks. (#178)

## Build & CI
- Added a GCC toolchain build (Makefile, linker script, build scripts,
  and a Podman container image), with CI workflows that build a GCC
  binary on each commit and name artifacts by short commit hash.
  (#180)
- Fixed `version.sh` dirty detection, fallback version, and artifact
  naming. (#188)
- Added a CI check for include-path case mismatches and pruned unused
  CMSIS template files. (#180)

## Documentation
- The release process now includes generating a release-notes file for
  each release. (#193)

## Notes
- GH-169 (keep integrator through heater overtemp cutoff, #172) was
  merged and reverted within this window — no net change in this
  release.
