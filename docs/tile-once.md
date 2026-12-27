# Drawing the tiled scene once (`CW_PM4_TILE_ONCE`)

**State (2026-12-26): imported from Case Zero, ON by default.** It passes its checks at AutoChuck, the
menus, Case 2-1, the New Game intro movie and the tutorial's zombie fight. In heavy views it takes about
20% off the GPU time and 4% off the uncapped frame time on an M4 Pro. `CW_PM4_TILE_ONCE=0` is the old
way, and the first thing to try when the right half of the picture is wrong.

## The idiom

The Xbox 360's EDRAM is 10 MB, too small for a 1280x720 colour and depth target at 2x MSAA.
D3D's *predicated tiling* records the scene once and has the ring run the same buffers once
per tile, under a different bin select:

    SELECT 80000003, buffer list      columns 0..640
    SELECT 0000000C, the SAME list    columns 640..1280
    SELECT FFFFFFFF                   the rest of the frame

Our EDRAM stand-in holds both tiles at their true screen position. So the second run walks,
records and transforms the whole scene again to fill pixels one wider scissor would cover.

## The change (`runtime/gpu/pm4.cpp`, `TileOnce`)

The first run executes with its scissor widened from `0..640` to `0..1280`. The second run is
not walked: the `SET_CONSTANT`s the first run skipped are applied in its place. Two things need
more. The right tile's clear is issued up front, because the console does it through the first
tile's last resolve. Rects in tile coordinates are drawn at both tile origins.

A scene is committed before its second run is in the ring, and checked as it goes. A mismatch
prints `UNEXPECTED` and turns the change off for the rest of the run, after one wrong frame.

## Switches

| variable | effect | log line |
|---|---|---|
| `CW_PM4_TILE_ONCE=0` | once per tile, the control | `CW_PM4_TILE_ONCE=0 (the control)` |
| unset or `=1` | once, at full width, the default | `CW_PM4_TILE_ONCE=1 (the default)`, then `tile-once: first scene drawn once at frame N` |
| `=N`, 2 or more | N swaps once, N swaps per tile | `ALTERNATING` |
| `CW_PM4_TILE_ONCE_POISON=1` | right tile cleared to the opposite depth and magenta | `the picture is WRONG on purpose` |
| `=2` | tile rects at the left origin only | the same |
| `=3` | right tile not cleared | the same |
| `CW_PM4_STREAM_DUMP=path` | writes whole frames of the packet stream | `stream dump: frame N written` |
| `CW_PM4_STREAM_DUMP_DRAWS`, `_FRAMES`, `_EVERY` | only after a frame of N draws (2500), how many (3), swaps between two (600) | |

`tile-once: N scenes drawn once (...), unexpected N` is the running total. `unexpected` must be 0.
`CW_PM4_TILE_ONCE` may also stand in `cw_defaults.env`.

## What Case West's own code shows

Found by instruction shape against Case Zero, then compared word for word. From these entry
points down three levels of calls, 80 functions are the same code. Only relocated addresses
differ.

| function | here | what it settles |
|---|---|---|
| set tiles | `sub_825BD760` | copies the title's rects into the device; one caller, `sub_8276C7F8` |
| BeginTiling | `sub_825BDAD0` | one caller, `0x82738470`; clears tile 0 with a rect |
| EndTiling | `sub_825BE278` | the ring's part of the replay |
| tile select | `sub_825C7CA0` | `3 << 2*tile`, plus bit 31 for tile 0: `80000003`, `0000000C`, `00000030` |
| extent patcher | `sub_825C7E30` | writes `bit31 \| 3 per overlapping tile` over a draw's bin mask |

**The tiles.** `sub_82492938` sets up the scene pass (0x2C) with constants read from this image:
640, 720 and 1280. It has three layouts, chosen by a display setting at run time:

| setting | layouts it builds |
|---|---|
| height 480 | none: no tiling |
| 3 | three bands of 1280x240, then two columns of 640x720, then untiled |
| other | two columns of 640x720, then untiled |

It then asks for layout 1 of the list, counting from 0. Which list is live cannot be read from the
image. Section 14 of `imported-fixes.md` measured one replay a frame, which fits two tiles and not
three.

## What differs from Case Zero

* **Bands are refused.** They start with the same two selects. Case Zero's rules accept them, skip
  the middle band and report 0 unexpected. Here a scene is drawn once only after a per-tile scene
  showed the 0..640 scissor, and each scene must show it again. A third tile is a mismatch.
* **The depth clear is 0.0, not 1.0.** `sub_8276C7F8` passes 0.0 and creates a D24FS8 target; Case
  Zero passes 1.0 and creates D24S8. The change reads both from the register, so it needs nothing.
  But Case Zero's poison 1 clears depth to 0, which would do nothing here, so it now uses the
  opposite of the real value.
* **`--check`.** Case Zero's diff prints a listing for a person to judge. `--check` gives a verdict
  from the rules, written apart from the code it checks.
* **A crowd frame is 2500 draws** in the dump and the bench, not 7000.

## What only dumped frames can show

