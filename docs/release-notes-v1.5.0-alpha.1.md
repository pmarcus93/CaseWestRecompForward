# Release notes: v1.5.0-alpha.1

**For the release of 2026-12-27.** The body is the text below the first `---`. This part is the internal record, filled in as
each file is built.

| artifact | machine | built from | gates | played by a person |
|---|---|---|---|---|
| macOS zip | M4 Pro, macOS 27.3 | the tag | see `docs/imported-fixes.md` §51 and §55 | owed |
| Windows zip | not in this release | | | |
| Linux tarball, AppImage | the same Mac, Docker | the tag | `tools/release_build_linux.sh` | owed |
| Steam Deck tarball | the same Mac, Docker | the tag | `tools/release_build_linux.sh` | owed |

Released before a playthrough by a person, and the text says so. Not tried: moving the `assets` folder over from
v1.1.2, so the text says to install the game again.

---

**This is the first test version of Case West Recomp Forward**, which continues [wivi514's port](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp) from v1.1.2. It has had many short automated tests on one Mac, but nobody has played it from start to finish yet. **The Linux and Steam Deck versions are untested:** they pass automated checks, but nobody has played them on any machine. If one does not work for you, please open an issue and use the original v1.1.2. Expect problems, and keep a copy of your saves.

## What is new since v1.1.2

- **The freeze on Apple Silicon Macs is fixed.** In a crowded test level, v1.1.2 froze or crashed in 9 of 15 runs, and this version in none of 10.
- **Smoother play:** even frame times with VSync and a frame cap, and shorter hitches. In a zombie fight, the game's two main threads need about 15% less processor time (measured on an M4 Pro).
- **Better use of memory:** textures from places you have left no longer pile up, and the game has more room to load its world. This could prevent crashes and slowdowns in long sessions.
- **One settings menu**, the same in the launcher and in the game, for mouse, keyboard or controller.
- **PlayStation and Nintendo buttons** in the menus and the game's prompts.
- **PlayStation controllers should vibrate over Bluetooth**, not only over USB. Nobody has tried this yet, so tell us if it works.
- **A sharp picture on Macs**, in the launcher and in the game.
- **Texture fixes**, for objects that showed another object's picture.
- **A performance panel.** Press F6 to see it.

See the [changelog](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.5.0-alpha.1/CHANGELOG.md) for the full list.

**There is no online play.** For co-op, use the original v1.1.2 through the [XenonLive launcher](https://github.com/wivi514/XenonLive_Launcher).

## Download

| system | download |
|---|---|
| Mac, M1 or newer, macOS 15 or later | `CaseWestRecompForward-macos-arm64.zip` |
| Linux, 64-bit (Ubuntu 22.04 or newer, or equivalent), **untested** | `CaseWestRecompForward-linux-x86_64.AppImage` or `.tar.zst` |
| Steam Deck, **untested** | `CaseWestRecompForward-steamdeck-x86_64.tar.gz` |

Windows follows in a later version. Until then, use the [original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases/tag/v1.1.2).

**You need your own copy of the game**, as its Xbox 360 package.

**On a Mac:**

1. Unpack the download.
2. Open **Terminal**, type `xattr -dr com.apple.quarantine` and a space, drag the `CaseWestRecompForward` folder onto the window and press Enter. macOS blocks the app without this, because Apple has not notarized it.
3. Open `CaseWestRecompForward.app`, choose **Install the Game** and pick your package. Then choose **Play**.

**On Linux:** allow the AppImage to run (`chmod +x` on the file) and open it, or unpack the `.tar.zst` and open `cw_runtime`. Then choose **Install the Game**, pick your package and choose **Play**.

**On a Steam Deck** there is no launcher: follow the README inside the download to add your game package.

The first start of a new version can take a while. On a Mac, the window can stay black for a minute or more.

## Coming from v1.1.2

This version uses the same saves and settings. Before you start, copy this folder somewhere safe:

- Mac: `~/Library/Application Support/Dead Rising 2 Case West`
- Linux and Steam Deck: `~/.local/share/Dead Rising 2 Case West`

Install the game again from your package, as above.

**On a Mac, you now need macOS 15 or later.** v1.1.2 worked on macOS 13.

**If you use a mod that adds zombie types**, the game can crash unless you set `CW_ZOMBIE_HEAP_GROWTH_MB=16`. On Linux and the Steam Deck, add it as a line in `cw_defaults.env`, next to `cw_runtime`; with the AppImage, set it in the terminal you start the game from. On a Mac, start the game from Terminal, in the game folder, with this line:

```
CW_ZOMBIE_HEAP_GROWTH_MB=16 ./CaseWestRecompForward.app/Contents/MacOS/cw_runtime
```

## If something goes wrong

Open an issue and attach `cw_runtime.log`, found beside the `assets` folder. For a picture problem, press **F9** when you see it: the last `[bugreport]` line in the log says where the files are.
