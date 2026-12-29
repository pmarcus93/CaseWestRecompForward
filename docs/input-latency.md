# Shorter input delay

What the port changes about when the title reads the controller, why, and what each change does.
The instrument is `input-delay-timer.md`; the pacing side is in the F6 performance panel's notes.

The code is `runtime/cpu/input_latency.cpp`, whose guest addresses are Case West's (derived in
`docs/imported-fixes.md` §59). The behaviour below is imported from Case Zero Recomp Forward
v1.6.0; its measured numbers are Case Zero's and are not written as Case West results here.

## 1. The controller is read as the game uses it

The title polls the controller on a thread of its own, about every 8 ms, into a queue, and takes
the queue over once a frame. So the newest input of a frame was as old as the last poll.
`InputLatency_BeforeTake` makes the title poll once more right before it takes the queue. The
earlier samples stay in it, so a short press between two frames is still seen.

`CW_INPUT_FRESH=0` is the control: the title's own last poll is the newest input of a frame.

**The number of samples is the title's clock.** Each source (a button, a trigger, half a stick) counts
how long it has been held in samples, not in milliseconds (`sub_827FE7B0`). A `QUICKTIMEDRELEASE` in
`padmap.txt` is a release after fewer than 20 of them (`sub_827FD7C0`), and only X has such a command
(Square, Y on a Nintendo controller, the left mouse button). The extra read used to add one sample a
frame, so an ordinary tap of X counted as too long, more often the higher the frame rate, and many
melee attacks ignored it.

Now the new sample takes the place of the one before it, and is one more only when a button changed. In
a frame with nothing queued (shorter than the title's poll) it is converted for the sticks and the
title's counters are put back (`InputLatency_Convert`). `CW_INPUT_FRESH=2` is the old behaviour, and
`CW_INPUT_TIMER=1` prints each press of X in ms and in samples. Measured here: `imported-fixes.md` §66.

## 2. With a frame cap, the wait comes before the input and not after

A cap releases one frame per period. The title started its next frame as soon as it could, read
the controller, was done in about 4 ms and then stood in line, one period at each place: the
game thread behind the draw thread, the draw thread behind the frame before it, and the finished
frame at its release.

`runtime/host/frame_start.cpp` starts the frame later instead, by as much as it would have
queued. The one signal is how long each frame stood at its release, which the command processor
sees as the wait packet right ahead of the swap. While every frame of a window of 24 stood
there longer than a margin (8 ms, or 45% of the period), the next ones start later. A frame that
came close, or was late, gives some of it back at once. A scene that cannot hold the cap has
nothing standing there, so nothing is delayed. Without a cap it does nothing.

`CW_INPUT_WAIT=0` is the control. The adaptive window rules (late frames after a held lead,
late frames from the title's own hitches, even time step, exact timers) are imported unchanged
from Case Zero's `runtime/host/frame_start.cpp`; Case Zero's measurements are its own.

## 3. The stick camera

The title's own smoothing turns the picture 20% of the way to where the stick has aimed it each
frame, whatever the frame's length, so in a steady turn it trails by four frames. The mouse
camera stays only 10% behind.

QUICK CAMERA (`quick_camera`, off by default, because it changes how the original feels) makes a
frame longer than 1/60 s cover what the 60 fps frames in it would have. It never slows the camera:
a shorter frame keeps the title's own step. `CW_QUICK_CAMERA=0/1` wins over the setting, and the
live panel's camera follow multiplies it.

Trail in a steady turn (Case Zero's measurement): 133 ms off → 59 ms on at 30 fps; 67 ms either way
at 60 fps.