1. The two-column layout is the live one, and movies, menus and cutscenes use it or no tiling.
2. The ring holds the selects and the same buffers, and nothing else.
3. The second run stores nothing, raises no interrupt and waits on no memory.
4. Only the window, the scissor and `RB_COPY_DEST_BASE` are set for the second tile alone.
5. The first run's registers plus those constants equal the second run's.
6. No scene draw has a scissor of its own that the driver cut at column 640.
7. The tile's resolve carries the clear values, and they hold from scene to scene.

## Checked without the game

* `tools/pm4_tile_replay_diff_test.py`: 17 made-up frames. 4 must not fail and 13 must.
* The state machine of `pm4.cpp`, compiled alone with made-up scenes: first scene per tile, then
  once; bands never commit; a foreign buffer, a third tile and a changing clear turn it off.
* `crowd_bench.py`: four saved runs score as before. A `tile-once` run is scored when its arms
  differ and refused when they do not.

## Measured in the game (2026-12-26, macOS, 30 fps cap, MSAA off)

**Recorded frames.** 115 tiled scenes pass `--check`: the crowd, the title and menus, Case 2-1 with
`809_monitors.bik`, and New Game with `800a_intro.bik`. Movie frames are tiled too, with no scene draws.
A quiet scene is one buffer; in play it is two to four, and the held-back constants are applied after
the last. The first version of `--check` compared registers after each buffer, so it failed 39 good
scenes. It now compares at the end of the scene and also fails when a draw would see another value.

**Drawn once.** Crowd, title, Case 2-1 and New Game with its intro movie, with `=1`: 0 unexpected, 0 clear changes, no faults. Only the
first scene of each run was drawn per tile, as intended.

**The picture.** Paused in the crowd area with `=80`, eight F9 captures, two per block. Two captures of
one arm are identical. Between the arms 2 of 921,600 pixels differ, by at most 3 of 255, all in the
left half. The depth buffer is identical. With poison 1 the right half is magenta and nearly every
pixel differs, so the comparison can fail.

**With zombies in view.** No capture of AutoChuck shows one, although its views reach 4,500 draws. What
those draws are has not been looked at. The tutorial (DebugJump, DOWN x3, without "ignore humans", cutscene
skipped) ends in a fight where the player is surrounded. Paused there three times with `=60`, comparing the
resolved scene image behind the pause menu, because the menu itself is animated:

* the depth buffer and the shadow atlas are identical at all three pauses;
* the brightness drifts by 1 level between any two captures, of the same way too;
* past that drift 2, 11 and 2 of 921,600 pixels differ between the two ways, by at most 12 of 255, and 0
  between captures of the same way.

Every scene drawn once at those pauses held one tile rect. Poison 2, which draws those rects at the left
origin only, changes 194,221 pixels by more than 8 at one of its three pauses, and by up to 163. So the
rule is needed here, and the comparison can see it fail.

The camera eases for a few seconds after a pause. Wait 4.5 s before the first capture.

## Speed (2026-12-26, M4 Pro, MoltenVK 1.4.2, uncapped, no window, MSAA off, AC power)

Three AutoChuck runs that alternate the two ways, one with 120-frame blocks and two with 56. Heavy
views only (2500 draws or more per tile; no zombies were seen in them), in ms per frame:

| run | switches | draws | GPU | packet walk | frame, mean | frame, 95% range of the change |
|---|---|---|---|---|---|---|
| 1 | 36 | 3221 -> 1847 | 3.72 -> 2.97 | 1.25 -> 0.83 | 4.50 -> 4.33 | -0.30 to -0.05 |
| 2 | 63 | 3347 -> 1900 | 3.75 -> 3.00 | 1.25 -> 0.84 | 4.98 -> 4.72 | -0.42 to -0.12 |
| 3 | 73 | 3332 -> 1901 | 3.72 -> 3.04 | 1.30 -> 0.85 | 4.95 -> 4.78 | -0.28 to -0.07 |

The frame gains less than the GPU does, because the GPU is not what limits it here: the wait for the
GPU is 0.0 ms in these views.

**These are not the bench's own scores.** `crowd_bench.py` refused runs 1 and 2, and scored run 3 as GPU
-0.57, walk -0.30, frame mean +0.01 and frame median +0.12. Two things make its method too coarse at
this speed. At 200 to 300 fps a heavy view lasts about as long as one block, so neighbouring
blocks show different views. And frame times land on whole milliseconds (93% within 0.1 ms in run 1),
so a median hides a small change. The table compares the frames just before and just after each switch
instead (6 dropped a side, then 18 or 14 used). That method was chosen after run 1. Its control, the same
comparison in the middle of a block where nothing switches, gives -0.07, -0.01 and -0.01 ms for the
frame, each with a 95% range that includes 0.

## Owed

30 fps cap, one run at a time. Set `CW_PM4_TILE_ONCE=0` while dumping.

1. **Speed with zombies in view.** The numbers above have none.
2. **The bench:** score a `tile-once` run at its switches, so that a fast machine is not refused.
