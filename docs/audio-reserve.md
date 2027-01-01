# The sound kept in reserve, and the dropouts in the log

Status (2027-01-01): on by default on every platform, ported from Case Zero #116 (`imported-fixes.md` §78).
Owed: a play session of this game with sound, the lip sync in its cutscenes, and Windows and Linux builds.

## Where it comes from

A Case Zero player on Windows had trouble with the sound. Their PC was short of memory and the log showed
about 4% fewer sound frames than expected, but nothing in it could say whether the sound had dropped out.
Short stalls were the likely cause, which is not proven. This game's sound code is the same.

## Why a short stall was heard

The pump asks the title for 256 samples every 5.333 ms by the clock. Time lost to a stall is never made up,
on purpose: a burst of late frames is something the title never produced. But nothing was kept ready
either, so the queue was often empty when the device, which takes 2048 samples at once, came for more.

## What it does now

`Audio_FrameWaitUs` (`runtime/audio/audio_reserve.h`) sets the wait from what is queued:

| queued | the pump asks |
|---|---|
| under the reserve (100 ms) | twice as often, until the reserve is there again |
| up to 53 ms above it | by the clock |
| more | an eighth less often |

The last row is for clocks that differ. Ours is slightly fast (5333 us), so over about an hour the queue
used to fill to its 200 ms limit, where frames are thrown away. The simulation found it.

**The price** is that sound comes about 100 ms later than before. `CW_AUDIO_RESERVE_MS` sets it, 0 to 140;
0 is the old behaviour and the control.

**Cinematics** follow the sound the title has mixed, not the sound that was heard, and the title does not
know about the reserve. So voices come that much later against the picture there too. In Case Zero it looked right
in play. Nobody has judged it here: compare a scene with dialogue against `CW_AUDIO_RESERVE_MS=0`.

## The line in the log

SDL's own queue plays silence when it is empty and tells nobody. `runtime/audio/audio_ring.h` replaces it
and counts. At most every 10 s, and only when sound went missing:

```
[audio] 5 dropouts, 123 ms of sound missing in the last 10 s (longest wait for the game 66 ms) | since start: 5, 123 ms
```

A long loading screen can cause one too: there the title itself stops mixing.

Once a minute there is also a summary, so that a report holding only the end of a log still says whether
the sound was well. Under 187.5 frames a second, the pump was held up.

```
[audio] 60 s: 187.7 frames/s in the last minute (187.5 is right), 144 ms ready | since start: 0 dropouts, 0 ms missing, 3 sounds declined | 2 of 320 contexts in use
```

A declined sound is one whose XMA context made no sense, so it was not decoded. It has an `[xma] ... DECLINED`
line of its own, and another when its context can play again. The contexts in use would show a leak.

## The switches

| switch | what it does |
|---|---|
| `CW_AUDIO_RESERVE_MS=N` | sound kept ready, 0 to 140, default 100. 0 is the control. There is no reserve with `CW_AUDIO_FRAME_US`, which fixes the rate |
| `CW_AUDIO_STALL_MS=N` | holds the pump up for N ms every 5 s, on purpose |
| `CW_XMA_DECLINE_TEST=1` | declines the first sound of every XMA context, on purpose: later sounds in it must play (`plays again` in the log) |
| `CW_AUDIO_TRACE=1` | also logs every XMA context and `MmMapIoSpace` call again, not only the first ones |

## Checked

On an M4 Pro, with SDL's silent `dummy` device:

- `audio_reserve_test` (built with the runtime): the count is exact; stalls of 60 ms every 20 s and of 90 ms
  every second are not heard with the device's clock 200 ppm slow to 1.6% fast; the delay does not grow in an hour.
- During the start screens, 50 s each, with `CW_AUDIO_STALL_MS=60`: 10 dropouts with the reserve at 0, none at 100 ms.
- In a crowd, over about 90 s with the same stalls: 35 dropouts with the reserve at 0 (1,141 ms of sound missing), none
  at 100 ms.
- `CW_XMA_DECLINE_TEST=1` in a crowd: 65 contexts had their first sound declined, 42 of them were freed, and 38
  of those had played again when the run ended.
