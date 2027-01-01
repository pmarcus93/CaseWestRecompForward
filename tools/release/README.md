# Case West Recomp Forward

This project continues
[wivi514's original port](https://github.com/wivi514/Dead_Rising_2_Case_West_Xenon_Recomp),
which ended at v1.1.2. The number starts at 1.5.0 to follow Case Zero Recomp Forward. A
new version may have bugs that v1.1.2 does not, so keep a copy of your saves.

This is a native port of the Xbox 360 XBLA title *Dead Rising 2: Case West*
(Capcom / Blue Castle Games, 2010), produced by static recompilation. It is not an
emulator: the game's code was translated ahead of time and runs directly on your CPU,
with the Xbox 360's GPU commands translated to Vulkan.

**This build ships no game data.** You supply your own copy of the game, and the first
run turns it into everything else it needs.

**The single-player game is playable start to finish** and should look right in nearly all
places. There are no online features: no co-op, leaderboards or achievements. Started from
RecompLauncher, the game does report its achievements to it.

## Requirements

* An x86-64 PC (Windows 10+ or Linux) with a working **Vulkan** driver (on Linux: if
  `vulkaninfo` works, you are fine), or an Apple Silicon Mac on macOS 15 or later.
* Your own copy of the **Dead Rising 2: Case West** XBLA package (title ID `58410B00`).
  It is one file of about 1.2 GB with no extension.
* **Keyboard/mouse or a controller — both are first-class.** The keyboard uses the
  Dead Rising 2 PC scheme (WASD + mouse look, left-click attack, right-click aim,
  Space jump, E use; a `kbmap.txt` in this folder, beside `assets`, changes it;
  [this page](https://github.com/pmarcus93/CaseWestRecompForward/blob/master/docs/keyboard-map.md)
  says how). PlayStation, Xbox and Nintendo Switch Pro controllers
  get their own button icons, and any other controller SDL recognises works too. On-screen
  prompts switch between keys and buttons depending on which device you touched last.

## Quick start

1. **On a Mac, once, before the first start:** open Terminal, type
   `xattr -dr com.apple.quarantine` and a space, drag this folder onto the Terminal window and
   press Enter. Apple has not notarised the app, and without this macOS blocks it or hides its
   `assets` folder from it. Always keep the app and `assets` in the same folder.
2. Open `cw_runtime.exe` on Windows, `CaseWestRecompForward.app` on a Mac, or run
   `./cw_runtime` on Linux. If Windows says it protected your PC, choose **More info**, then
   **Run anyway**: the program is not signed. The **launcher** opens. Choose **INSTALL THE GAME** and pick your
   package file, or drag it (or a folder it is in) onto the window. Putting it in
   `assets/package/` by hand works too. Then pick your settings and press PLAY.
3. The first run sets everything up, once, with progress shown as it goes:
   * unpacks the package (~1.2 GB in, ~1.2 GB out),
   * prepares the game's shaders from its own disc data (pixel shaders, and the
     vertex shaders through `vs_recipes.bin`),
   * generates the key-prompt assets from your own game data,
   * builds the graphics pipelines in the background while the game starts, so
     the first session plays like the second. A place no one has recorded yet may
     still translate a shader on the fly (a fraction of a second, in the
     background; the log says `first-sight translation` when it happens).
4. Subsequent launches skip all of that and start straight into the game.

Settings (resolution, display mode, shadows, anti-aliasing) are in the in-game
settings menu (Help & Options → Visuals). Your save games and settings live
**outside this folder**, so reinstalling or deleting the game can never touch them:

* Windows: `Saved Games\Dead Rising 2 Case West\` (next to your Documents folder)
* Linux: `~/.local/share/Dead Rising 2 Case West/`
* Mac: `~/Library/Application Support/Dead Rising 2 Case West/`

A build that finds saves in the old in-folder location (`assets/save/`) copies them
over automatically on its first launch and leaves the originals as a backup.

## If something is missing

The runtime refuses to start with a message that says what is missing, where it goes,
and what produces it — a black screen is never the intended failure. If it starts but
misbehaves, read on.

## Troubleshooting

Everything in capitals below is an environment variable, set for one run from a terminal
opened in this folder:

* Linux: `CW_FPS_CAP=30 ./cw_runtime`
* Mac: `CW_FPS_CAP=30 ./CaseWestRecompForward.app/Contents/MacOS/cw_runtime`
* Windows (Command Prompt): `set CW_FPS_CAP=30`, then `cw_runtime.exe`

On Windows and Linux you can also add them to `cw_defaults.env`, next to the executable, one
per line. The environment overrides it. Do not edit that file on a Mac: it is inside the app,
and changing it breaks the app's signature.

**Mods that add zombie types** can crash the game unless you set `CW_ZOMBIE_HEAP_GROWTH_MB=16`,
which gives them more memory. Set it in one of the ways above.

**Wrong-looking or missing graphics** — try these one at a time, in this order, and
if one fixes it, please report that along with your GPU and driver:

| variable | what it bisects |
|---|---|
| `CW_VK_MSAA=1` | turns anti-aliasing off (2x is the default) |
| `CW_VK_NO_PAR_RECORD=1` | records GPU commands on one thread instead of several |
| `CW_VK_NO_DEFERRED_CLEAR=1` | turns off deferred scoped clears |
| `CW_NO_KB_PROMPTS=1` | restores the pad button art on prompts |
| `CW_VK_VALIDATION=1` | runs the Vulkan validation layer and prints what it finds |

**Stutter in the first minutes of a session** is mostly shader/pipeline warm-up and
fades as the caches fill. It should be far milder from the second launch on. If it
never fades: `CW_VK_NO_PREWARM=1` disables the pipeline pre-warm as a test.

**Performance**: lower the resolution first, in the launcher or the in-game settings; it
helps most in crowds. On a Mac, you can turn on MetalFX to upscale the picture to the window.
A lower frame cap gives a steadier picture than one your machine cannot hold. Press **F6** for
the frame rate, again to add the frame graph, and again for the full performance panel. Once
more turns it off.

**Sound**: `CW_NO_AUDIO_OUT=1` disables audio output entirely, `CW_NO_XMA_DECODE=1`
disables the decoder — useful to tell a sound problem from a game problem when
reporting an issue.

**Starting over**: delete `assets/game/` and/or `assets/shader_spv/` and the first-run
steps run again — your saves are unaffected, they live in the saved-games location
above. Deleting THAT folder removes your saves and settings; the game never does this
itself.

**Reporting a bug from inside the game: press F9.** The game saves a report: the picture on
screen, the log for the 60 s before and 15 s after, and your machine (OS, CPU, GPU, driver,
settings). The last `[bugreport]` line of `cw_runtime.log` says which folder it is in. Open an
issue at <https://github.com/pmarcus93/CaseWestRecompForward/issues>, say what
happened, and attach those files. Nothing is sent by itself. F8 does the same with several
frames in a row, for something that moves. The oldest reports are deleted past 256 MB, and
`CW_BUG_REPORTS=0` turns the keys off.

**A log of everything** is written to `cw_runtime.log` next to the game folder's
`assets/` (for the AppImage: next to the `.AppImage` file), and the previous run's log
is kept as `cw_runtime.log.1`. When reporting a problem, attach that file. To describe
your machine — OS, GPU, driver, which Vulkan features it has, which display driver the
window uses — run `cw_runtime --diag` (Windows: `cw_runtime.exe --diag` from a command
prompt; Mac: `./CaseWestRecompForward.app/Contents/MacOS/cw_runtime --diag`): it prints one line per fact, writes the same to `cw_diag.txt`, and exits.
Paste both into the issue. Say what you SAW — "closed after the progress bar", "black
window", "slow" — rather than "didn't work"; the log usually says the rest.

## Debug menu (optional)

The retail game still carries the developers' own menu, and this build can switch it
back on: **F4** opens it, and **F2** opens the DebugJump screen, which warps straight
to any case or mission from the title menu. It is off by default, so F4 does nothing
until you turn it on. Three ways, all equivalent:

**A second shortcut — easiest if you want both.** Right-click `cw_runtime.exe` →
**Send to** → **Desktop (create shortcut)**. Right-click the shortcut →
**Properties**, and add a space and `--debug-menu` at the end of **Target**:

```
"C:\Games\Case West\cw_runtime.exe" --debug-menu
```

Now the original icon starts the game normally and this one starts it with the menu,
from the same install. On Linux and Mac, run it from a terminal in this folder:
`./cw_runtime --debug-menu`, or
`./CaseWestRecompForward.app/Contents/MacOS/cw_runtime --debug-menu`.

**Permanently (Windows and Linux).** Open `cw_defaults.env` beside the executable in a text editor and add:

```
CW_DEBUG_MENU=1
```

Note that Windows hides known file extensions, so the file may appear as just
`cw_defaults` — right-click it and choose **Open with** → **Notepad**. If you use
*Save As* rather than *Save*, set "Save as type" to **All Files** so it is not
renamed to `cw_defaults.env.txt`.

**Or as an environment variable**, `CW_DEBUG_MENU=1`. The flag beats the file and the
environment; the environment beats the file.

In the menu: **Up/Down** move, **Enter** uses, **Left/Right** changes a value, **F4**
closes. The game window must have keyboard focus. To check it took effect, look at the
first few lines of `cw_runtime.log` — the shortcut prints `[option] --debug-menu ...`
and the file prints `[defaults] CW_DEBUG_MENU=1 ...`.

This is leftover development scaffolding rather than something built for players:
some entries do nothing and a few can put the game in an odd state. Back up a save
you care about first.

## What is in this bundle

* `cw_runtime`, `cw_runtime.exe` or `CaseWestRecompForward.app` — the game: recompiled code plus the host runtime.
* `lib/` (Windows: beside the executable; Mac: inside the app) — bundled libraries (SDL2, an LGPL ffmpeg build for the 360's XMA audio, the
  DirectX Shader Compiler used to translate shaders). Licenses are alongside, and
  `THIRD_PARTY.md` lists everything with provenance.
* `kbm_chips/` — the keyboard prompt icons (this project's own art), composed into
  the game's menus at first run.
* `pad_chips/` — the PlayStation and Nintendo button icons (this project's own art).
* `tools/extract_stfs.py` — a reference unpacker; the runtime normally unpacks your
  package itself, this is for doing it by hand (`python3 tools/extract_stfs.py -h`).
* `cw_defaults.env` (Mac: inside the app) — default settings applied when not set in your environment.

On Windows and Linux the Vulkan loader is deliberately *not* bundled: your GPU driver
supplies it. A Mac has none, so the app carries its own, with MoltenVK, which runs Vulkan on
Apple's Metal.

## Legal

This project ships no game content and cannot supply any; it loads the package you
own. The recompilation and runtime are licensed PolyForm Noncommercial 1.0.0 (see
`LICENSE`); third-party components and their licenses are listed in `THIRD_PARTY.md`.
