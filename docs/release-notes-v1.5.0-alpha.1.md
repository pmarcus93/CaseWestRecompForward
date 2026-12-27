# Release notes: v1.5.0-alpha.1

**Draft, not published.** The body is the text below the first `---`. This part is the internal record, filled in as
each file is built.

| artifact | machine | built from | gates | played by a person |
|---|---|---|---|---|
| macOS zip | M4 Pro, macOS 27.3 | rebuild from the tag | trial build of `7a98773`: starts, own driver only, 30 fps at the title | owed |
| Windows zip | | | | |
| Linux tarball, AppImage | | | | |
| Steam Deck tarball | | | | |

Before publishing:

- Add a download row for each other system that is built, and correct "only for Macs" and the changelog's introduction.
- Date the section in `CHANGELOG.md`.
- Point the README's install steps at this release, and say there how to report a problem.
- Turn on GitHub Issues, or change the last section below.
- Try moving the `assets` folder over from v1.1.2. If it works, say so under "Coming from v1.1.2".
- Correct the text with what the playthrough shows.

---

**This is the first test version of Case West Recomp Forward**, which continues [wivi514's port](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp) from v1.1.2. It has had many short automated tests on one Mac, but nobody has played it from start to finish yet. Expect problems, and keep a copy of your saves.

## What is new since v1.1.2

- **The freeze on Apple Silicon Macs is fixed.** In a crowded test level, v1.1.2 froze or crashed in 9 of 15 runs, and this version in none of 10.
- **Smoother play:** even frame times with VSync and a frame cap, shorter hitches, and less work for your processor and graphics chip.
- **One settings menu**, the same in the launcher and in the game, for mouse, keyboard or controller.
- **PlayStation and Nintendo buttons** in the menus and the game's prompts.
- **A sharp picture on Macs**, in the launcher and in the game.
- **Texture fixes**, for objects that showed another object's picture.
- **A performance panel.** Press F6 to see it.

See the [changelog](https://github.com/pmarcus93/Dead_Rising_2_Case_West_Xenon_Recomp/blob/v1.5.0-alpha.1/CHANGELOG.md) for the full list.

**There is no online play.** For co-op, use the original v1.1.2 through the [XenonLive launcher](https://github.com/wivi514/XenonLive_Launcher).

## Download

| system | download |
|---|---|
| Mac, M1 or newer, macOS 15 or later | `CaseWestRecompForward-macos-arm64.zip` |

This version is only for Macs. On Windows, Linux and the Steam Deck, use the [original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases/tag/v1.1.2) for now.

**You need your own copy of the game**, as its Xbox 360 package.

1. Unpack the download.
2. Open **Terminal**, type `xattr -dr com.apple.quarantine` and a space, drag the `CaseWestRecompForward` folder onto the window and press Enter. macOS blocks the app without this, because Apple has not notarized it.
3. Open `CaseWestRecompForward.app`, choose **Install the Game** and pick your package. Then choose **Play**.

The first start of a new version can stay black for a minute or more.

## Coming from v1.1.2

This version uses the same saves and settings. Copy `~/Library/Application Support/Dead Rising 2 Case West` somewhere safe before you start. Install the game again from your package, as above.

**If you use a mod that adds zombie types**, the game can crash unless you start it from Terminal, in the game folder, with this line:

```
CW_ZOMBIE_HEAP_GROWTH_MB=16 ./CaseWestRecompForward.app/Contents/MacOS/cw_runtime
```

## If something goes wrong

Open an issue and attach `cw_runtime.log`, found beside the `assets` folder. For a picture problem, press **F9** when you see it: the last `[bugreport]` line in the log says where the files are.
