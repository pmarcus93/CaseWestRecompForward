# Release notes: v1.7.2

**Not published yet.** A full release. The body is the text below the first `---`; `tools/release_publish.sh` sends that
part to GitHub. This part is the internal record.

| artifact | machine | built from | gates |
|---|---|---|---|
| Windows zip | | | |
| macOS zip | | | |
| Linux tarball, AppImage | | | |
| Steam Deck tarball | | | |

---

**Keep a copy of your saves.** If it does not work for you, please open an issue and use the [original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases/tag/v1.1.2).

The number follows [Case Zero Recomp Forward](https://github.com/pmarcus93/CaseZeroRecompForward) 1.7.2.

## What is new since v1.7.1

- Fixed: on ultrawide screens, the title screen was zoomed in and lost a quarter of its height. On 16:10 screens it lost its sides.
- Fixed: in cutscenes on ultrawide and 16:10 screens, objects and even heads popped in and out near the edges of the picture.

See the [changelog](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.7.2/CHANGELOG.md) for the details.

**There is no online play.** For co-op, use the original v1.1.2 through the [XenonLive launcher](https://github.com/wivi514/XenonLive_Launcher).

## Downloads

| system | download |
|---|---|
| Windows 10 or later, 64-bit | `CaseWestRecompForward-windows-x86_64.zip` |
| Mac, M1 or newer, macOS 15 or later | `CaseWestRecompForward-macos-arm64.zip` |
| Linux, 64-bit (Ubuntu 22.04 or newer, or equivalent) | `CaseWestRecompForward-linux-x86_64.AppImage` or `.tar.zst` |
| Steam Deck | `CaseWestRecompForward-steamdeck-x86_64.tar.gz` |

**You need your own copy of the game**, as its Xbox 360 package. Unpack the download, open it and choose **Install the Game**, then **Play**. Macs need one extra step first: see [how to install](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.7.2/docs/install.md).

**On Steam Deck** there is no launcher: follow the README inside the download to add your game package.

## Coming from an older version

Saves and settings carry over. Copy your [saves folder](https://github.com/pmarcus93/CaseWestRecompForward/blob/v1.7.2/docs/install.md#saves-and-settings) somewhere safe first, then install the game again from your package.

**If you use a mod that adds zombie types**, the game can crash unless you set `CW_ZOMBIE_HEAP_GROWTH_MB=16`. The README in the download says how.

## If something goes wrong

Open an issue and attach `cw_runtime.log`, found beside the `assets` folder. For a picture problem, press **F9** when you see it: the last `[bugreport]` line in the log says where the files are.
