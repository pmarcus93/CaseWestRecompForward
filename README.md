# Case West Recomp Forward

Play **Dead Rising 2: Case West** (Capcom / Blue Castle Games, 2010), the Xbox 360 exclusive
epilogue to Dead Rising 2, as a native program on Windows, Apple Silicon Macs, Linux and the
Steam Deck. Chuck Greene and Frank West break into the Phenotrans facility.

This is not an emulator: the game's code was translated ahead of time with
[XenonRecomp](https://github.com/hedge-dev/XenonRecomp) and
[XenosRecomp](https://github.com/hedge-dev/XenosRecomp), and runs on a purpose-built engine
with a Vulkan renderer.

**No game data is included**: you need your own copy. This project is not affiliated with, or
endorsed by, Capcom or Microsoft.

**Version 1.6.1 is a pre-release: a test version, for Windows, Mac, Linux and the Steam Deck.** Nobody has
played it from start to finish yet, and it may have bugs that the original v1.1.2 does not, so
[keep a copy of your saves](#saves-and-settings). If it does not work for you, use the
[original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases).

## Features

The **whole single-player game**, start to finish, with the Xbox 360's own audio, plus:

- **A new settings menu**, the same in the launcher and in the game. Change resolution, frame cap,
  shadows, anti-aliasing, field of view and more, with a mouse, keyboard or controller. In the game
  it is under **Help & Options**, then **Visuals**.
- **Even motion** at 60 fps or any other cap your screen can show evenly.
- **A performance panel** you can turn on in the settings menu or with **F6**: a live frame graph,
  CPU and GPU load, memory and heat.
- **More detail at a distance.** Zombie Detail can show zombies in full detail from further away
  than the Xbox did, and Shadow Bias keeps thin shadows that the original lost.
- **Ultrawide and 16:10 screens.** On 21:9, raise Field of View: the original view was made
  for 16:9.
- **Subtitles** in English, French, Italian, Spanish, Japanese or Korean.
- **A guided install** in the launcher.

### Made for the Mac

- **The freeze on Apple Silicon is fixed.** In a crowded test level, v1.1.2 froze or crashed in 9 of
  15 runs, and the fixed game in none of 10.
- **A sharp picture** at full Retina resolution, in the launcher and in the game.
- **MetalFX upscaling.** Pick a lower resolution and Apple's MetalFX fills the window with a sharper
  picture than plain stretching.
- **About half the processor time** to send a frame to the graphics chip.

[CHANGELOG.md](CHANGELOG.md) has everything that is new since v1.1.2.

### Controls

- **PlayStation, Xbox and Nintendo Switch Pro controllers**, each with its own button icons in the
  game's prompts. The game recognizes the one you connect, or you can choose the layout in the
  settings menu. Buttons work by position, so on a Nintendo controller B confirms and A goes back.
  The How to Play picture still shows an Xbox 360 controller.
- **Other controllers** that SDL recognizes work too, and vibration is supported.
- **Keyboard and mouse**, with the Dead Rising 2 PC scheme: WASD to move, mouse to look,
  left-click attack, right-click aim, Space jump, E to use or pick up, Tab for the map, 1/3 to
  cycle items, arrow keys for the d-pad. Prompts follow whichever you touched last.
- **The photo camera on a keyboard**: hold right-click, press 2 or 3 to raise the camera, left-click
  to take the picture, and use 1/3 or the mouse wheel to zoom.

You can also change the keys with a `kbmap.txt` file beside the `assets` folder.
[The default map](runtime/cpu/kbm_default_map.h) shows the format.

## Where this comes from

**[wivi514](https://github.com/wivi514) made this port**, and nearly everything you see on
screen is their work. The
[original project](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp) ended at
v1.1.2 in October 2026. If it made your day, [sponsor wivi514](https://github.com/sponsors/wivi514).

Case West Recomp Forward continues from there, bringing over the work done in
[Case Zero Recomp Forward](https://github.com/pmarcus93/CaseZeroRecompForward),
which continues wivi514's
[port of the prologue](https://github.com/wivi514/Dead_Rising_2_Case_Zero_Xenon_Recomp).
[docs/imported-fixes.md](docs/imported-fixes.md) has the full list, with measurements.

## How to install

You need:

- your copy of the game as its Xbox 360 package, one file of about 1.2 GB with no extension;
- a GPU and driver with **Vulkan 1.3** (the Mac app brings its own);
- about 3 GB of free space.

On the console's storage, the package is at
`Content/0000000000000000/58410B00/000D0000/<a long string of letters and numbers>`.

### 1. Download and unpack

Get the file for your system from the [Releases](../../releases) page and unpack it anywhere.

| system | file |
|---|---|
| Windows 10 or later, 64-bit, **untested** | `CaseWestRecompForward-windows-x86_64.zip` |
| Mac, M1 or newer, macOS 15 or later | `CaseWestRecompForward-macos-arm64.zip` |
| Linux, x86-64 (Ubuntu 22.04 or newer, or equivalent), **untested** | `CaseWestRecompForward-linux-x86_64.AppImage` or `.tar.zst` |
| Steam Deck, **untested** | `CaseWestRecompForward-steamdeck-x86_64.tar.gz` |

**Untested** means that nobody has played it yet, on any machine. It passes automated checks, which
cannot see the picture, hear the sound or use a controller. If it does not work for you, please
[open an issue](../../issues) and use the
[original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases).

### 2. Open it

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

### 3. Install the game and play

1. In the launcher, choose **INSTALL THE GAME** and pick your game package, or drag it onto the
   window.
2. When it says **GAME INSTALLED**, choose **PLAY**.

The first start takes a little longer, while the game is unpacked and prepared. On a Mac,
the window can stay black for a minute or more.

### Saves and settings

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

## If something goes wrong

The `README.md` in the download has a troubleshooting section. To report a bug, open an
[issue](../../issues) and attach `cw_runtime.log`, which is beside the `assets` folder. For a
picture problem, press **F9** when you see it and attach the files it saves. The log says where
they are, on its last `[bugreport]` line.

Known issues, none of which stop you playing:

- Some spots are shaded slightly differently than on the Xbox.
- On some AMD GPUs, a black square can appear in the middle of the screen during loading screens
  and cutscenes. Switch to another window and back to clear it.

## Online play

**There are no plans to implement online functionality in this project**, so Join Co-op Game,
Friends, Leaderboards and Achievements are not in this version's main and pause menus. For online
co-op, use the original v1.1.2 through the [XenonLive launcher](https://github.com/wivi514/XenonLive_Launcher).

## Debug menu (optional)

The game still carries its developers' own menu. Start the game with `--debug-menu`, then press
**F4** for the menu, or **F2** at the title screen to jump to any case or mission. In the menu,
Up/Down moves, Enter uses, Left/Right changes a value and F4 closes.

- **Linux:** run `./cw_runtime --debug-menu` in a terminal.
- **Mac:** in Terminal, from the game folder, run
  `./CaseWestRecompForward.app/Contents/MacOS/cw_runtime --debug-menu`.

Some entries do nothing, and a few can leave the game in a strange state. Back up a save you care
about first.

## For developers and other porters

A build needs your own game package, and sibling checkouts of the patched recompilers and of
XenonLive ([patches/README.md](patches/README.md)). After unpacking the game and generating `ppc/`
as [CLAUDE.md](CLAUDE.md) says:

```
cmake -S runtime -B runtime/build -G Ninja
cmake --build runtime/build
./runtime/build/cw_runtime --smoke
```

- [Faster builds](docs/build-speed.md): install `ccache`, and unchanged code is not compiled again.
- [Windows](docs/windows-build.md): the build, on a Mac, Linux or Windows, and one command that builds
  every version on a Mac. Nobody has played the Windows version yet.
- [docs/backport-case-zero-forward.md](docs/backport-case-zero-forward.md): what is planned for this
  version, and what is left out.
- [docs/gotchas.md](docs/gotchas.md): where to start if you are porting a *different* Xbox 360 game
  with the same tools.
- [docs/xenia-capture-analysis.md](docs/xenia-capture-analysis.md): the numbered findings about this
  game.

## Credits and licensing

- **[wivi514](https://github.com/wivi514)**: the original port and its documentation.
- **[pmarcus93](https://github.com/pmarcus93)**: everything after v1.1.2.
- **[hedge-dev](https://github.com/hedge-dev)**: XenonRecomp and XenosRecomp, and UnleashedRecomp,
  which proved the approach. No GPL code is copied.

This repository's own code is under **PolyForm Noncommercial 1.0.0** ([LICENSE](LICENSE)), which
allows non-commercial forks. `THIRD_PARTY.md`, in every download, lists the other components and
their licenses. Dead Rising 2: Case West is © Capcom Co., Ltd.
