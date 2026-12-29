# The input delay timer

How long a controller press takes to reach the display, and in which part of the port it
waits. For development: off unless `CW_INPUT_TIMER=1` (or the live panel) turns it on.

Ported from Case Zero Recomp Forward v1.6.0 (`docs/imported-fixes.md` §59). Everything below
describes Case West; the four guest addresses are in `runtime/cpu/input_timer_guest.cpp` and were
re-derived here. The figures in §"What it has shown" are Case Zero's measurements, not Case West's.

## The four points, on one clock

| | point | where |
|---|---|---|
| a | the host sees the press | `runtime/host/window.cpp`, the controller read |
| b | the game reads it | `runtime/kernel/imports.cpp`, `XamInputGetState` |
| c | the frame made from it is submitted | `runtime/gpu/vk_renderer.cpp`, after `SubmitFrame` |
| d | that frame reaches the display | present feedback, where the driver gives it |

Every time is `steady_clock`. The panel and the log show a to b, b to c, c to d and the total,
each as last, median and worst. A step that could not be measured is **N/A**, never an estimate.

## How a press is tied to its frame

Nothing is matched by time. Each hop is carried by a number the data already has, or by one
that travels inside the data:

1. **a to b: the XInput packet number.** The host raises it when the pad changes; the press is
   read when the title is given that packet or a later one with the button still down.
2. **b to the title's frame: its own input queue.** The title polls more often than it draws
   and queues the samples (up to 32). Once a frame it takes the queue over. The timer hooks
   that function and looks for the packet number among what was taken.
3. **The frame's number: the title's own counter**, read as the game thread hands the frame to
   the draw thread, and again as the draw thread begins it.
4. **To the renderer: inside the frame.** `VdSwap` writes the number as a fifth body word of the
   `XE_SWAP` packet, so it passes the ring, the pump and the pump split's log with the frame's
   own commands. With the timer off the packet is the four-word one.
5. **To the display: the present id** the display feedback names.

The four guest functions are in `runtime/cpu/input_timer_guest.cpp`. Another port of the engine
replaces that file and takes `runtime/host/input_timer.*` as it is.

b to c is also split in the log, because that is where a frame has the most places to wait:
`taken` (the title's queue), `frame` (the rest of its update), `draw starts` (the wait for the
draw thread), `swap written` (drawing) and `submitted` (the pump and the renderer).

## The camera check

After a push of the right stick the timer also says which submitted frame is the first where the
camera moved, from the view-projection of the frame's biggest draw. It shares nothing with the
numbers above, so it checks them: a camera moving BEFORE the tagged frame would mean the tag is
wrong. It is judged only when the camera had been still, and only in the log.

It also shows what the four steps leave out: **c is the frame that contains the input, not the
frame where the game shows a reaction.**

## What it cannot see

- Anything before a: the controller, Bluetooth or USB, the system's controller driver. `host
  looked N ms before` is how old the press may already have been from our own polling.
- Anything after d: the monitor's processing and its panel.
- Input the title never reads. A press let go between two reads is reported apart, as lost.
- **Display times on macOS when the window is not shown.** MoltenVK reports a time even when
  Metal gave it none: the moment its own callback ran, next to our present call. Such a value
  looks plausible and is wrong, so a time within 200 us of a present call is refused, counted
  and shown as N/A. `VK_KHR_present_wait` is not used for d there either.
- Keyboard and mouse input that the native path hands to the title itself.

## Switches

```
CW_INPUT_TIMER=1                          on; one line a press, a summary every ten
CW_INPUT_TIMER_TEST=read:MS,submit:MS,show:MS   the proof: a delay added inside one step
CW_INPUT_TIMER_PRESS=INPUT[:START_S[:EVERY_MS]] press one input again and again, at the host
```
`CW_FAKE_PRESS_SEQ` feeds the game at b, so its presses have no step a and are marked
`synthetic`. `CW_INPUT_TIMER_PRESS` presses at a, takes over from that sequence at `START_S`,
and varies its interval so that it does not press at the same point of every frame. `NONE`
presses nothing: at `START_S` it gives the game back to the real controller.

## The proof (Case Zero's measurements, not re-measured here)

Case Zero verified that a delay of 100 ms added in one step raises that step by about 100 ms and
no other (2026-12-28, M4 Pro, 75 Hz display, a 30 fps cap that runs at 25). Case West records
its own control-arm checks in `docs/imported-fixes.md` §59 and leaves the live-display checks to a
person with a monitor.
