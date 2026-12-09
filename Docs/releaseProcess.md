# 🚀 Firmware Release Process

### 1. Preparation & Branching

* **Create a GitHub Issue:** Open an issue in the `bwroast/firmware` repo titled `[RELEASE] X.XX.XX`, e.g. [#127](https://github.com/bwroast/firmware/issues/127).
* **Create a Topic Branch:** Create a branch on your fork using the following naming convention:
* `sStaging.releaseX.XX.XX`
* *Example:* `hugo-quiroz:sStaging.release6.13.1`



### 2. Versioning

* **Update Version in IAR:** Open IAR and navigate to:
`Tools > Configure Custom Argument Variables`
Update the **Version.BWVersion** value to your release number.
* **Generate Release Notes:** Create `Docs/release-notes/SR-vX.XX.XX.md`
summarizing the changes in this release. Review the commit/PR history
since the last release tag to compile the list:
`git log SR-vX.XX.XX..HEAD --oneline`
Group entries under headers relevant to the release
(e.g. `## New Features`, `## Bug Fixes`, `## Reliability / Stability`,
`## Breaking Changes`), with a short bullet per change. Follow this
format:

```markdown
# Release Notes — Month Day, Year

## New Features
- Short description of the feature and why it was added.

## Bug Fixes
- Short description of the bug and the fix.

## Reliability / Stability
- Short description of the mitigation or hardening change.
```

* **Commit Change:** The version bump and the new release notes file
should be the **only** changes in this commit.

### 3. Pull Request (Staging)

* **Create PR:** Open a Pull Request from your **Topic Branch** → **sStaging**.
* **Approve & Merge:** Once approved by another reviewer, merge (or squash & merge) the PR into `sStaging`.
* **Add Git Tag:** Tag the resulting merge/squash-merge commit on `sStaging` using the format:
`SR-vX.XX.XX`

### 4. Update Release Candidate

Once `sStaging` is updated, you must sync `sReleaseCandidate`.

* **Rebase (required for the tag to carry):** `sReleaseCandidate` must be **rebased** onto `sStaging` and pushed — a merge PR will not carry the tagged commit through cleanly.

### 5. Compilation

* **Switch Configuration:** In IAR, select the **RC_S** build configuration.
* **Compile:** Ensure your local branch is tracking the latest `sReleaseCandidate` or `sStaging` before building.

### 6. GitHub Release

* **Draft Release:** Go to the GitHub Repo → **Releases** → **Draft a new release**.
* **Select Tag:** Choose the tag you created in Step 3.
* **Release Notes:** Use the "Generate release notes" button for a summary of changes, or reference previous releases for specific formatting.
* **Upload Binaries:** Navigate to:
`embedded-fw-st-drum/Nucleo-144-FrankenBeta/Cube/EWARM/RC_S/Exe`
* **Required Files:** Upload the `.bin`, `.txt`, and `.json` files.

### 7. Notification

* **Publish:** Finalize the release on GitHub.
* **QA Handover:** Post the release link in the `#qa-testing` channel and tag the testing team to begin verification.