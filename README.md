# Case West Recomp Forward

Play **Dead Rising 2: Case West** (Capcom / Blue Castle Games, 2010), the Xbox 360 exclusive
epilogue to Dead Rising 2, as a native program on Windows, Mac, Linux and the Steam Deck. Chuck
Greene and Frank West break into the Phenotrans facility.

[wivi514](https://github.com/wivi514) made the
[original port](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp), which ended at
v1.1.2. Recomp Forward picks it up from there, to make it smoother, more stable and easier to use.

**[Download](../../releases)** · **[How to install](docs/install.md)** · **[Controls and help](docs/playing.md)** · **[What's new](CHANGELOG.md)**

**Version 1.7.1 is a pre-release: a test version, for Windows, Mac, Linux and the Steam Deck.** Nobody has
played it from start to finish yet, and it may have bugs that the original v1.1.2 does not, so
[keep a copy of your saves](docs/install.md#saves-and-settings). If it does not work for you, use the
[original v1.1.2](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp/releases).

**No game data is included**: you need your own copy. This project is not affiliated with, or
endorsed by, Capcom or Microsoft.

## What Recomp Forward adds

We focus a lot on the **macOS version**, for Apple Silicon. Most improvements are on every system.
Many come from [Case Zero Recomp Forward](https://github.com/pmarcus93/CaseZeroRecompForward), our
version of the prologue.

### Speed and smoothness

- **Less work for your computer.** The game needs less processor time, and the scene is drawn once
  per frame instead of twice.
- **Even motion.** Frames are timed to your screen, and the frame cap offers only rates it can show
  evenly.
- **Shorter hitches**, for example when you leave a level for the main menu.

### Menus and tools

- **A new launcher and settings menu**, the same settings in both, with a mouse, keyboard or
  controller.
- **A guided install**: choose your game package or drop it on the window.
- **A performance panel** (F6): only the frame rate, the frame rate with a live graph, or everything,
  with CPU and GPU load, memory and heat.

### Controllers

- **PlayStation and Nintendo Switch Pro button icons** in the game's prompts, next to the Xbox ones.
- **A quick camera** option, for frame rates below 60 fps.

### Fixes

- The game no longer freezes in crowds on Apple Silicon.
- The world is no longer stretched on ultrawide and 16:10 screens, and ultrawide cutscenes show the
  whole height of every shot.
- Some objects, such as the binder boxes in the first maintenance room, no longer flicker.
- Textures from places you have left no longer pile up in graphics memory.

[CHANGELOG.md](CHANGELOG.md) has everything, with measurements.

## From the original port

The **whole single-player game**, start to finish, with the Xbox 360's own audio, is wivi514's work.
So are 60 fps, ultrawide and 16:10 support, subtitles in six languages, and keyboard and mouse
controls, including the photo camera. If it made your day,
[sponsor wivi514](https://github.com/sponsors/wivi514).

It is not an emulator: the game's code was translated ahead of time with
[XenonRecomp](https://github.com/hedge-dev/XenonRecomp) and
[XenosRecomp](https://github.com/hedge-dev/XenosRecomp), and runs on a purpose-built engine with a
Vulkan renderer.

## Good to know

- **No online play**, and no plans for it. For online co-op, use the original v1.1.2 through the
  [XenonLive launcher](https://github.com/wivi514/XenonLive_Launcher).
- **Small picture differences** remain, and some AMD GPUs can show a black square during loading
  screens and cutscenes. None stop you playing ([known issues](docs/playing.md#known-issues)).

## More

- [Building it yourself](docs/building.md), and [lessons for porting other Xbox 360 games](docs/gotchas.md)
- [What came from Case Zero Recomp Forward](docs/imported-fixes.md), with measurements

## Credits and licensing

- **[wivi514](https://github.com/wivi514)**: the original port and its documentation.
- **[pmarcus93](https://github.com/pmarcus93)**: everything after v1.1.2.
- **[hedge-dev](https://github.com/hedge-dev)**: XenonRecomp and XenosRecomp, and UnleashedRecomp,
  which proved the approach. No GPL code is copied.

This repository's own code is under **PolyForm Noncommercial 1.0.0** ([LICENSE](LICENSE)), which
allows non-commercial forks. `THIRD_PARTY.md`, in every download, lists the other components and
their licenses. Dead Rising 2: Case West is © Capcom Co., Ltd.
