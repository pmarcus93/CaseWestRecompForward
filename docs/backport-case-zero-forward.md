# Backport plan: Case Zero Recomp Forward to Case West Recomp Forward

Written 2026-12-25. Branch: `backport/case-zero-forward`, from upstream `ba78bde` (v1.1.2 plus docs).
Nothing is ported yet: this is the plan, with the checks that were run to write it.

- **Source:** Case Zero Recomp Forward, `a1feb9d..5afe659` (2026-10-19 to 2026-12-24, v1.2.0 and
  v1.3.0). `a1feb9d` is where that fork left the original project, and Case West had already
  imported the original's applicable changes up to then (`imported-fixes.md` §15-§16). The list was
  extended through Case Zero v1.4.0-v1.5.0 on 2026-12-27, and through v1.5.1, v1.6.0 and `9782e37`
  on 2026-12-28.
- **Since then:** Case Zero's `master` moved on to `81aaec0` (#42 to #47, 2026-12-25), then to v1.6.0
  (`85b8050`, 2026-12-28). Those changes are placed below and marked with their commit. Work that is
  not on its `master` is not planned here.
- **Target:** this repository, to be released as **Case West Recomp Forward**.
- `#N` below is a pull request in `pmarcus93/CaseZeroRecompForward`.

## What was measured for this plan

| check | result | what it means |
|---|---|---|
| Trial three-way merge of the whole range, with `CZ_`→`CW_` renames | 60 shared files, 40 clean, **64 conflicts in 20 files** | The import method already used here still works. A clean merge has not been compiled |
| `runtime/gpu/vk_renderer.cpp` (about 7,900 diff lines) | 5 conflicts: 2 are the inert ray-tracing stubs, 3 the texture upload path | The biggest file is not the biggest risk |
| Guest addresses the fork newly depends on | All found here as unique 1.000 shape matches (table below) | No new reverse engineering for pacing, pump or frame caps |
| Case West recompiled with the current patched XenonRecomp | 0 `jump outside function`, **97 `ERROR:` lines, 96 functions, every one a config override** | Case West has the "stops one step short" bug that Case Zero fixed. memset and memcpy fragments are among them |
| Register hazard census, all groups | H1 in 7 functions (8 before the memset repair), H2 in 2 functions, H3 in 1 function with 2 reads (Case Zero had 0 and 0) | H2 and H3 are false alarms, see [register-hazards.md](register-hazards.md). The detector is corrected, see story 3.1 |
| macOS idle freeze (`e9e0766`) | The same mirror read is in `runtime/gpu/vd.cpp`, twice | Case West on Apple Silicon has the bug |

Evidence, kept locally and not in this repository (merge script and table, recompiler log,
hazard log, pull request list).

| Case Zero | role | Case West |
|---|---|---|
| `0x8284CA80` | D3D display setup (`refresh_rate_sync.cpp`) | `0x825BFEE8` |
| `0x82841878` | swap scheduler, named in the late-frame release | `0x825BE690` |
| `0x828455C0` | ring kick, hooked by the pump wake | `0x825B6418` |
| `0x82845698` | write-pointer store site | `0x825B6614` (mirror `0x825B6608`), in `sub_825B6418`; not `0x825B64F0`, the loop before it |
| `0x82810270` / `0x8280FDD8` | memset / memcpy | `0x8282EC40` / `0x8282E8F8` |
| `0x82991EA0` | setjmp-shaped context save | `0x829979F0` |

A shape match ignores immediates. Compare structure offsets before hooking.

## Rules for every story

1. **Land in Case Zero's merge order**, one pull request at a time, each as its own commit or
   small series. Later work was written on top of earlier work. The exceptions are stories 1.1 and
   1.2, which are independent and come first.
2. **Method:** `git merge-file` with base = Case Zero before the change, renamed; theirs = after it,
   renamed; ours = this tree. Rename `CZ_`→`CW_`, `cz_`→`cw_`, `cz-`→`cw-`, `CaseZero`→`CaseWest`.
   Do not rename provenance comments that are about Case Zero itself.
