# Release notes: v1.6.1

**For the pre-release of 2026-12-30.** The body is the text below the first `---`; `tools/release_publish.sh` sends that
part to GitHub. This part is the internal record.

`VERSION` has no `-alpha` suffix, so `tools/release_publish.sh` does not mark this one as a pre-release by itself: do it on
the draft, with `gh release edit v1.6.1 --prerelease`, before publishing.

| artifact | machine | built from | gates | played by a person |
|---|---|---|---|---|
| macOS zip | M4 Pro Mac | the tag | `tools/release_build_macos.sh` | no |
| Windows zip | the same Mac, cross-built | the tag | `tools/release_build_windows_cross.sh`, under Wine | no |
| Linux tarball, AppImage | the same Mac, in Docker | the tag | `tools/release_build_linux.sh` | no |
| Steam Deck tarball | the same Mac, in Docker | the tag | `tools/release_build_linux.sh` | no |

---

**This is a test version, and the first one with a Windows download.** The Windows, Linux and Steam Deck versions pass automated checks, but nobody has played them yet. The Mac version has been played in short sessions during development, not from start to finish. Expect problems, and keep a copy of your saves. If it does not work for you, please open an issue and use the [original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases/tag/v1.1.2).

The number follows [Case Zero Recomp Forward](https://github.com/pmarcus93/CaseZeroRecompForward) 1.6.1, where many of these changes come from.

## What is new since v1.5.0-alpha.1

- **A Windows version.**
- **Ultrawide and 16:10 screens:** the world is no longer stretched, and the face of Chuck's watch has the right shape. On ultrawide screens, cutscenes fill the screen with the whole height of every shot. I have checked one cutscene, so please open an issue if another one looks wrong at the sides.
- **MetalFX upscaling on Mac**, for a sharper picture when the window is larger than the game's resolution. It is on at first, and you can turn it off under Display.
- With a frame cap on, the game should react sooner to the controller, mouse and keyboard. I have not measured the gain in this game.
- New setting: quick camera, off by default. Below 60 fps, the camera follows the stick as quickly as at 60.
- Zombie detail now starts at 1.0, the original game's level, instead of 2.0 (it was already 1.0 on the Steam Deck). If the game has already saved your settings, yours stays as it is.
- The performance panel (F6) has a new look. On Mac, it also shows when each frame really reached the screen, and whether late frames were down to the game, the graphics chip or the screen.
- New setting on Mac: Metal overlay, off by default. It shows Apple's own performance graph while you play.
- Fixed objects that flickered, such as the binder boxes on the top shelf of the first maintenance room.
- Fixed a memory error that in Case Zero could crash the game as the main menu loads, and then stop it from starting again. I have not seen that crash in Case West, but the same error was here. Saved shader data is replaced once, so the first start may be slower.

See the [changelog](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.6.1/CHANGELOG.md) for the full list.

**There is no online play.** For co-op, use the original v1.1.2 through the [XenonLive launcher](https://github.com/wivi514/XenonLive_Launcher).

## Downloads

| system | download |
|---|---|
| Windows 10 or later, 64-bit, **untested** | `CaseWestRecompForward-windows-x86_64.zip` |
| Mac, M1 or newer, macOS 15 or later | `CaseWestRecompForward-macos-arm64.zip` |
| Linux, 64-bit (Ubuntu 22.04 or newer, or equivalent), **untested** | `CaseWestRecompForward-linux-x86_64.AppImage` or `.tar.zst` |
| Steam Deck, **untested** | `CaseWestRecompForward-steamdeck-x86_64.tar.gz` |

**You need your own copy of the game**, as its Xbox 360 package. Unpack the download, open it and choose **Install the Game**, then **Play**. Macs need one extra step first: see [how to install](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.6.1/README.md#how-to-install).

**On Steam Deck** there is no launcher: follow the README inside the download to add your game package.

## Coming from an older version

Saves and settings carry over. Copy your [saves folder](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.6.1/README.md#saves-and-settings) somewhere safe first, then install the game again from your package.

**If you use a mod that adds zombie types**, the game can crash unless you set `CW_ZOMBIE_HEAP_GROWTH_MB=16`. The README in the download says how.

## If something goes wrong

Open an issue and attach `cw_runtime.log`, found beside the `assets` folder. For a picture problem, press **F9** when you see it: the last `[bugreport]` line in the log says where the files are.
