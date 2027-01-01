# RecompLauncher support

[RecompLauncher](https://github.com/elripalda/RecompLauncher) is another project's launcher. It
installs console ports from their GitHub releases, sets them up from the player's own copy of the
game and keeps them up to date. It learns how from **`recomplauncher.json`**, which our packagers
put in every download. The file in the repository is not read; only the one in a release is.

Its rules are in its [developer guide](https://github.com/elripalda/RecompLauncher/blob/main/docs/DEVELOPERS.md).
Any launcher may read the same file. The support was imported from Case Zero (`imported-fixes.md` §74).

**This has not been run in RecompLauncher yet.** What was checked is under State, at the end.

## What the runtime does for it

| what | effect |
|---|---|
| `--prepare --game=FILE` | the first-run setup with no window (`runtime/host/prepare.cpp`) |
| `--play` | starts the game without our launcher; a failed start still shows a window |
| `RECOMPLAUNCHER_DATA` | the one folder everything is written to (`HostPaths::LauncherData`) |

Without them, nothing changes for a player who does not use that launcher.

**The folder.** RecompLauncher moves, backs up and removes a game as one folder, so nothing may be
written outside it. `{data}` in the file is `RECOMPLAUNCHER_DATA`:

```
{data}/assets/                 the unpacked game, the shaders, the generated menu files
{data}/saves/default/          the saves
{data}/saves/cw_settings.txt   the settings
{data}/saves/recomp_achievements.txt   the achievements earned so far
{data}/cache/                  the pipeline caches (left out of its backups)
{data}/xenonlive/captures/     F8/F9 bug reports
{data}/cw_runtime.log          the log
{data}/kbmap.txt               the player's own key map, if they make one
```

**`--prepare`** prints `progress 0.4 Text` lines on stdout and exits with 0 when the game is ready.
A wrong file prints `wrong-input game <reason>`, which sends the player back to that choice. It runs
again after every update, sometimes without `--game`, so it skips each step whose output is current.
The unpack writes `default.xex` last, so a setup stopped halfway is never taken for a finished one.

**The menus step needs the files a download has beside the program** (`kbm_chips`, `pad_chips`,
`vs_recipes.bin`). A program run straight from `runtime/build` with `RECOMPLAUNCHER_DATA` set does not
find them: it skips that step, prepares fewer shaders and still reports success.

**Why `--play` is an argument** and not implied by `RECOMPLAUNCHER=1`: that variable is also set when
the player skipped the setup, and then our own launcher is what installs the game.

## Achievements

`runtime/host/recomp_achievements.cpp` tells RecompLauncher which of the title's 12 achievements (ids
1 to 12) were earned, through its library (`runtime/thirdparty/rl_achievements`). It hides nothing and
draws nothing: the launcher shows the notification, and reads the names and scores from the player's copy.

- **Where they come from:** the title's own `XUserWriteAchievements` (`kernel/imports.cpp`).
- **One cannot be earned:** number 8, Double the Fun, needs online co-op, which this version does not have.
- **The title repeats itself.** It remembers what it wrote only until it exits: `sub_825956C8` looks in a
  list in memory that `sub_82595790` fills. After a restart an old achievement is written again when its
  condition is next checked. The launcher recognises an old one only in the first 10 seconds after a load,
  so a later one would count as Ranked. We keep the earned ids in `{data}/saves/recomp_achievements.txt`,
  and after a load a known one is sent as `earlier`.
- **Not covered:** a save from before this existed has no such record, so its old achievements can count as
  Ranked once, if the title writes them more than 10 seconds after the load.
- **A new game started from the slot list:** showing the list reads the save too, which counts as a load. So
  an achievement earned again in that new game is sent as `earlier`, not as new.
- **Casual, not Ranked:** a session with the debug menu, debug tunables, the live panel or its values, or
  scripted presses.
- **No catalogue id is sent.** The library does not need one, and Case West is not known to be listed.
- **Off** unless `RL_SESSION`, `RECOMPLAUNCHER_DATA` or `RL_ACH_TEST` is set.

To check it: `recomp_achievements_test`, or start the game with `RL_ACH_TEST=1`, which writes each message
to `rl_achievements_test.log` instead of a launcher.

## Default settings

A start with `RECOMPLAUNCHER_DATA` has defaults of its own (`Settings_UseLauncherDefaults`), because
that launcher is also a TV and handheld front end, where a 1280x720 window with no cap is a poor
first start. `--prepare` writes them when there is no settings file. A saved setting always wins, so
an update never changes one.

| setting | our own downloads | PC and Mac | Steam Deck |
|---|---|---|---|
| display mode | window | fullscreen (a Mac has one full screen, stored as borderless) | borderless |
| resolution | 1280x720 | 1920x1080 | 1280x800 |
| frame cap | off | 60 | 60 |
| VSync | off | on | on |
| MSAA | 2x | off | off |
| shadow bias | 0.25 | 1.00 (the game's own) | 1.00 |
| zombie detail | 1.0 | 1.0 | 1.0 |

The first column is not the Steam Deck download, which starts borderless at 1280x800.

They are in the runtime because the manifest's `new` block has one set for every system, and one
Linux download serves the Deck too. A Deck is recognised by its firmware's product name, `Jupiter`
or `Galileo`, or by Steam's `SteamDeck=1`. The manifest's `defaults` repeat the PC column, for the
settings page before the setup has run: change both together.

**MetalFX** has no row in its settings page, because the file cannot limit a row to one system. It is
in the in-game settings menu, off by default.

## System requirements

The manifest's `system` repeats what the README says, and nothing more: their guide forbids guessed
values. Processor (outside the Mac), memory and a recommended PC are left out because the README
states none. Change both together.

## Saves from before

A player who already has saves starts without them there, because the folder is a new one. Its rules
ask ports not to copy old saves by themselves. The README says how to do it by hand.

## Before it reaches players

- **It installs the latest full release, never a pre-release.** Case West 1.7.1 is a pre-release, so
  players there get this only from a release that is not marked as one.
- **Listing:** no Case West entry was found in its list of supported games on 2026-12-30. The repository
  owner has to submit it, after a release that carries the file. The README has no badge until then.

## Checking

```
python3 tools/check_recomplauncher.py                     # against our code; release_check.sh runs it
curl -sLo schema.json https://recomplauncher.com/schema/recomplauncher.json
python3 tools/check_recomplauncher.py --schema schema.json   # and against their format
```

To try a build before it is released: RecompLauncher, Settings, Developers, turn on Developer tools,
then **Add a build** and pick the unpacked download. Its Developer tab lists any problem.
Case Zero's `docs/recomplauncher.md` records what its own tests met there.

On each system, with a build that was not set up before:

1. The Developer tab shows no error.
2. A wrong file is refused with our message, and the real package sets up.
3. The settings page shows the defaults above, and a change there reaches the game.
4. Play goes straight to the game. A save made there loads after a restart.
5. An achievement earned in play appears there, and an old one does not count again after a restart.
6. Nothing new is outside the game's folder: no `Dead Rising 2 Case West` folder in the usual places
   (README, Saves and settings), nor a new pipeline cache.
7. Mac: the app opens with no security message. Do this one with a build that the launcher
   downloaded, because adding a folder does not test it.
8. Steam Deck: the settings page shows 1280 x 800, in desktop and in game mode.

## State (2026-12-30)

- **Mac, from a terminal and without a window:** `--prepare` set the game up from the real package,
  refused wrong files, and recovered from a setup that was killed during the unpack. `--play` then
  loaded a copied save into play, with everything written to the one folder. No achievement was earned
  in those runs; `recomp_achievements_test` covers what is sent. `imported-fixes.md` §74 has the details.
- **Not run:** RecompLauncher itself on any system, the packaged downloads, Windows, Linux and the Steam Deck.
