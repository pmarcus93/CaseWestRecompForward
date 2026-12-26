# Drawing the tiled scene once (`CW_PM4_TILE_ONCE`)

**State (2026-12-26): imported from Case Zero, OFF by default. No Case West frame has been
checked yet.** The default stays 0 until whole dumped frames, Bink movies included, pass
`tools/pm4_tile_replay_diff.py --check`.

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
| `CW_PM4_TILE_ONCE` unset or `0` | once per tile, the default | `CW_PM4_TILE_ONCE=0 (the default)` |
| `=1` | once, at full width | `CW_PM4_TILE_ONCE=1`, then `tile-once: first scene drawn once at frame N` |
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

* **Off by default.** Case Zero's default is on.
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

* `tools/pm4_tile_replay_diff_test.py`: 13 made-up frames. 3 must not fail and 10 must, one per rule.
* The state machine of `pm4.cpp`, compiled alone with made-up scenes: first scene per tile, then
  once; bands never commit; a foreign buffer, a third tile and a changing clear turn it off.
* `crowd_bench.py`: four saved runs score as before. A `tile-once` run is scored when its arms
  differ and refused when they do not.

## Owed

30 fps cap, one run at a time. `CW_PM4_TILE_ONCE` must be off while dumping.

1. **Dumps:** crowd, title and menus, Case 2-1 with `809_monitors.bik`, and the New Game intro
   `800a_intro.bik`. `--check` must exit 0 on each. Exit 2 means nothing in it was tiled.
2. **The change on:** the same places with `CW_PM4_TILE_ONCE=1`. `unexpected` must be 0.
3. **The picture:** `CW_PM4_TILE_ONCE=80` on a paused scene, with F9 in both arms, comparing the
   `snap` files. The pause menu hides the scene in the presented frame. Repeat with poison 1 and 2,
   which must differ.
4. **Speed:** `tools/crowd_bench.py tile-once`, uncapped, with the owner's approval.
