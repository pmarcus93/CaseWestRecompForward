# Release notes: v1.7.0

**A pre-release.** The body is the text below the first `---`; `tools/release_publish.sh` sends that part to GitHub.
This part is the internal record. The script does not mark this version as a pre-release by itself: do it on the draft,
with `gh release edit v1.7.0 --draft --prerelease`.

| artifact | machine | built from | gates | played by a person |
|---|---|---|---|---|
| macOS zip | M4 Pro Mac | | | |
| Windows zip | | | | |
| Linux tarball, AppImage | | | | |
| Steam Deck tarball | | | | |

---

**This is a pre-release, for testing.** Expect problems, and keep a copy of your saves. If it does not work for you, please open an issue and use the [original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases/tag/v1.1.2).

The number follows [Case Zero Recomp Forward](https://github.com/pmarcus93/CaseZeroRecompForward) 1.7.0, where many of these changes come from.

## What is new since v1.6.1

- A frame cap now keeps exact step with the screen. Before, the delay grew slowly and then dropped back, about every two minutes at 72 fps on a 144 Hz screen.
- With more than one screen, the launcher opens on the one under the mouse pointer, and the game opens on the one the launcher was on.
- On Mac, with a frame cap on, the game reacts sooner, because it prepares two frames ahead instead of three. A Mac that cannot hold its cap may run slightly slower.
- On Mac, MetalFX upscaling is off by default again, because it could make crowds uneven. If your settings were already saved, yours stays as it is: turn it off if crowds stutter.
- Fixed on Mac: X (Square) on a controller could do nothing after a click on **Play** in the launcher, or after a click back into the game from another app, until the next click.
- Fixed on Mac: the game's window jumped down when its title bar was clicked.
- The game is ready for [RecompLauncher](https://recomplauncher.com), with achievements, but I have not tried it there yet. RecompLauncher installs only full releases, so it will not offer this one.
- New icon: two people on a cliff at dusk.

See the [changelog](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.7.0/CHANGELOG.md) for the details.

**There is no online play.** For co-op, use the original v1.1.2 through the [XenonLive launcher](https://github.com/wivi514/XenonLive_Launcher).

## Downloads

| system | download |
|---|---|
| Windows 10 or later, 64-bit | `CaseWestRecompForward-windows-x86_64.zip` |
| Mac, M1 or newer, macOS 15 or later | `CaseWestRecompForward-macos-arm64.zip` |
| Linux, 64-bit (Ubuntu 22.04 or newer, or equivalent) | `CaseWestRecompForward-linux-x86_64.AppImage` or `.tar.zst` |
| Steam Deck | `CaseWestRecompForward-steamdeck-x86_64.tar.gz` |

**You need your own copy of the game**, as its Xbox 360 package. Unpack the download, open it and choose **Install the Game**, then **Play**. Macs need one extra step first: see [how to install](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.7.0/docs/install.md).

**On Steam Deck** there is no launcher: follow the README inside the download to add your game package.

## Coming from an older version

Saves and settings carry over. Copy your [saves folder](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.7.0/docs/install.md#saves-and-settings) somewhere safe first, then install the game again from your package.

**If you use a mod that adds zombie types**, the game can crash unless you set `CW_ZOMBIE_HEAP_GROWTH_MB=16`. The README in the download says how.

## If something goes wrong

Open an issue and attach `cw_runtime.log`, found beside the `assets` folder. For a picture problem, press **F9** when you see it: the last `[bugreport]` line in the log says where the files are.