3. **Never copy a Case Zero guest address, count or generated config.** Derive it here with
   `tools/shape_match.py` or the generating tool.
4. **Keep every control switch**, renamed, and show that both sides of it engage.
5. **Log each import** in `docs/imported-fixes.md`: source commit, date, what differs, what was
   re-measured here and what rests on Case Zero's evidence. Case Zero's frame times are not
   Case West's: no number goes in the changelog unless it was measured here.
6. **Gate for every code story:** builds; `cw_runtime --smoke`; a boot to the title; a DebugJump run
   to gameplay with 0 `no translated shader`; `truncated=0` with `CW_RING_TRACE=1`. After any
   change to the command processor, the PM4 oracles too.
7. **Final cross-check:** when all epics are in, diff this tree against the trial merge output.
   Every remaining difference must be a deliberate exclusion listed below.
8. **Commits:** Conventional Commits (`feat(launcher): ...`, `fix(gpu): ...`, `perf(pump): ...`,
   `docs: ...`), one independent change each, no AI attribution. Name the Case Zero commit in the body.
9. Use `gh -R pmarcus93/<repo>`; `gh` otherwise picks the original repository.

## Epic 0. A baseline that can be compared

Nothing can be judged without a working v1.1.2 build on this Mac first.

- **0.1 Set up the inputs.** Unpack the player's own package into `assets/`, dump the image, build the
  shader cache. `tools/shape_match.py` expects the sibling under `~/GithubRepo`: pass `--sibling`.
- **0.2 Build unchanged Case West on macOS.** The local XenonRecomp has patches 0015-0018, which
  already change generated code. Build the control's `ppc/` from a separate checkout at `14f2e00`
  (patch 0014), so the baseline is really v1.1.2. Keep this binary as the control.
