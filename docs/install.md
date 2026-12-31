# Installing Case West Recomp Forward

You need:

- your copy of the game as its Xbox 360 package, one file of about 1.2 GB with no extension;
- a GPU and driver with **Vulkan 1.3** (the Mac app brings its own);
- about 3 GB of free space.

On the console's storage, the package is at
`Content/0000000000000000/58410B00/000D0000/<a long string of letters and numbers>`.

## 1. Download and unpack

Get the file for your system from the
[Releases](https://github.com/pmarcus93/CaseWestRecompForward/releases) page and unpack it anywhere.

| system | file |
|---|---|
| Windows 10 or later, 64-bit | `CaseWestRecompForward-windows-x86_64.zip` |
| Mac, M1 or newer, macOS 15 or later | `CaseWestRecompForward-macos-arm64.zip` |
| Linux, x86-64 (Ubuntu 22.04 or newer, or equivalent) | `CaseWestRecompForward-linux-x86_64.AppImage` or `.tar.zst` |
| Steam Deck | `CaseWestRecompForward-steamdeck-x86_64.tar.gz` |

If it does not work for you, please
[open an issue](https://github.com/pmarcus93/CaseWestRecompForward/issues) and use the
[original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases).

## 2. Open it

**Mac:** Apple has not notarized the app, so macOS blocks it until you do this once:

1. Open **Terminal**, type `xattr -dr com.apple.quarantine` and a space.
2. Drag the unpacked `CaseWestRecompForward` folder onto the Terminal window and press Enter.
   It prints nothing when it works.
3. Open `CaseWestRecompForward.app`. Always keep it in the same folder as `assets`.

**Windows:** open `cw_runtime.exe`. If Windows says it protected your PC, choose **More info**,
then **Run anyway**.

**Linux:** allow the AppImage to run (`chmod +x` on the file), then open it. From the `.tar.zst`,
open `cw_runtime`.

**Steam Deck:** there is no launcher. Follow the README inside the download instead of step 3.

## 3. Install the game and play

1. In the launcher, choose **INSTALL THE GAME** and pick your game package, or drag it onto the
   window.
2. When it says **GAME INSTALLED**, choose **PLAY**.

The first start takes a little longer, while the game is unpacked and prepared. On a Mac,
the window can stay black for a minute or more.

## Saves and settings

They live outside the game folder, so you can delete or replace it freely:

- Windows: `Saved Games\Dead Rising 2 Case West\`, next to your Documents folder
- Mac: `~/Library/Application Support/Dead Rising 2 Case West/`
- Linux and Steam Deck: `~/.local/share/Dead Rising 2 Case West/`

**Using [RecompLauncher](https://recomplauncher.com)?** It keeps everything in the game's own folder
instead, under `recompdata`. To bring your saves, close the game and copy the `default` folder from
the place above into `recompdata/saves/`.

**Coming from v1.1.2?** They carry over by themselves. Copy the folder above somewhere safe first,
because this is a test version, and install the game again from your package.

**Using a mod that adds zombie types?** The game can crash unless you set
`CW_ZOMBIE_HEAP_GROWTH_MB=16`. The README in the download says how to set it.

If something does not work, see [troubleshooting and bug reports](playing.md#if-something-goes-wrong).
