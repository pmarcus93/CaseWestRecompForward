# Making a release of Case West Recomp Forward

The steps, in order. `release-github-plan.md` is the original port's plan and record: read it for why
a gate exists, and this for what to do. Case Zero's
[guide](https://github.com/pmarcus93/CaseZeroRecompForward/blob/master/docs/releasing.md) has more
background, and the scripts are the same.

1. Move the changelog's entries under `## [X.Y.Z] - YYYY-MM-DD`, set `VERSION`, and write
   `docs/release-notes-vX.Y.Z.md`. The text below its first `---` becomes the GitHub page.
2. Check the player-facing docs for claims this release makes stale: `README.md`, `docs/install.md`,
   `docs/playing.md`, `docs/recomplauncher.md`, and `tools/release/README.md` and `README.steamdeck.md`,
   which go inside the downloads. Look for defaults, known issues, and whether it is a pre-release.
3. Merge to `master`, run `tools/release_check.sh --untagged`, then tag `vX.Y.Z` and push the tag.
4. Build from the tag: `tools/release_build_all.sh` builds all five files on an Apple Silicon Mac with
   Docker Desktop, and gathers them in `dist-release/`.
5. Play each file. The gates have no graphics card, no sound and no controller.
6. `tools/release_publish.sh dist-release` writes `SHA256SUMS` and opens a **draft**. Read it on GitHub.
   Do not use `gh release create` by hand: inside a fork, `gh` picks the original repository.
7. Scan the files (below), then press Publish.

A published version is never rebuilt in place: raise the last number.

## Scan the files before pressing Publish

Upload each archive, and `cw_runtime.exe` by itself, to [VirusTotal](https://www.virustotal.com). It
shares what it gets with antivirus companies, so upload only what is about to be public. Compare the
SHA-256 on the report with `SHA256SUMS`: it is the only sure sign of which file a report is about.

- No detections: publish.
- One engine, with a name that ends in `!ml`: a machine learning guess, not a match with known
  malware. Case Zero v1.5.1's AppImage got one from Microsoft alone, 1 of 60 (2026-12-28). Scan the
  parts separately to see which one causes it, then change the build or publish with a line about it
  in the release notes.
- Several engines, or a name that is not a guess: do not publish. Check the build machine and the
  bundled libraries first.
