# The game's wait for an idle renderer

Study of 2026-12-27, for a possible import from Case Zero #57 (`4a46e86`, `eaf98fa`, `cd3cb91`, `6c019b8`). Read in
the image and in the code. **Nothing here was run, and no code came with it.**

## Answer

Case West has the same wait. Whether opening the pause menu or the map runs it was not proved by reading, and one short
run can count it. The import is possible: about 200 lines with its test, then several runs in the game. One of its
four parts does not apply here, and one needs a change because of `75a8df9`.

## What it does in Case Zero

Before the title frees something the renderer may still use, it waits until every queued frame is done. Each queued
frame leaves on its own vblank, so at 30 fps the wait lasts about 66 ms while the GPU works for a few. The change
releases the queued frames at once during that wait, and shows them at their usual times. In Case Zero, waits of 64
to 66 ms became 5 to 13 ms when the pause menu opens and closes.

## The functions here

| | Case Zero | Here | Evidence |
|---|---|---|---|
| The wait | `sub_827C4DF8` | `sub_82760970` | Not a full match: 47 instructions against 45. Every function it calls was matched, it signals and waits on the same two events (+0x9BC and +0x9B8 of the renderer), and has 79 call sites against 74 |
| The draw thread's loop, which answers it | `sub_827D3898` | `sub_8276F820` | 170 of 170 instructions, one match, same event offsets. Started by `sub_8276FAC8`, the draw thread's known entry |
| Reaching the end of the ring | `sub_82846068`, `sub_82845230` | `sub_825B6EC0`, `sub_825B6088` | 13 of 13 and 24 of 24, one match each |
| The update, once a game frame | `sub_824A1EC8` | `sub_824A46A8` | 208 instructions against 183. Same caller shape, same "Update(ms)" timer name, and it is the only caller of the list walk below |
| The walk over the update lists | `sub_82497280` | `sub_824993A0` | Same beginning, **different loop**. See below |

The two extra instructions in the wait call `sub_82755810` first. It finishes queued texture and buffer work on the
waiting thread, before the signal. It does not change what is waited for.

**Who calls it.** 33 of the calling functions match Case Zero's one to one. Others were recognised by the names they
use: the loading map (`cFEIGMapLoading`, `sub_824DB228`), the level loader, movies, and the combo card screen. The
pause menu's class reaches the wait from the code that acts on a chosen row. No direct call was found from opening it.
The same reading of Case Zero finds none either, and there the wait was measured, so it must come through calls by
pointer.

## The parts of the import

1. **Release and pay back** (`gpu/vd.cpp`). The swap queue is the same and `vd.cpp` already reads it, for
   `CW_CAP_LATE`. `6c019b8` belongs with it: a release that was brought forward counts from the time its vblank was
   due, or `CW_CAP_LATE` takes the time back.
2. **Even steps after the wait** (`Vd_StepAfterIdle`). Case Zero calls it from its drawing hooks, which are not built
   here. It needs a small hook of its own on `sub_824A46A8`, and a way to know that a level is being played.
3. **One update of the level a frame** (`cd3cb91`). **Not needed, as far as the code shows.** Case Zero's walk goes
   over 18 lists with a clock each, and a level in several lists could be updated twice. Here the walk goes over at
   most two levels directly and reads one clock, of list 13. Check that the title screen does not flicker anyway.
4. **The pacer** (`gpu/present_pacing.*`). See the next section.

## With `75a8df9` (`imported-fixes.md` §40)

Case Zero adds the borrowed time to two limits, in `Scheduler::Next` and `NextLowLatency`. Without that, the pacer
takes the early frames for a schedule that has drifted. Those two lines are the same here and the change fits as it is.

The rest does not combine by itself. Here a frame is late when its delay is more than the **least** delay of the last
120 to 240 frames, plus three quarters of a refresh. On a 120 Hz Mac the usual delay is one refresh. A frame that is
handed over early has more time and can be shown exactly on its target, which Case Zero saw. One such frame would set
the least delay to zero. Then every normal frame counts as late for the next 120 to 240 frames, and after eight of
them the learned margin is thrown away. That is the fault `75a8df9` fixed.

So frames presented while time is borrowed must be left out of the usual delay and out of the late count. The present
has to remember it with its target, because the time a frame was shown is known only later. `present_pacing_test`
already has a model of this display. It needs one case with two early frames, which must fail without this rule.

## Size and order

| Step | Size |
|---|---|
| Count and time the wait: a hook on `sub_82760970` and a log line. Open and close the pause menu and the map, change a level | 30 lines, one run |
| Stop here if there is no wait of 30 ms or more in play | |
| Release, pay back, and the rule for presents without a time | 80 lines in `vd.cpp`, 5 in `vk_renderer.cpp` |
| The pacer, with its test | 20 lines, and 40 of test |
| Even steps, with the hook on the update | 40 lines |
| Runs: menus and a level change on both sides, with `CW_CAP_LATE` on and off, and VSync off | 6 to 8 runs |

The risk is moderate. It changes when frames leave the queue, only during this wait. The order of the GPU's work and
what the wait protects stay the same. The audio change (`imported-fixes.md`) makes this more useful: in Case Zero,
the time saved there came back as time in this wait.