- **0.3 Port the benches** `title_bench.py` (#24), `crowd_bench.py` (#25, #32), `thread_cpu.py`,
  `ab_blocks.py`. `crowd_bench.py` needs a Case West route: start from `config/cw_crowd_route.seq`
  and redo its "is this really a crowd" threshold. `title_bench.py` depends on `CW_PACING_LOG`, so
  it only runs after story 4.1.
- **0.4 Record the baseline:** title and crowd frame times, and how long the Mac idles before it freezes.

*Done when* the untouched port plays on this Mac and its numbers are written down.

## Epic 1. Bugs Case West has today

| story | source | work here | check |
|---|---|---|---|
| **1.1 Freeze on Apple Silicon** | `e9e0766` (#1) | Clean merge | Left idle longer than the baseline's freeze time |
| **1.2 Functions that stop one step short; smearing** | #14, `d684ced`, `d3b44cb`, `7e046e1` (#3) | Bring in `patches/` (18 + 23) and its README. Import the size fix in `coverage_to_function_overrides.py`, then **regenerate** the overrides; widen memset over its tail | 0 `ERROR:` lines (97 now). `find_dropped_branches.py` and `find_unlowered_switches.py` clean. Close-camera smear compared against the control |
| **1.3 Wrong texture on held items** | #12 | Falls on the 3 texture-path conflicts | Play with several held items. Case Zero never confirmed this in play either |
| **1.4 Stretched zombie polygons** | #36 | Fixes caches that arrive with 2.2 and 2.3, so land it **with** them, not before | Crowd run with `CW_VK_VERIFY_STALE` |
| **1.5 Mixed textures on held items** | #63 | A reused image is rebuilt when its number of mip levels changes. A different cause, which 1.3 does not cover. Needs 2.8 first | Forced reuse in a short run, on against off |
| **1.6 Ultrawide picture: cutscenes, tight spaces, the watch** | `5f954e1`, `1b1d789`, `01c3131`, `d78c834` (v1.6.0) | Case Zero's cutscene framing helper sits in `speedrun_block.cpp`, which this port does not have; Case West has its own ultrawide path (`CW_VK_WIDE`, `CW_VK_WIDE_NUM`, §12) and its own guest addresses. The live-panel switch belongs with 8.4. Only two cutscenes were checked at 21:9 | A cutscene at 21:9 keeps its full height, with and without bars; watch face and tight-space view against 16:9. **Imported 2026-12-29 (§65)**, with the panel switch; a person has not checked it |

## Epic 2. Renderer and pump performance

In this order. Files merge cleanly unless noted.

| story | source | note for Case West |
|---|---|---|
| **2.1 macOS submit path** | first part of #2 | Fence wait parks on `os_sync_wait_on_address`; MoltenVK encodes on its own queue; 3 frames in flight; 2048-draw chunks; stream mirror off on unified memory. Merged with 0 conflicts. `af6f8ec` came with it, not with 2.3 |
| **2.2 cz-draw cuts** | #4 | Command buffer reset on a helper, replay progress published less often |
| **2.3 Per-draw caches and texture uploads** | #17, #19 | The largest change. Keep the ray-tracing stubs as they are. Take #36 with it (`af6f8ec` is already in) |
| **2.4 Draw the tiled scene once** | #25, #26, #27 | Import with `CW_PM4_TILE_ONCE=0`, run `pm4_tile_replay_diff.py` on whole Case West frames, and only then make it the default. Bink movies are the case that Case Zero never tested |
| **2.5 Pump wake, late frames, thread placement** | #27, #28, #18 | Hook `0x825B6418`. This game never names its threads, so keep the binding by identity in `guest_thread.cpp` |
| **2.6 Many-core round** | #33 | Shared cache lines, screen extents, critical section clock. Mostly a Windows gain |
| **2.7 Content hashes on arm64** | `68a400a` (#47) | AES instructions for the texture and buffer checks. Case Zero measured less CPU time on an iPad and no higher frame rate. Control: `CW_VK_NO_GUARD_AES=1` |
| **2.8 Limit on texture memory** | #58, with the `[mem]` line of #56 | Textures are never freed here, and a recycled slot does not give its memory back. No guest addresses |
| **2.9 Fewer barriers for texture uploads** | #59 | One pair for a batch instead of one pair for each texture. Run it under the validation layer |
| **2.10 Shorter waits for the audio thread** | part of #57 | Five guest addresses to derive here. The renderer wait in the same pull request needs its own study: two hooks have no match yet, and it must be combined by hand with §40 |
| **2.11 Two frames in flight under a frame cap on macOS** | `9502879` (v1.6.0) | Case West currently defaults to three on macOS (`CW_VK_FRAMES_IN_FLIGHT`, §21). On macOS use two while a cap is set and three without one, following the cap during the run; a count set by hand stays. Existing `CW_VK_FRAMES_IN_FLIGHT` is the control | The `frames in flight` log at 30 and 60 fps and uncapped; frame times and press-to-display delay |

*Done when* the crowd is faster than the 0.4 baseline on the same machine and the picture matches.

## Epic 3. Leaner translated code

Highest risk in the plan: a mistake here computes with a zero and says nothing.

- **3.1 Register locals** (#3). Generate the accepted list and the tripwires here. The evidence is in
  [register-hazards.md](register-hazards.md):
  - **H1:** 7 unreachable functions. Accept them, each with a tripwire.
  - **H2 and H3** are false alarms: `sub_825D4EC0` and `sub_825D5188` call a function that never touches
    CTR, and `sub_829D5C98` overwrites the `mfmsr` result before it reads `r3`. The detector now knows both
    rules, and none of these is on the accepted list: it means "never runs", and they do run.
  - **Host code that must change:** `imports.cpp:2988` (fixed by `4720508`), `debug_tunables_cw.cpp:746`
    and `crash_report.cpp` (CTR at 201, 296 and 562). All of it fails to compile until changed.
  - **Order:** `skip_msr` is on (`imported-fixes.md` §26), and so are `cr_as_local`, `xer_as_local`,
    `reserved_as_local` and `ctr_as_local` (§46).
  - **Later, only together:** `non_argument_as_local` and `non_volatile_as_local`. These have real
    hazards. They need `config/local_sync.toml` (240 functions today), and 12 functions whose address is
    taken must be read first.
- **3.2 `skip_lr`** (#21). Write a Case West `caller_lr.toml` with the four readers that change behaviour:
  `sub_82792530` and `sub_82790278` (zombie heap), `sub_8246D1A0` (field of view), and
  `XamGetSystemVersion` (inherited session code). No fifth was found; the other LR reads only print. A
  missing target compiles and then misbehaves silently, so the option stays off until the list,
  `caller_lr.h` and the gate are in. `caller_lr_selftest.cpp` is written around Case Zero addresses:
  rewrite it. Gate: `verify_caller_lr.py`, with its address table rewritten too.
- **3.3 Guest memory access on Windows** (`4f9454e`, #33). Rerun `plain_guest_access.py` here.

*Done when* the hazard gate is clean, no tripwire fires over a full play session with movies, and the
options-off build (`gen_ppc_options_off.sh`) behaves the same.

## Epic 4. Smooth frame pacing

- **4.1 Frame graph and pacing log** (#16, #24 without the speedrun block changes).
- **4.2 Present pacing on every platform** (#22, with the macOS start in #2): `VK_EXT_present_timing`,
  then `VK_GOOGLE_display_timing`. Bring `present_pacing_test.cpp`.
- **4.3 Caps the screen can show** (#23) and a live cap change (`b91025c`, hook `0x825BFEE8`).
  Bring `refresh_caps_test.cpp`.
- **4.4 Shorter input delay under a frame cap, and the input delay timer** (`4c0c514`, `55c7c54`,
  `c283ceb`, `2adcd07`, `3c6bc00`, `fee6c19`, v1.6.0). A development timer (`CW_INPUT_TIMER`, off
  unless set) gives a press's four steps. The player-facing parts read the controller once more right
  before the title takes its queue, and start the frame later so the cap's wait comes before the
  input instead of after it, with exact timers and an even time step. Case Zero measured read to
  submit falling from about 113 to 34 ms at 30 fps and 57 to 15 ms at 60 on an M4 Pro. Per-title
  addresses: `runtime/cpu/input_timer_guest.cpp` (four functions) and `runtime/cpu/input_latency.cpp`
  (`sub_82806600`, `sub_8246F9A8`, `0x82A570B0`), every one to find here; `host/input_timer.*` and
  `host/frame_start.*` are shared. Owed: Windows, Linux, Steam Deck and a machine that cannot hold its cap.
- **4.5 Quick camera** (`9562f1b`, v1.6.0). A new settings row, off by default (`CW_QUICK_CAMERA`
  overrides). A frame longer than 1/60 s advances the title's 20%-per-frame stick smoothing as the
  60 fps frames in it would. Measured 30 fps trail 133 to 59 ms; 60 unchanged. Same title camera
  function and smoothing constant as 4.4; the hook is in `native_kbm.cpp`, where the address lives.
  The mouse camera is left alone.

*Done when* `title_bench.py` shows fewer uneven frames than the baseline at 60 fps.

## Epic 5. macOS display

- **5.1 Window and driver:** high-DPI window, VSync off, resolution list, Window and Fullscreen,
  title-bar click (#2, #7, #10); only the bundled MoltenVK, picked by driver id (#5, #30); Mac
  advice when graphics fail (`1a3920a`).
- **5.2 MetalFX upscaling** (#2, #10): two new files. Take the end state, not the presets that #10
  removed. On by default on a Mac, as in v1.6.0 (`f4d5783`); this line said off until 2026-12-29.
  Imported 2026-12-29, `imported-fixes.md` §63.
- **5.3 Metal overlay setting on macOS** (`ba87328`, v1.6.0). A `METAL OVERLAY` row (`metal_hud` in
  the settings file) and a box on the live panel toggle Apple's Metal HUD from the window thread;
  off by default. `MTL_HUD_ENABLED` in the environment still decides and locks the row. Needs
  `host/metal_hud_mac.mm` and the shared settings row (6.1). Not seen on a screen in Case Zero.

## Epic 6. One launcher and settings menu

The most hand work: `window.cpp`, `settings.cpp`, `settings.h` and `ui_strings.*` hold 17 of the 64 conflicts.

- **6.1 The shared menu** (#29, #8, `e8412cc`): tabs, mouse, high-DPI launcher.
- **6.2 Guest side.** Case Zero wired it in `pc_options.cpp`, which does not exist here. Write it into
  `pc_options_cw.cpp`, on this game's own hook.
- **6.3 Rows that differ.** Leave out Brightness and World Detail (Case West rejected the first and
  fixed the second at 1.0) and Skip Intro Logos (never ported here). Adapt `settings_menu_test.cpp`.
  Old settings files must still load.
- **6.4 Guided install** (#29): file window, drop, clear refusals. Accept title ID `58410B00` only.

- **6.5 Remove the online menu rows** (`111c4ab`; `e8126aa` removed a row Case Zero had added itself).
  In `title.txt` (`mainmenu.big`) take out `JoinGame`, `Leaderboard` and `Achievements`. The order
  here is StartGame, JoinGame, Pictures, Leaderboard, Achievements, Options, TrialUnlock,
  ExitToArcade, so join the focus chain StartGame, Pictures, Options and close the gaps. Unlike in
  Case Zero, `Pictures` sits between the removed rows and stays. Adapt `patch_title_menu.py` and
  `overlay_gen.cpp`, and raise the generator version. First check that the game's code does not look the
  rows up by name, and whether the pause menu has an invite row. It has `Friends`, `LeaderBoards` and
  `Achievements`, and they go too (`patch_pause_menu.py`).
- **6.6 Values in force without saving** (`ace5f2c`, v1.6.0). `Settings_Unsaved` lets the live panel
  (8.4) put a value in force without writing the settings file; `settings_menu_test` covers it.
- **6.7 Zombie detail starts at 1.0** (`9782e37`, v1.6.0). The original game's level on every
  platform; a saved value is kept. Case West has the same setting at 2.0 on desktop and 1.0 under
  `CW_DECK_DEFAULTS` (`runtime/host/settings.cpp`), so this is a default change here too and removes
  the Deck special case. Imported 2026-12-29, `imported-fixes.md` §61.

## Epic 7. Controllers

- **7.1 Layout setting, position-based reading, pad takeover, stick in menus** (#34, `2d41966`,
  `5069340`, `e512ed6`, `9f236e7`).
- **7.2 PlayStation and Nintendo prompts** (#34). The 36 icon files can be reused only if this game's
  icons have the same names, sizes and formats: check first, else rerun `gen_pad_icons.py`.
  `native_kbm.cpp` has 8 conflicts because its address tables are Case West's. Keep ours, take the
  logic. Include the photo camera's prompts, which Case Zero does not have.
- **7.3 PlayStation vibration over Bluetooth** (#69). Case West opens every connected pad, so check what
  the setting does to each of them.
- **7.4 DualSense audio on Windows** (#53). `audio_out.cpp` has the same code as Case Zero before that fix.
  Needs a Windows build.

## Epic 8. Performance panel and diagnostics

- **8.1 Performance panel** and its F6 row (#37, desktop parts), with its corner, layout and opacity
  rows (`a41788f` and `1b11e76`, #46).
- **8.2 Diagnostics:** `CW_THREAD_COUNTERS` (#38), Apple crash call stacks (`f279895`),
  `CW_INPUT_TRACE`, `win_sample_thread.py`, `CW_SETTINGS_FILE`, `thread_counters_report.py`
  (`05865be`, #47). Compare the analysis tools with #42, whose fixes came from this port.
- **8.3 The performance panel and live panel on Dear ImGui** (`941c2db`, `3b65227`, `8c3320b`,
  `de2b383`, `4c34566`, `a47fd18`, v1.6.0). Vendor Dear ImGui 1.93.1 in its own namespace
  (`runtime/thirdparty/imgui`, `cwimgui`; the overlay links another copy), add `gpu/imgui_layer.*`
  to draw over the finished frame, redraw the F6 panel with it (larger readout, blue even frames,
  red uneven, machine readings as icon boxes), and ship its font and stb notices in every package.
  Replaces the project's own rectangles, 5x7 font and `panel_blend` shader. Measured 0.04-0.07 ms a
  frame with no window; the old panel's drawing alone was 0.03 ms at 720p and 0.06 at 1080p.
- **8.4 The live tuning panel** (`8eafd32`, `39b1da3`, `81029c6`, `8d89532`, `d8f8edf`, `95606c2`,
  `42dee2b`, `d2ce0e0`, v1.6.0). Development only, off for players (`CW_LIVE_PANEL=1`; F5 and
  Shift+F5): live settings, A/B sides, presets, graphs, the Game tab's switches and clock, the
  Values search, heaps, Memory over time, Scene and Hitches tabs, and frames-in-flight changes.
  Needs `host/live_panel.*`, `host/hitch_list.*`, `cpu/live_guest.h` (the per-title seams:
  `live_values.cpp`, `live_zone.cpp`, and hooks in heap watch, hitch recorder and the VFS) and the
  settings work of 6.6. `CW_LIVE_PANEL_KEYS` drives it with a window or without.
- **8.5 Real display times on a Mac** (`3d3c1c5`, after v1.6.0). F5, F6 and `CW_PACING_LOG` use
  Metal's own display times and name why a frame was late. Imported 2026-12-29, `imported-fixes.md` §60.

## Epic 9. Identity and release

- **9.1 Name and version:** `VERSION`, `project_version.*`, `CHANGELOG.md`, README, issue templates. Drop the online and co-op claims from the README and the bundled guides.
  Packages are `CaseWestRecompForward-*`; the executable stays `cw_runtime`, and saves and settings
  stay where they are. Bug reports go to this fork: **Issues are off on it now and must be enabled.**
- **9.2 Release tools:** `release_build_macos.sh` (macOS 15 target), `release_check.sh`,
  `release_publish.sh`, the Windows import and licence checks, `docs/releasing.md`. From the newer
  releases: Linux and Steam Deck builds on a Mac (#51), `12b45fb`, `9230178`, `d144a28` and the
  VirusTotal scan step (`27c5747`, v1.6.0).
- **9.3 Project guide:** shorten `CLAUDE.md`, archive superseded kickoffs, add `measurement.md` and
  `instruments.md` for this port.
- **9.4 Release 1.5.0-alpha.1**, marked as a pre-release, after a full playthrough on a Mac. Windows and
  Linux packages must at least start, or they are labelled untested or left out. Fields that take only
  numbers, such as the Windows file version, say 1.5.0; check that the version scripts accept the suffix.
- **9.5 Windows executable icon and version details** (`7d3cdd4`, v1.6.0). A resource file fills the
  exe's icon, name and version from `VERSION`; the packager refuses an exe whose version disagrees.
  Case Zero also replaced its AppImage icon with new art; here the existing CW icon
  (`tools/release/icon/cw_runtime.png`) is the equivalent to keep or replace. Not checked on Windows.
  Imported 2026-12-29 with the existing icon, `imported-fixes.md` §62.
- **9.6 RecompLauncher support** (#66: `8a4cc97`, `2fad7a8`, `0baae87`, `781bc0e`, `fa0d1a9`,
  `b5cec72`, `26c9f4c`; v1.5.1 requirements `94bfe5d`, `12bb85b`). `recomplauncher.json` (package check, prepare
  and start, saves under its folder, settings list, system requirements); a new setup starts
  fullscreen at 1080p 60 fps, or 1280x800 on a Steam Deck. Was in the "later alphas" row already;
  now itemised with v1.5.1's metadata.
  Imported 2026-12-30 with the achievement reporting of #107, `imported-fixes.md` §74. Not yet run in
  RecompLauncher itself.

## Left out, and why

| change | reason |
|---|---|
| Case Zero's added co-op (`coop_*.cpp`) | No online features. Case West's own inherited code stays, off |
| Speedrun block changes | A Case Zero contract; Case West never had the block |
| `d3d_hooks.cpp`, `d3d_draw.cpp`, `guest_probe.cpp`, `debug_tunables.cpp` | Case Zero reverse engineering, parked in `port-pending/` |
| `prop_attach_guard.cpp`, `zombie_parts_trace.cpp` | Case Zero addresses; import only if the defect shows here |
| Mouse camera capture fix (`491087e`) | Case West already reads the camera from the entry's `r6` |
| App icon from the box art (#6) | Removed again by #15 |
| Brightness, World Detail, Skip Intro Logos rows | See 6.3 |
| iPad build (`tools/ios/`, the iOS parts of #37, `70731ad`, `a218735`) | Not part of this project (decided 2026-12-27). The two fixes only affect iPadOS |
| Old `part*.sh` edits | They only changed doc paths |

## Decisions (settled 2026-12-25)

1. **No co-op or online features.** Done as in Case Zero: the menu rows go (story 6.5), nothing
   online is advertised or extended, and the inherited code stays in the tree, off by default.
2. **There is no iPad build.** Changed 2026-12-27; it was planned as the last epic.
3. **Commits and pull requests carry no AI attribution, and commits follow Conventional Commits.**
4. **The first release is 1.5.0-alpha.1, not v1.2.0** (2026-12-27). The number follows Case Zero Recomp
   Forward 1.5.0, and the release notes say so and list what is still missing.

| version | contents |
|---|---|
| **1.5.0-alpha.1** | Epics 1 and 2, 3.1, 4, 5.1, 6, 7, 8 and 9 |
| **Later alphas** | 3.2 and 3.3, MetalFX (5.2), RecompLauncher support (9.6), the v1.6.0 items added 2026-12-28, fixes from player reports |
| **1.6.1** | A pre-release, 2026-12-30, numbered after Case Zero's 1.6.1: what was done of the "later alphas" row, and the first Windows zip. Not in it: RecompLauncher support (9.6) |
| **1.7.0** | A pre-release, 2026-12-31, numbered after Case Zero's 1.7.0. The first with RecompLauncher support (9.6) |
| **1.7.1** | 2027-01-01: the sound reserve and the smaller F6 panels. Drafted as a pre-release, published as a full one |
| **1.7.2** | 2027-01-02: the title screen and the sides of cutscenes off 16:9 |
| **1.5.0** | Windows and Linux confirmed by players, and no serious bug open |

## Order

`0 → 1.1, 1.2 → 2.1, 2.2 → 1.3 → 4.1 → 2.3 with 1.4 → 4.2, 4.3 → 2.4, 2.5, 2.6, 2.7 → 2.8 → 1.5 → 3 → 5 → 6 → 7 → 8 → 9`

2.8, 1.5, 2.9, 2.10, 7.3, 7.4 and #51 were added on 2026-12-27. They come from Case Zero v1.4.0 to v1.5.0
and the work after it, which is newer than the `5afe659` this plan started from. Still to study: the
smaller mod heap of #61 and the RecompLauncher support of #66.

1.6, 2.11, 4.4, 4.5, 5.3, 6.6, 6.7, 8.3, 8.4, 9.5 and 9.6 were added on 2026-12-28, from Case Zero
v1.5.1 and v1.6.0 (`7915d2a` onward; `7915d2a` itself is already imported here, §56). v1.5.1's
`affee9f` Bluetooth rumble is also already imported (§45), and its `94bfe5d` requirements metadata is
in 9.6; `27c5747` is in 9.2. Of these, 1.6 was imported on 2026-12-29 (§65).

Epic 3 comes after the renderer here, unlike in Case Zero, so that a wrong register shows up against
a renderer that is already trusted. Parts of 5.1 arrive with 2.1, because #2 mixes them.
