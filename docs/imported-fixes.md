# Fixes imported from Case Zero — what, when, and from which commit

**Why this file exists.** Case West and Case Zero are two implementations of the *same
engine*, so a defect fixed in one is usually a defect fixed in both — and the right move is
to **import the fix, not re-derive it**. But an import is a snapshot: the sibling keeps
moving, and a fix that arrives here on Monday may be revised there on Friday. Without a
record of exactly which commit was taken and when, the only way to find out what this port
is missing is to re-read both files side by side.

So: **one row per import, naming the source commit, the date, and what was changed at this
end.** When Case Zero revises an imported fix, `git log <commit>..HEAD -- <file>` in the
sibling repo gives the delta directly.

**The operator asked for this file by name** (2026-08-16): *"include when we implemented it
because there might be an updated version later on."*

Rules that apply to every row:

- **State whether the fix was re-measured HERE or is being taken on the sibling's evidence.**
  Case Zero is a genuine cross-check for anything shared and worthless as an oracle for
  anything it got wrong (`CLAUDE.md`, evidence rules).
- **Translate the instrument prefix.** Case Zero's arms are `CZ_*`; ours are `CW_*`. An
  imported `CZ_` name is a switch that silently does nothing.
- **Keep the control arm.** If the sibling's fix shipped with an off switch, the import ships
  with it too, renamed — otherwise this port cannot show the change did anything.

---

## 1. The UI text defect — the stream store's guard

| | |
|---|---|
| **Imported** | 2026-08-16 (part 2) |
| **Source** | Case Zero `82d181f` — *"part 46: the UI text fix — exactness EARNED per stream instead of bought by size, with a bounded bootstrap probe"*, committed 2026-08-15 |
| **Confirmed in Case Zero by** | `f033efd` — *"THE UI TEXT DEFECT IS FIXED — confirmed in play ('Ui stay good the whole time')"* |
| **Diagnosis commit** | Case Zero `3dea7c1` — *"part 45: THE UI TEXT DEFECT IS THE STREAM STORE'S GUARD"* |
| **Files changed here** | `runtime/gpu/vk_renderer.cpp` only |
| **Control arm** | `CW_VK_NO_DYNAMIC_GUARD=1` (Case Zero's `CZ_VK_NO_DYNAMIC_GUARD`) |
| **Re-measured here?** | **YES — confirmed in play by the operator, 2026-08-16: *"Ui seems to work really well this time."*** Mechanism engages, cost priced, defect confirmed fixed. |

### The symptom on this port

Recorded as finding 28 before the fix existed here: HUD objective banner and kill counter
render with dark ghosting behind the glyphs, pause-menu labels come out as overlapping
unreadable strings, **cinematic subtitles unaffected**.

### The mechanism, in one paragraph

The stream store caches vertex/index buffers in device memory and re-uses them when the
guest's bytes have not changed. "Have not changed" is decided by a **guard** — a hash that is
exact up to a byte bound and *sampled* above it. The UI text layer is one big vertex buffer
that the guest sub-allocates every run of glyphs out of, and it sits **above** any affordable
bound, so its changes were sampled and missed: the store served last frame's glyphs.

Raising the bound does not work — Case Zero measured the HUD still dropping out at 256 KB,
where exactness already costs 121+ MB/frame. **Size is the wrong discriminator.** The right
one is *dynamic vs static*: world geometry is written once and read all level; the UI buffer
is rewritten every frame. So a stream **caught changing** is hashed exactly from then on, and
everything else keeps the cheap sampled guard.

That policy has one hole by construction — a stream whose *first* change the sampled guard
misses stays sampled, so the defect survives until the first visible change and then
self-heals. Case Zero's operator hit exactly that (*"UI did break at the start of being in
game but then it seems to be good now"*). It is closed by **inverting the presumption for a
new entry**: hashed exactly for its first `kGuardProbes` (3) observations, demoted once it
proves static — under a **per-frame byte budget** (`kGuardProbeBudget`, 4 MB), without which
the probe cost Case Zero 838 streams and 66.8 MB/frame on its outdoor route.

### What was measured HERE, 2026-08-16

Title-screen run, `CW_VKDRAW=1 CW_VK_PROFILE=5`, arm against its own control:

```
arm  (fix on)              guard PROMOTED to exact: 25-30 streams/frame, 1.0 MB/frame
control (NO_DYNAMIC_GUARD) guard PROMOTED to exact:  0 streams/frame,    0.0 MB/frame
```

**The arm visibly engages and the control visibly disables it** — the gate this port requires
for any imported instrument, because the prefix lives in string literals and a `CZ_`-named
switch would compile and do nothing.

**The cost here is 1.0 MB/frame against Case Zero's ~18 MB/frame.** That is the direction
predicted when the budget was ported: Case Zero's figure is from its **outdoor** route, and
**Case West has no outdoors** — a facility interior meets far less new geometry, so the
bootstrap probe has a much smaller population to pay for. The 4 MB budget is kept at Case
Zero's value because it is a ceiling, not a target.

**Frame time: 31.2 fps / 32.0 ms in BOTH arms at matched draws (~750/frame).** This does
**not** establish the fix is free. 32.0 ms is exactly two vblanks — both arms are sitting on
this title's pacing floor, so the comparison cannot resolve any cost smaller than the
headroom (gotcha 237: *a mean frame time measures the vblank pacing floor, not your change*).
A gameplay session at ~1,265 draws/frame is where a real price would show.

### CONFIRMED IN PLAY, 2026-08-16 — and the gameplay price

The operator, on the session launched with this build: **"Ui seems to work really well this
time."** That is the same class of evidence Case Zero closed its own part 46 on (*"Ui stay
good the whole time"*), and it is the evidence that matters — the mechanism engaging was
never in doubt once the counter moved; whether the glyphs are right is a thing only eyes
settle.

**The gameplay cost, which the title-screen A/B could not see:**

```
title screen   25-30 streams/frame promoted,  1.0 MB/frame
gameplay      102-149 streams/frame promoted, 12.0-12.7 MB/frame
```

So the honest price of this fix on Case West is **~12 MB/frame of extra hashing in
gameplay**, not the 1.0 the first measurement suggested — a 12x difference, and a good
reminder that a title-screen arm is not a gameplay arm (gotcha 133: one scene is one sample).
It remains below Case Zero's ~18 MB/frame, which is consistent with this title having no
outdoor streaming route.

**What that price buys is not yet separated from what it costs.** Both title-screen arms sat
on the 32.0 ms two-vblank pacing floor, so no frame-time comparison here has resolved the
fix's cost at all. If gameplay frame time ever becomes the question, `CW_VK_NO_DYNAMIC_GUARD=1`
is the same-binary control arm and the A/B must be run **in gameplay at matched draws**, not
at the title screen.

### If it ever regresses

`CW_VK_STREAM_GUARD_EXACT=1` remains the unlimited arm, which separates "the adaptive guard
is still missing something" from "it was never the guard". `CW_VK_NO_DYNAMIC_GUARD=1` returns
to the pre-import policy and should make the defect come back — that is the test that this
fix is the thing holding it closed.

---

## 2. The performance campaign — parts 47-55, wholesale

| | |
|---|---|
| **Imported** | 2026-08-18 (part 4) |
| **Source** | Case Zero `82d181f..444631f` — the whole performance campaign, parts 47 through 55+ (177 commits), taken at their HEAD of 2026-08-18 |
| **Files changed here** | `runtime/gpu/vk_renderer.cpp`, `gpu/pm4.cpp/.h`, `gpu/vd.cpp/.h`, `host/window.cpp/.h`, `kernel/imports.cpp`, `main.cpp`; NEW `cpu/thread_budget.cpp/.h`, `gpu/pump_stats.h`; `CMakeLists.txt` |
| **Method** | per-file `git diff 82d181f..HEAD` patches with the transplant's textual `CZ_`→`CW_` rename applied to the patch itself; applied clean except one merge conflict (the A2M block, resolved to CZ HEAD's form). Residual diff vs CZ HEAD afterwards is only this port's own instruments (`CW_VK_CENSUS_FRAME`, `CW_VK_VS_CENSUS`, the LT/RT synthetic tokens) plus provenance comments — verified by normalising back and diffing. |
| **Re-measured here?** | **YES — operator, 2026-08-18, in play at 2560x1440 internal: "Framerate is about 4x higher and even more and cannot see any regression."** Their gameplay baseline on the old build was **16-24 fps** (often well under the 31 fps the title-screen measurements showed — one scene is one sample, gotcha 133); the new build runs **68-120 fps**, at 4x the pixels. Profiler snapshot during their session: 67.5-68.0 fps, 14.7-14.8 ms/frame at 6,961 draws/frame — with the profiler's own ~4.3 ms/frame bill included. |

### What came across (the headline items, with their sibling parts)

- **Part 47** — texture content guard runs once per frame per entry under its own budget;
  per-fetch sampler lookup and PM4 register writes go flat/bulk; vertex+index bind state
  cache. Their operator A/B: −21.3 ms at matched draws.
- **Part 48** — `getenv`/`snprintf` off the per-draw and per-packet paths (245→119 ns/draw
  in `other`); PM4 census counters per-thread; the A2M mode read becomes a static
  (`CW_VK_A2M_MODE`, default 2).
- **Part 49** — **the frame-rate ladder fix and 60 fps by default**: vblank period 1 ms,
  present interval pinned at the title's own 2, host vsync explicitly off. `CW_FPS_CAP=30`
  restores shipped pacing and is the control arm.
- **Part 50** — type-2 PM4 filler consumed in one call; the profiler prints its own bill.
- **Part 54** — **the Vulkan swapchain is the DEFAULT present path** (MAILBOX; the readback
  and its two full-frame copies no longer run). `CW_VK_NO_SWAPCHAIN=1` is the control arm.
  Swapchain follows window resizes; `CW_WINDOW_SIZE` / `CW_WINDOW_MAXIMIZED` make the window
  a controlled variable. **`CW_VK_RES=2560x1440` / `CW_VK_RES_SCALE=N`** — internal
  resolution as an integer multiple of the title's 1280x720.
- **Part 55** — **one thread budget for the whole runtime, sized from PHYSICAL cores**
  (`cpu/thread_budget.*`; on the operator's 8-core machine: 3 workers granted, machine
  stays usable); the per-frame stream cache, shader table, cross-frame store index and
  texture cache all become flat open-addressed tables; tables pre-sized with every grow
  counted; per-window ALU constant-copy memo; `CW_VK_VRAM_STREAMS=1` arm (geometry in
  device-local memory — an arm, not the default).

### Gates run here

Build + link clean first try; `cw_runtime --smoke` passes; an autonomous DebugJump run
reached in-game (swapchain, thread budget, fps-cap lines all visibly engaged — the rename
gate every imported `CW_` arm must pass); then the operator's own 1440p session, quoted
above. **Not re-measured here**: the individual per-item A/Bs (each has its Case Zero
control arm renamed and kept, so any one of them can be re-litigated on this title if a
regression ever points at it).

### Two defaults changed by this import — what to watch

1. **Pacing**: the title now runs at its 60 fps configuration instead of the 30 fps ladder.
   Case Zero registered and refuted "the cap doubles simulation speed" (their part 49);
   taken on the sibling's evidence — same engine — and nothing in the operator's session
   contradicted it. If sim speed ever looks wrong, `CW_FPS_CAP=30`.
2. **A2M dither** (`CW_VK_A2M_MODE` default 2, per-sample). Case West has no outdoor
   foliage, so the screen-door trade that motivated mode 1 there may never apply here.
   Operator saw no regression.

---

## 3. The non-RT block — parts 56-61, and the progress-widget fix

| | |
|---|---|
| **Imported** | 2026-08-23 (part 5), commit `04f42e3` |
| **Source** | Case Zero `444631f..5b9fbba` — every non-RT commit of parts 56-61 |
| **Method** | per-file `git diff` patches with the `CZ_` -> `CW_` rename applied to the PATCH TEXT (so string-literal arms survive); one include conflict, resolved by keeping both sides |
| **Why that boundary** | **every non-RT commit precedes the first ray-tracing commit** (`4cc4f4a`), so a single cut takes all the fixes and no RT. The operator ruled RT out (2026-08-23); there was no RT code to strip because none was ever brought across |
| **Re-measured here?** | **YES — the progress-widget defect is CLOSED and the mechanism named by A/B.** See finding 60 |

### What it fixed, and the arm that proves it

**The PP bar and the mission progress bar render.** The mechanism is `cf62229`, the
small-packed-texture read: a texture whose shorter dimension is <= 16 texels packs its
whole chain into one tile with `mipAddr = 0`, and level 0 was being read at the tile
origin instead of its packed offset. The bar strips are 32x1.

```
default                   both bars RENDER
CW_VK_NO_PACKED_SMALL=1   both VANISH (the pre-import picture)
```

Also in this block: the **stencil test** (never honoured before — ~18% of a gameplay
frame enables it), **front face = CW** as the default, guest **polygon offset**, **user
clip planes**, **aspect-correct presentation** (black bars instead of stretch),
**deferred image retirement**, and the F8 burst instrument.

### The Visuals menu

`host/settings.{h,cpp}` and the panel layout in `host/window.cpp` came across unmodified.
Case Zero's guest-side half (`cpu/pc_options.cpp`, 959 lines) did **not**: this port
writes its own `cpu/pc_options_cw.cpp` carrying only the default path (~120 lines of it),
because the other ~840 are the native-screen experiment and hold nearly all of that
file's guest exposure — five hooked functions, three data addresses, and **a hardcoded
`.text` bound that is wrong for this title in the safe direction** (gotcha 3).

The one thing it needs is derived rather than transcribed: the `"OptionsVisual"` name
hash, computed by calling **the title's own** `sub_827815D0` on our own image's string.

**Deliberately not ported:** `cpu/camera_fov.cpp` (100% sibling addresses, including a
link-register value identifying one call site) and `tools/gen_pc_options.py` (the
native-screen arm's repacked asset, which also carries Case Zero's string-id and `.big`
layout assumptions).

### Not imported from this range at all

Everything from `4cc4f4a` onward — Case Zero's parts 62-71 ray-tracing work (RT shadow
route (a) and (b), BLAS/TLAS plumbing, the factor pass, the sun oracle, the occluder
census) and the two settings commits that add RT rungs to the shadow row (`403f6c8`,
`f622955`). Operator's instruction: it does not work there yet. Watch those parts and
import if it closes.

---

## 4. The post-RT performance work — parts 72-81, with ray tracing stubbed inert

| | |
|---|---|
| **Imported** | 2026-08-27 (part 5), commit `03dc55e` |
| **Source** | Case Zero `ef52c7b..HEAD` — 56 runtime commits, everything after their *"PARK the RT shadow rows, and repoint the project at performance"* |
| **Re-measured here?** | **YES** — 215-252 fps at ~1,350 draws/frame **with the profiler running**, `rt 0.0%`, HUD and progress bars unchanged, smoke gate passes |

### Why this one needed a different technique

Parts 1-3 of this table were range cuts: `git diff A..B`, rename the patch text, apply.
**That stopped working here.** This work is written on top of the ray tracing of their parts
62-71, which this port deliberately does not carry, and it calls into it from ~57 sites
across the draw path, the frame roll and the exit census.

```
sequential cherry-pick   FAILS AT COMMIT 1 (it folds the RT-era per-draw hooks)
one flattened diff       73 conflicts
three-way merge          1 conflict in ~26,000 lines, and it was additive
```

The merge that works:

```
base   = sibling@<our last import point>, renamed CZ_ -> CW_
theirs = sibling@HEAD,  renamed, with the unported namespaces replaced by stubs
ours   = our current file
git merge-file ours base theirs
```

### The stubs — keep the seam, drop the feature

```
namespace rtshadow   3,396 lines -> 156      namespace rtfactor   953 lines -> 21
```

Hard-false gates (`Active`, `RouteB`, `MenuOffersRt`), `TierThisFrame()` = 0, no-op
collectors, census globals left at zero so the exit report prints honest zeros, and
`PrintCollectorCensus` says out loud that nothing was collected — a silent census and a
census that found zero are different claims (gotcha 25). `R->rtEnabled` is hard false, so
the device stops requesting ray-query extensions no code uses; the capability **probe**
still runs and still reports.

**Deleting the call sites instead would fork this file from the sibling permanently** and
make every future import a hand-merge. The stubs' headers say exactly what un-parking needs.

### What came with it

A persisted `VkPipelineCache` (this renderer never had one); **texture image
suballocation** — one `vkAllocateMemory` per texture was **71%** of the texture decode;
batched texture-upload submits (2,432 submit-and-waits became one per burst); image-barrier
masks derived from their layouts (−11.9% at crowd load in the sibling); the stream store
starting **at its ceiling** so growth cannot hitch; a first GPU-side pass breakdown
(`CW_VK_GPU_PASSES`); a per-frame CPU/GPU profiler; and **per-entry durations in the
synthetic input sequence** (`NAME@MS`, e.g. `A@300`, `NONE@2000`) — which is what lets a
recipe reproduce a human instead of a metronome.

### The Visuals panel's shadow row

The merge pulled in their six-rung version (our base predates it, so it read as an
addition). **Cut back to LOW / MEDIUM / HIGH**, with the three RT footer reasons dropped —
operator's instruction, and the configuration Case Zero itself ships since their part 71.

---

## 5. The parts 83-93 campaign: performance, real MSAA, native keyboard/mouse, the release infrastructure

| | |
|---|---|
| **Imported** | 2026-09-03 (part 8) |
| **Source** | Case Zero `adca819..ecb6775` (their parts 83-93), plus `2bcf396` (the MSAA 2x default flip, committed there the same day) — ~9,300 runtime lines |
| **Re-measured here?** | Mechanisms YES at first boot (see below); wall-time A/B via the soak pipeline, results in this row's addendum |

### What came across, and its state here

* **Their part-89 parallel recorder** ("resolve serial, record parallel": the pump
  deposits fully-resolved DrawCaptures; 512-draw chunks record on the 3 shared
  guard-pool workers into self-contained dynamic-rendering instances; one ordered
  submit). **This SUPERSEDES our part-7 stack** (per-range secondaries + deferred
  replay): their design measured −1.80 ms at their crowd where ours bought +0.35, and
  our own 2c flip already proved worker recording under a range partition is null
  (finding 70) — their capture/record split is exactly what removes the reason it was
  null. `gpu/parallel_record.cpp` is parked out of the build with a header note;
  `CW_VK_NO_PAR_RECORD=1` is the serial control arm. The part-8 reuse census
  (`af8b5d6`, never run) retired with the DrawTicket it hooked — its question was
  answered by their part-87 census (93-94% of crowd draws differ only in ALU
  constants), which is also why the four-cell census plan was cancelled.
* **Deferred scoped clears** (their part 90, WITH the `6c50716` surface-footprint
  fix): clears latch at resolve time and emit into the next pass's first instance.
  ~978k clears deferred in one title-screen boot here; `CW_VK_NO_DEFERRED_CLEAR=1` /
  `CW_VK_DEFER_FULL_RECT=1` are the bisection pair.
* **Write-extent-bounded dynamic constant gather** (their part 88): first boot here
  moved 4.25 GB where full copies were 23.05 GB (**−81.6%**; they measured −84%), and
  our own shader sidecars confirm the target class: 20 VS with dynamic exprs, ALL
  `vc({8,9,10}+a0)`, zero outliers. `CW_VK_NO_BOUNDED_DYNAMIC=1`, verify/poison/fill
  arms as theirs.
* **Projection-patch memo** (their part 88): 99.9% MRU hit rate here at first boot —
  the same figure as theirs. `CW_VK_NO_PATCH_MEMO=1`.
* **Real MSAA — `CW_VK_MSAA`, DEFAULT 2x** (their part 93 + the operator's default
  decision): truly multisampled EDRAM, resolves at RB_COPY, SAMPLE_ZERO depth
  resolve. Engagement verified both ways here (290k colour + 30k depth resolves at
  2x; `=1` boots the single-sample control, announced). Their verdict transfers as
  THEIR measurement: works as game-wide AA, does not fix their hair flicker.
* **Hair-flicker diagnostic arms** `CW_VK_NO_BLEND_DEPTH_WRITE` / `CW_VK_DEPTH_FLOAT`
  (their part 92) — both off by default, imported as the diagnostic kit.
* **Live internal-resolution apply** (their part 91): the Visuals panel's resolution
  row steps a PENDING value, X applies at the frame boundary (the placement that fixed
  their freeze). Ported by hand into our `pc_options_cw.cpp` (our panel is our own
  RE); rows grew to 8 with MOUSE CAMERA / MOUSE SENS.
* **Native keyboard/mouse** (their parts 91-92): all guest addresses RE-DERIVED on
  this image — the record is `docs/native-kbm-import.md`. First boot: verify OK, 93
  bindings resolved 0 bad, 86 spliced (their exact count). Key-cap prompt icons
  generate and serve (`tools/gen_kbm_icons.py`, part 8).
* **KB/M struggle-prompt flash** (their parts 95-96, `c23f155`/`80596ec`/`67a25a3`,
  imported 2026-09-05): the zombie-grab QTE ("push the zombie off") is
  hud_infobar's w_zombie_grapple, a 3-frame stick-wiggle cFEBitmapList — legending
  `analog_move_left`=A, `_right`=D, `_center`=blank makes it flash A↔D under
  keyboard with no runtime code, and id 4049 "LS "→"MASH" + "LEFT STICK "→"A / D
  KEYS " relabel it. All pieces verified present on THIS image before the port
  (glyphs exist, id 4049 == "LS ", "LEFT STICK " unique, .bcs is the {n;ids;offs}
  model with offs[0]==header). Generator gates pass; bank 25/139 patched, under the
  501,900 pin. `tools/gen_kbm_icons.py`.
* **The release infrastructure** (their parts 83-86): in-process shader translator
  (`--translate-shaders`; **byte-identity gate run here: 480/480 .spv identical** to
  the Python-built cache; sidecars regenerated with the new aluConsts fields the
  gather needs), first-boot disc shader prebuild, exe-anchored paths, first-run gate,
  in-process STFS extract, **saves in the OS location** (`~/.local/share/Dead Rising 2
  Case West/`, migration verified here on the operator's real save).


### Addendum — the local wall-time A/B (2026-09-03, preliminary)

`p8_parrec_on` (3 accepted) vs `p8_parrec_off` = `CW_VK_NO_PAR_RECORD=1` (2 accepted),
one binary (`sha=8eb792bfb41bd48e`), both arms at the new MSAA-2x default, verdict via
`cw_trace_band.py` (91,822 frames): **frame-weighted +0.7%, NON-monotone** — the
decisive 6,500-7,000 band reads −4.6% and 5,500-6,000 reads +8.2%, mixed signs =
composition noise, not a real change. The GPU column says why: at the crowd, wall ≈
GPU + ~1.4 ms in BOTH arms — **this title's crowd is GPU-BOUND under MSAA 2x**, so a
CPU-side recorder cannot convert (their part-90 flip warning, arrived here on day
one). The recorder stays default on the sibling's −1.80 ms proof at a CPU-bound
crowd plus its own order-gate correctness; the pre-registered follow-up, if anyone
wants a local CPU-regime price, is the same A/B with `CW_VK_MSAA=1` on BOTH arms.
The chain was stopped at 3v2 (operator wanted the machine); 3v3 completion is a
five-minute errand, not a blocker.

### Not imported

* `debug_tunables.cpp` delta (their level-cap-50 / skill-grant work) — Case Zero
  demo-progression specifics; our `debug_tunables_cw.cpp` is untouched.
* `camera_fov.cpp` + `96c3b95`'s property censuses — per-title RE (backlog item).
* Their uncommitted working-tree work (shadow_distance.{cpp,h},
  patch_char_idmap_hlsl.py) — unfinished there; watch for the commit.
* Release packaging scripts / CI / prewarm seed — their bundle's; revisit at release.

### Method

The proven three-way merge, one step further: base = CZ@adca819 renamed with our RT
stubs swapped in; theirs = CZ@ecb6775 same treatment; ours = our file **with the
part-7 record stack reverted** (its 2,318-line restructure is what their recorder
replaces — merging both would have produced 32 conflicts; without it, ZERO). Our
pre-stack local work (fast-retry backoff, mid-walk rptr, WAITWORLD, all instruments)
survived the merge intact.

---

## PENDING — defects known to be Case Zero's, waiting on a fix there

**These are NOT to be investigated in this port.** They were reported here by the operator
(2026-08-16, the Case 1-3 session, finding 33) as pre-existing and already known in the
sibling. Re-deriving them here would duplicate in-flight work and risk landing a different
fix for the same defect. Watch the named item, import when it closes, add a row above.

| defect here | Case Zero item | state there (checked 2026-08-16) | what to watch |
|---|---|---|---|
| ~~**Decals not rendering properly**~~ | ~~**00m**~~ | **FIXED — operator's statement, 2026-08-30** (part 7's close): the decal defect no longer shows. Mechanism not established here — most plausibly resolved by one of the imported/landed renderer changes since 2026-08-16; if the sibling's 00m closes with a named fix, diff rather than assume. | nothing — closed |
| ~~**Performance**~~ | ~~**00l**, parts 47-48~~ | **IMPORTED 2026-08-18 — row 2 above.** The campaign ran to their part 55+ and came across wholesale. | further perf commits there; `git log 444631f..HEAD -- runtime/` in the sibling gives the delta |

Their likely handle on decals, recorded so it is not re-derived: decals are a separate draw
pass with their own blend state, so a draw census plus draw-ID on a frame containing one
should name the draws in a single capture — and the title screen / menu backdrop is worth
checking first for a self-servable repro (gotcha 319).

**Note for this port specifically:** gotcha 319 matters more here than in Case Zero now.
Past Case 1-3 this port has **no Xenia ground truth at all** (finding 33), so a defect that
reproduces early — on the title screen, in the menus — is worth far more than the same defect
found in late content, where nothing can adjudicate it.

### Not imported from the same neighbourhood

Case Zero's working tree also carries **uncommitted part-47 performance work** on this file
(a three-way split of the `record` profiler phase, and a four-lane `GuardFold`). **Not
imported**: it is unfinished, it is performance rather than correctness, and this port has no
performance measurements of its own to justify it yet. Revisit when Case Zero commits it.

## Mouse camera ALWAYS ON (part 9, 2026-09-05) — from Case Zero's release session

**Source**: Case Zero retired its `mouse_cam` toggle ("the mouse camera is always
on now") — settings.cpp's retired-key comment and window.cpp's focus-only `wantRel`.
**Landed here**: operator instruction 2026-09-05, "put the mouse always on from Case
Zero in here."

The mouse camera no longer needs the Visuals MOUSE CAMERA row switched on; capture
follows window **focus** alone (released while a panel wants a visible cursor or
focus leaves — a pad player who never moves the mouse feeds zero deltas, so a pad
build is unchanged). Changes, mirroring Case Zero:

* `runtime/host/window.cpp` — `wantRel` drops `Settings_MouseCam()`; the Visuals
  panel loses its MOUSE CAMERA row (8 rows → 7, panel height 460 → 420); the
  keyboard-help line and the part-91 comment updated.
* `runtime/cpu/pc_options_cw.cpp` — the host-panel input handler drops the MOUSE
  CAMERA case (case 6), MOUSE SENS becomes case 6, nav modulo 8 → 7.
* `runtime/host/settings.{cpp,h}` — `mouse_cam` is a retired key (an old settings
  file carrying it parses as an ignored unknown); the `mouseCam` field,
  `Settings_MouseCam`/`Settings_SetMouseCam`, and the save-line are gone.
* `runtime/cpu/native_kbm.cpp` — the direct-camera hook (`sub_82470DC0`) gates on
  `NativeKbm_Active() && MouseDeviceActive()` alone, no longer on the toggle.

The MOUSE SENS row and `mouse_sens` persistence are unchanged. No env-var control
was added (Case Zero didn't); `CW_NO_NATIVE_KBM=1` still disables the whole KB/M
path including the mouse.

---

## §6 — Case Zero parts 98-101: the pre-release fix round (2026-09-06)

| | |
|---|---|
| **Imported** | 2026-09-06 (part 10, the release part), eight separate commits |
| **Source** | Case Zero `55a9d4e`, `0c50a4d`, `49c895c`, `684bff1`, `aea4292`, `42d558d`, `d78ebf6`, `cc05d05`, `0fbc8db`, `95611b9` — their parts 98-101, i.e. everything behind their v1.0.1 |
| **Why now** | The operator's call: *"Case Zero did a bunch of important fixes we should add to v1.0.0."* Our v1.0.0 artifacts existed but predated all of it |
| **Method** | Per-fix, one commit each, each gated separately. The async-pipeline trio applied as one patch (`git apply`, zero conflicts); everything else hand-ported with the defect **re-measured on this image first** |
| **Re-measured here?** | **YES for every one that could be** — see the per-row evidence below |

### What came across, and what proved it here

| fix | source | the defect here | gate run here |
|---|---|---|---|
| **NtReleaseSemaphore honours `maximum`** | `d78ebf6` | **Present, identical code.** Their unbounded count WAS a boot hang on a second machine (66 M releases against a guest maximum of 0x10). Our `Semaphore::Release` was theirs character for character | Headless boot reaches the title and keeps polling; 0 refusals in normal play; **POISON control** (maximum forced to 1) fires the branch and returns cleanly (gotcha 30). Added beyond theirs: a counted, announced refusal and `CW_NO_SEM_LIMIT=1` as the control arm |
| **EDRAM depth auto-negotiation** | `0fbc8db` | **Present.** AMD does not advertise SAMPLED_IMAGE for D24S8, so a sampled depth resolve is UNDEFINED there. This port has only ever run on NVIDIA — the AMD path is untested here and taken on their evidence, but the query is the device's own answer | RTX 3070 still picks D24_UNORM_S8_UINT, no warning; `CW_VK_DEPTH_FLOAT=1` picks D32F and boots; **POISON control** inverting the sampleable test fires the AMD branch. The snapshot dump is format-aware with it |
| **Worker-budget core floor** | `cc05d05` | **Present.** The bare formula gave a 6-core machine 1 worker and a 4-core 0 | Verified by affinity mask, matching their table: 4c→2 (was 0), 6c→3 (was 1), 8c→3 unchanged |
| **RMB aims with LT, not RT** | `684bff1` | **Present** — the self-firing firearm. **Re-measured on THIS image** (`CW_KBM_TRACE=1 CW_KBM_CMD_CENSUS=1` over a gameplay route, read with the guest's own combiner enum `C_AND=1 C_OR=3`): `RAPID_FIRE_RT = X HELD **OR** R2 HELD`, so RMB's R2 satisfied it continuously | build + `--smoke`; **behaviour owed to the operator** (a mouse button cannot be synthesised headlessly). The 70 ms trigger stagger is deleted with it, which also makes the camera's "hold LT, press RB" instant |
| **Async pipeline creation** (+ pre-warm chaining, two-tier FIFO) | `55a9d4e` `0c50a4d` `49c895c` | **Present** — pipelines were created on the frame thread on a miss. Worth MORE here than there: our shipped seed is 134 keys against their 1,365 | Route with it ON: engages, 18.5 M draws, HUD intact; `CW_VK_SYNC_PIPELINE=1` control: 0 async lines; **13 draws of 18.5 M** deferred, honestly counted; validation exactly the standing 6 `topology-08773`. **No frame-time delta claimed** — the two route runs differ 1.8% in draws, above the 1.40% floor, so they are not matched arms |
| **Pre-warm seed unioned, not shadowed** | `95611b9` | **Present.** A session that parks early saved a tiny per-user file that hid the shipped seed forever after | Demonstrated rather than argued: a boot printed `128 per-user + shipped seed -> 134 keys after union`, and that same short run then saved a **32-key** file — exactly what would have shadowed the seed under the old code |
| **EXIT GAME quits to desktop** | `aea4292` | **Present** — `XamLoaderLaunchTitle` was an honest-failure stub, so the menu item did nothing. Both exits now share one sequence (dump counters, save the pipeline cache, `_Exit`) | build + `--smoke`; `import_stubs.cpp` REGENERATED (77 stubs, 170 real), not hand-edited. **CONFIRMED IN PLAY 2026-09-06**: the operator's own capture session ended through it — `XamLoaderLaunchTitle(NULL (dashboard), 0x100) — title requested exit; quitting to desktop`, and the pipeline cache was written on the way out (72.8 MB), which is the half of that fix nothing else exercises |
| **MASH in every language bank** | `42d558d` | **Present and BIGGER here**: we ship **eight** banks, not six, and the overlay carried only `str_en.bcs` | Byte-identity gate re-run across all eight outputs: Python reference vs `--gen-overlays`, only the version stamp differs. `kGeneratorVersion` 1→2 |

### Measured differences from the sibling, recorded so nobody assumes

* **Eight string banks, not six** — and two are not what a naive loop expects. `str_id.bcs` is an **identifier** bank (id 4049 reads `IDS_HUD_LS`, a QA aid with no prose), and `str_lg.bcs` has **zero tail slack** (its blob fills the 120,418-byte pin exactly), so MASH's extra byte cannot fit. Both are skipped **by their own evidence** — a value check and a pin check — not by a hardcoded name list. Six banks are written. `fr` ships `LS` without the trailing space, the same quirk they found.
* **`padmap.txt` is EMPTY on this image** (4 bytes, decompresses to 0), so the bindings had to be read from the live records rather than a file — which is what the census instrument is for.

### Not imported from this range, and why

* **`42f99bc` skip-intro-logos** and **`e1da647` subtitle language selection** — launcher FEATURES, not fixes. Both need this title's own data re-measured (`intro.txt` exists in our `fecmn.big`; the language IDs differ with eight banks). Deferred deliberately, not forgotten. **UPDATE 2026-09-09: `e1da647` is now imported — §7 below, with the mapping re-measured here (it did NOT differ: eight banks on disk, but the guest's ID table addresses the same six). `42f99bc` stays deferred.**
* **`082fff5` uncapped mouse-look** — that is Case Zero re-deriving **our** feature on their image, with their addresses. Nothing flows back.
* **`a1bdff6` gas-station rooftop / texture-LOD thumbnail** — a Case Zero LOCATION and a Case Zero asset hash. The mechanism may generalise and may even touch the operator's parked minor-visual list; not hunted, because that list is theirs to open.
* **The part-99/100 kernel probes** (`CZ_APC_TRACE`, `CZ_KOBJ_DUMP`, `CZ_KCALL_WHO` milestones, the streaming listeners) — diagnostics built to find the boot hang whose FIX we took. Worth having if a player reports a hang; not needed to ship.

### Addendum — the AMD machine, and what running there found (2026-09-06)

The operator pointed this session at **czamd** (`192.168.0.60`, Windows 10 Pro,
**Radeon RX 6600**, 6 physical cores) — the machine Case Zero's boot hang and
AMD depth bug were found on. It has **no toolchain at all** (no compiler, CMake,
git or Vulkan SDK), so nothing was built there: a Windows x86-64 binary is
portable, and what that machine uniquely offers is its **GPU**. The gated
`CaseWestRecomp-windows-x86_64.zip` was transferred (hash verified on arrival),
unpacked, given the operator's own package, and run.

**This is the check `release_package_windows.ps1` says it cannot make** — the
first-run flow on a machine with no dev tree — and it passed end to end:

* `[extract] done: 305 files, 1216219768 bytes` — the in-process STFS unpack;
* `[prebuild] 1322 translated, 0 already present, 0 failed` — DXC on AMD;
* overlay generation ran and the VFS served the generated banks (no Python on
  that machine, which is the whole point of the §0 road);
* boot to the title screen, polling input, **75,770 log lines with zero faults,
  zero unsupported packets/formats/imports, zero VK_ERROR, zero semaphore
  refusals**.

**The two fixes that had never run on AMD both fired, on the device's own
answer rather than a poison:**

```
[vk] device: AMD Radeon(TM) Graphics (Vulkan 1.4.315)
[vk] EDRAM depth format: D24_UNORM_S8_UINT is NOT sampleable on this device
     (AMD) - using D32_SFLOAT_S8_UINT so depth resolves are readable
[threads] machine: 6 physical cores, 12 logical cpus -> budget 3 workers
     (reserve 2, committed 3, floor 3@6c/2@4c, cap 6)
```

The depth line is the §6 import validated on the hardware it was written for —
without it this machine would have had undefined depth resolves. The threads
line is the core floor doing its job on a real player-class CPU: **that machine
would have got 1 worker** under the old formula.

**And running there found a defect nothing else would have** — a first boot
announced `saves live in ... (COULD NOT BE CREATED - saving will fail)` while
the directory had in fact been created. One shared `std::error_code`: the
migration block's `is_directory(oldRoot, ec)` overwrites the create result, and
a fresh install never HAS an old save tree, so **every clean first boot claimed
saving was broken**. Fixed in `a3d8eb3`, with the message now reporting the
directory's real state and a negative control proving it can still fire. **Case
Zero has the same bug character for character** — and since they shipped a
release with a genuine Windows save failure, this is precisely the sentence
someone hunting that would grep for.

## §7 — Case Zero part 99: subtitle language from the launcher (2026-09-09, part 11)

| | |
|---|---|
| **Imported** | 2026-09-09 (part 11), commit `c00f5cd` |
| **Source** | Case Zero `e1da647` (their part 99; the companion `42d558d` — MASH in every bank — was already here as §6's last row) |
| **Why now** | Operator: *"Add localization subtitle to the launcher like how case zero did."* |
| **Method** | Hand-ported (four files, same shape as theirs), with the ID→bank mapping **re-derived on this image** before the launcher row was ordered |
| **Re-measured here?** | **YES** — the whole point. §6 had deferred it precisely because the mapping was not known to transfer |

### What it is

Both HLE sites that answer the console language — `ExGetXConfigSetting(3, 9)`
and `XGetLanguage` — hardcoded English (`1`). They now answer from one
`CwLanguage()` helper (`runtime/kernel/imports.cpp`) that reads the new persisted
`language` key in `cw_settings.txt` (the Xbox ID; default 1), with `CW_LANGUAGE=N`
the dev arm that wins over the file. The launcher gained a **SUBTITLES** row
(ENGLISH / FRANCAIS / ITALIANO / ESPANOL / JAPANESE / KOREAN — ASCII, the 5x7
launcher font has neither accents nor CJK; the in-game text is what gets
localized). The settings loader clamps an unshipped ID to English **loudly**.

There is deliberately no in-game Visuals row: A1 shows the title asking setting 9
**once, at boot** (capture line 5861), so a live row would silently not apply.
The launcher runs before the guest and is the only honest home.

### What proved it here

* **The mapping experiment** (the sibling's §1.1, repeated on this image): one
  headless boot per `CW_LANGUAGE=N`, N=1..8, with `CW_FILE_TRACE=1`. Every run
  opened exactly ONE `str_XX.bcs`, always at `NtCreateFile #40`:

  | ID | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
  |---|---|---|---|---|---|---|---|---|
  | bank | en | ja | **en** | fr | es | it | ko | **en** |

  3 (German) and 8 (Chinese) are Xbox IDs with no bank on this disc and fall back
  to English, so the launcher offers six. The image's own suffix table at
  `0x8206CFC4` reads `ko ja lg es it fr en` and the format string `%s/str_%s%s`
  is at `0x820BD107` — recorded, not used: the mapping came from the experiment.
* **The persisted path, not just the env**: `language=4` written into
  `cw_settings.txt` with no env set opened `str_fr.bcs`; `language=3` printed
  `[settings] language=3 is not one the disc ships (1/2/4/5/6/7) — using ENGLISH`
  and opened `str_en.bcs`. The operator's settings file was restored byte-identical
  (sha256 checked) afterwards.
* **The kernel-order gate**: `tools/kernel_call_diff.py` against A1 for the
  `language=4` boot and for a same-binary English control — the two reports are
  identical except for the log filename. The setting changes a VALUE, not the call
  sequence.
* **The overlay interaction**: the ja and fr boots both served their bank from the
  KB-PROMPT overlay (`assets/game_kbm/data/frontend/str_{ja,fr}.bcs`), so a
  non-English player gets the MASH rewrite §6 already put in every bank.

### Measured differences from the sibling

None in the mapping. The disk has **eight** banks here against their six, but
the guest's ID table names the same six languages; `str_id` and `str_lg` are not
reachable through a console-language ID. Same file number (#40) is a coincidence
of a shared boot order, not a claim.

### Found beside it

The launcher header and the debug-menu heading still read **CASE ZERO** — a
sibling string literal the transplant's `CZ_`→`CW_` rename gate never covered
(it checked instruments, not display strings). Fixed in `644c9b7`, its own commit.
Gotcha 325's class: grep transplanted code for the sibling's string literals.

### Still owed

* ~~**The eye pass**~~ — **OPERATOR-CONFIRMED 2026-09-09 ("Yeah it works")**: a
  launcher session picked FRANCAIS, the run opened `str_fr.bcs` and nothing else,
  the setting persisted as `language=4`, zero faults in the log. **Then KOREAN and
  JAPANESE, one launcher session each (same day): "korean sign worked well",
  "Japanese also works"** — each run opened only its own bank, zero faults. The
  CJK glyph question the sibling left open is CLOSED here: `arialko.bcf` /
  `arialutf.bcf` in `data/system/{480,720}/` render them. Three of six languages
  eyeballed; fr/ko/ja cover both font paths (Latin and CJK).
* **Unreleased**: this lands AFTER the v1.0.0 tag. It ships with the next artifact
  build alongside the 688-key pre-warm seed. Neither is in the staged artifacts.
* `42f99bc` (skip-intro-logos) remains deferred — different mechanism (a data
  patch on `intro.txt`), needs its own recon here.

## §8 — Case Zero parts 102-109: the post-release fix round (2026-09-09, part 11)

| | |
|---|---|
| **Imported** | 2026-09-09 (part 11), the commits listed at the end of this section |
| **Source** | Case Zero `95611b9..28de2f8` — 83 commits, their parts 102-109, everything behind their v1.0.2 and the three player-report fixes after it. Runtime delta ~6,000 lines over 56 files |
| **Why now** | Operator: *"Did a lot of fix on Case Zero implement them here."* |
| **Method** | The part-8 three-way merge again: base = CZ@`95611b9` renamed (`CZ_`→`CW_`, `cz_`→`cw_`, `cz-recomp`→`cw-recomp`, the display strings), theirs = CZ@HEAD same treatment, ours = the working tree. `git merge-file` per changed file: **~30 conflicts in ~6,000 lines**, every one at a seam this port keeps deliberately (the RT stubs, the absent golden texture store, the absent skip-intro-logos and shadow-distance features, our own address blocks, our own save-diagnostic fix). Per-title addresses RE-DERIVED here by byte-shape search before any hook was wired |
| **Re-measured here?** | Engagement of every default and every control arm, one headless boot each; the vertex-recipe pass gated by byte identity against the runtime-dumped cache; validation clean at 16:9 and 16:10. **Behaviour owed to the operator** for the input fixes (a pad and a mouse cannot be synthesised headlessly) |

### What came across, and what proved it here

| fix / feature | source | state on this image | gate run here |
|---|---|---|---|
| **Controller vibration** (XamInputSetState → the window thread → `SDL_GameControllerRumble`; change at once, held level refreshed every 250 ms) | `d6a967c` | **Present, identical stub**: our `XamInputSetState_x` logged the motor words and discarded them | Boot with a pad attached: `[host] rumble: change -> SDL_GameControllerRumble(0, 0) = 0 (has-rumble: yes)`. `CW_NO_RUMBLE=1` prints its OFF line. **Felt behaviour owed to the operator** |
| **The rumble tick at 30 Hz of real time** (effect durations are counts of 30-fps frames; at 110 fps every hit was 27 ms) | `e8cad35` | **Present — and the four functions RE-DERIVED here**: the tick `sub_828003D8` (theirs `sub_82805A58`), SetMotor `sub_82801130`, Send `sub_82801160`, StopAll `sub_82801210`, each found ONCE by its instruction bytes and read instruction for instruction; effect table `0x82AF0880`; the pad vtable has one extra slot here (SetMotor vt+0x58, Send vt+0x5C). Chain above the tick: `sub_828008C8 ← sub_82491868 ← sub_824A46A8` | `[rumble] the title's rumble tick (sub_828003D8) runs at 30 Hz of real time`; `CW_RUMBLE_TICK_HZ=0` prints the per-frame control line. `CW_RUMBLE_TRACE=1` is the bounded probe (their 248 GB lesson kept) |
| **Samplers honour the fetch constants' clamp modes** (address modes were REPEAT since their part 41 — a screen-space blur read the far edge; their "light's glow on the opposite side" report) | `3f557d4` | **Present, shared decode** (`SamplerIndexForFetch` keyed on filter/aniso only) — Case Zero's characteristic "experiment deferred on purpose", inherited whole | First boot: 7 distinct samplers, **four of them clamp/clamp** (`#2 #4 #5 #6`), three wrap/wrap — so the title DOES ask for clamping here and was not getting it. `CW_VK_NO_FETCH_CLAMP=1` prints `forced wrap`. Validation: no new VUID |
| **Scene-transform classifier admits the door-transition camera** (unit-row tolerance 0.004 → 0.01; their 21:9 door stretch) | `63913ab` | **Present, shared code** (`SceneXformForm`). The 1.0024 view-row norm is a Case Zero measurement of the same engine's door camera; not re-measured here (no headless door), taken with its arm | `CW_VK_XFORM_STRICT=1` restores 0.004. The F9 census gains `xf= bEff= n0= n1= n3=` per draw and `[fov-composite]` change lines under `CW_VK_FOV_CENSUS` |
| **MSAA as a SETTING** (`msaa=0|2|4` in `cw_settings.txt`, default 2; a row in the panel — starred until relaunch — and in the launcher; `CW_VK_MSAA` still wins) | `1467d7b` | **Ported by hand into `pc_options_cw.cpp`** (our panel file; theirs is `pc_options.cpp`): row 4, panel now **8 rows**, `%8` cycling; launcher row from the merge | `[vk] msaa in cw_settings.txt — EDRAM is MULTISAMPLED at 2x ... [the 2x default]`; with `CW_VK_MSAA=1` the env wins and says so |
| **16:10 resolutions — NARROW MODE** (world vert-plus inside a widened frustum, UI letterboxed at full width, clip planes mirrored; aspect floor 16:9 → 16:10; launcher ladder + 1280x800/1920x1200/2560x1600) | `a084700` | **Renderer + settings halves present.** The GAME-SIDE half (`camera_fov.cpp`, the roaming camera widened by 1/k for culling) is **absent here as it is for 21:9** — backlog item 1, recipe transfers, addresses do not. So 16:10 here has the same culling caveat 21:9 already has | **Engaged and counted** at `CW_VK_RES=1920x1200`: `draw: raw projection letterboxed to 16:10 (narrow) 475450`. The COMPOSITE form's counter is ZERO in this boot and that is not a failure — it is the world's view-projection form, and a headless title-screen run never reaches the world. **The composite half of narrow mode is therefore UNEXERCISED here** and rides on the sibling's evidence until someone plays at 16:10 |
| **A windowed window follows the internal resolution** | `c0ff3d1` | Present (merge) | Not exercised headlessly beyond the boot; the log's window line |
| **Mouse-wheel notch: the release is carried to the tick after its press** (press+release in one level-sampled tick was no press — "two notches per item") | `390f09d` | **Present, shared feed code** | build; `CW_KBM_NO_TAP_SPLIT=1` control. **Owed to the operator** |
| **Minigame face buttons follow the button art** (MINIGAME_Y on Q, A on SPACE, B on E) | `b92880d` | **Present**: `kbm_default_map.h` is the shared DR2-PC keymap; the chips draw the same caps here | build; **owed to the operator** (the grapple QTE) |
| **Q drives the controller's BUTTON_4 source on key edges** (their "tell the survivor to wait here": a padmap record already full of two sources is unreachable from a key line) | `28de2f8` | **Mechanism present** (`LookupName(..."BUTTON_4")`, resolved at run time on our token table). Case West has no survivors to send anywhere, but every padmap line reading Y now works from Q | `[kbm] Q drives the controller's BUTTON_4 source (edges only): token N`; `CW_KBM_NO_KEY_BUTTONS=1` control |
| **The KB/M glyph scan was the busiest thread in the process** (150 s of memchr+memcmp on a core beside the pump in every run since their part 92 — ours since part 8): 64-aligned multi-probe pass, rarest-byte memchr finder, physical arena first, worker at low priority | `bbba9f6` `f08cdf3` | **Present, identical scan.** Every crowd number this port has quoted since part 8 was taken with that sweep running (their gotcha 535 applies here verbatim). The string-bank half of their change (`ScanForStrBank`) does NOT exist here — our struggle-prompt fix went through the string-bank overlay, not a live memory swap — so that function was dropped at the merge | `[kbm] device-follow scan: aligned pass located 26 of 26 glyphs (29 copies) in 63.4 ms` / `END, 0.063 s`. `CW_KBM_SCAN_LEGACY=1` is the old sweep |
| **The Draw Thread's FENCE wait parks on a futex** instead of spinning (their part 107 item 2; woken from the executor's store site) | `c324bfa` | **Present — both functions RE-DERIVED here**: the loop `sub_825B5FB8` (theirs `sub_82845160`) and the body `sub_825B7668` (`sub_8283C6C8`), each found ONCE by byte shape; every device-struct offset (0x2A90/0x2A9C/0x2ABD/0x2A88/0x2B00/0x3460) and the 0x1388 hang check identical; nested helper `sub_825B6DC0` | `[fencewait] the Draw Thread's fence wait PARKS ...`; `CW_FENCE_PARK=0` prints the SPINS line. **Engagement gate PASSED** (`CW_FPS_LOG=5`, title screen, 320-355 fps): per frame `body 2.9-3.4 | parks 2.9-3.4 (woken 1.9-2.4, timeouts 1.0, **MISSED 0.0**, eagain 0.0) | contended 0.0 passthrough 0.0 | stores seen 23.8-30.2, wakes 2.9-3.3` — the sibling's shape (their crowd: ~6 parks, ~2 woken, ~4 timeouts, 0 missed). Zero missed is the one that matters: no park ever slept through a fence that had already passed |
| **Four-core machines get THREE workers** (floor 3@4c+; their operator's instruction for the Ryzen 3 3100 class — the same operator) | `4d9cfc6` | Present (merge; our §6 floor comment updated in place) | `[threads] ... floor 3@4c+` in every thread report |

### The validation verdict, against the old binary run NOW (gotcha 50/51/86)

Not against a remembered number: `runtime/build-release/cw_runtime`, the **pre-import**
binary from 2026-09-06, was re-run today under `CW_VK_VALIDATION=1` beside the new one.
Both report **4 validation errors, all `VUID-VkGraphicsPipelineCreateInfo-topology-08773`**
— the standing baseline §6 recorded. The 1920x1200 (16:10) boot reports the same 4 and
nothing else, which is the gate the sibling's narrow mode asked for: *clean of anything
new*, not clean.

**Stated exactly, because the arm's own reach is part of the result**: the validation layer
slows the boot enough that all three runs were killed by their `timeout` before the exit
counter block, so each covers instance/device bring-up, swapchain and pipeline creation —
where all four errors live — and the frames it reached, not a full session. The engagement
counts quoted in the table above come from the unvalidated boots, which do dump.

| **Async boot pre-warm on 1..4 workers, BELOW_NORMAL priority for the spare tier**; the thread report names every pool (pipeline / translate / audio / xma) | `fcfd4ef` `ab80b87` | Present. Worth more here: our seed is 688 keys | `pipeline pre-warm: 696 of 696 queued to the background worker (async boot warm)`; `pipeline 4 outside the budget (... BELOW_NORMAL priority for the speculative warm ...)`. `CW_VK_SYNC_PREWARM=1` / `CW_NO_LOW_PRIORITY=1` controls |
| **Vertex-shader RECIPES + the first-run VERTEX pass** (102/104 runtime VS are a disc template + 2-32 patched dwords there; the pass reproduces them at first run so the seed can build every pipeline before the first frame — their session-one pop-in) | `0cd57ff` `370d02c` `c43fdc2` | **Re-derived on THIS title's data**: `tools/vs_recipes.py` over our `deadrisingepilogue-vs.big` (145 templates) and our 109 dumped runtime VS → **107 recipes, 2-31 dwords each, the same two engine-synthesised shaders without a template** (`vs_539ea9e0…`, `vs_a4ae7c2b…`), **0 orphans** in our 688-key seed (74 distinct VS, 74 producible). `tools/release/vs_recipes.bin` is ours, 11,276 bytes | **Byte-identity gate**: `--build-shader-cache` into a scratch dir → `107 runtime vertex shaders reproduced, 0 refused`, and all **107 `.spv` byte-identical** to the cache translated from the runtime dumps (389/389 pixel shaders present in both also identical). `CW_NO_VS_RECIPES=1` is the pixel-only control |
| **The log file** (`cw_runtime.log` beside the data root, a descriptor-level stderr tee drained on every exit path incl. the crash reporter; text mode on Windows) and **`cw_runtime --diag`** | `5b56039` `31e035c` `88fca99` | Present (new `host/log_file.{h,cpp}`; the packaging scripts strip the logs from the stage) | `--diag` exit 0, 69 lines: glibc 2.43, Wayland, both displays, the RTX 3070 with the required-feature table, D24S8 sampleable, 2x MSAA; `cw_diag.txt` written. Every boot: `[log] writing a copy of this output to .../cw_runtime.log`. `CW_NO_LOG_FILE=1` control. Both files gitignored |
| **Prefer SDL's Wayland driver** when the session offers one (their Wayland+NVIDIA XWayland path presented at exactly 1 fps) | `79ef1b7` | Present | `[diag] sdl: video-driver hint: wayland,x11 / video driver that took: wayland`; `[host] window ... on SDL video driver 'wayland'` |
| **Window title = the game's name + fps; the window wears the title's own dashboard tile** (`X_IMAGEID_GAME.PNG`, decoded by a new self-contained PNG reader; never shipped) | `482b47f` | Present (new `host/png_icon.{h,cpp}`); the file exists in our unpacked package too | `[icon] window icon: .../X_IMAGEID_GAME.PNG (64x64)`; on Wayland SDL2 takes no icon and the log says so |
| **The cross-frame stream store gets a DEVICE-LOCAL MIRROR** (their part 106: the crowd's device frame at 1080p was ~4.5 ms of vertex/index fetch over PCIe; 8.84 → 4.0 ms there) | `544ccf2` | Present, ON by default | `stream store MIRROR: 1024 MB of the 1024 MB store twinned in video memory`; exit: `persist hits bound the MIRROR 100.0% of the time (5,774,480 dev, 0 host)`. `CW_VK_NO_STORE_MIRROR=1` control. **No frame-time claim here** — not measured on this box this part |
| **GPU-decomposition instruments** (`CW_VK_GPU_STATS`, `CW_VK_NULL_PS`, `CW_VK_SCISSOR_1PX`, `CW_VK_TRI1`, `CW_VK_VRAM_STORE`) **and the pass-extent census fix** (blind since their part 89 under parallel record — ours too, since part 8) | `ff286b9` `e4a59e8` | Present (`gpu/null_ps_spv.h`, `tools/null_ps.hlsl`, `tools/gen_null_ps_shader.sh`, `tools/gpu_split_window.py`) | build; not exercised |
| **Audio packets carry a timestamp** (no more `Could not update timestamps` 30x/s); the audio threads named `cw-xma-decode` / `cw-audio-pump` | `c21f6e6` | Present (the thread names were a sibling literal in the merge — `cz-` — fixed by hand) | 0 `Could not update timestamps` lines in the boot log |
| **AppImage data root** (`$APPIMAGE` beside the file, guarded by the exe being inside `$APPDIR`), the **old-base Linux build** (Ubuntu 22.04 / glibc 2.35 in a podman container, SDL2 + LGPL ffmpeg with nasm built inside), **`release_package_appimage.sh`**, the icon | `7d1f279` `f610d6c` `c7ee332` | Scripts present and renamed; `tools/release/icon/cw_runtime.png` drawn by `make_icon.py` with the letters CW (our art, no Capcom byte). The `cz-oldbase:jammy` image already on this box is byte-identical in Containerfile after the rename; `podman tag` reuses it | **The old-base build itself is NOT run in this part** — it is the next artifact build's first step (`docs/release-notes-v1.0.1.md`) |
| **Issue templates** (bug report, Steam Deck) | `9e60979` | Present, renamed | — |
| **`--diag`'s depth-format decision without side effects** (`PickEdramDepthFormat`) | `5b56039` | Present — the §6 AMD row's logic, factored | `--diag` names the format it would pick |

### Measured differences from the sibling, recorded so nobody assumes

* **Every guest address differs and every one was re-derived**, none by arithmetic: the
  sibling's instruction sequences were searched for as bytes in `default_image.bin`
  (each found exactly once), then disassembled and compared line by line. The rumble
  pad's vtable has one more slot here than there. `tools/guest_callers.py` gave the call
  chains. The provenance is in each file's header.
* **107 vertex recipes here against their 102** — this title has 145 disc templates to
  their 142 and 109 runtime vertex shaders to their 104; the two template-less
  engine-synthesised shaders are the SAME two hashes on both titles.
* **Seven distinct samplers at the title screen, four clamping** — the clamp census
  is this image's own, and it is the evidence that the sampler change is not inert here.

### Not imported from this range, and why

* **The golden texture store's part-102/104 work** (background writer, `golden.pack`,
  XDG dir) — refinements of a store this port never took (§6: a Case Zero location and a
  Case Zero asset hash). Every hunk touching it was resolved to OURS and the leaked
  references removed; the decode-split profiler keeps a zeroed `golden` column so the
  next merge stays three-way.
* **`camera_fov.cpp`'s 16:10 line** — the file does not exist here (backlog item 1).
* **The RT blobs** (`rt_factor_spv.h`, `rt_shadow_spv.h`) — the stubs stay stubs.
* **Skip-intro-logos** (`boot_skip.cpp`, the settings key, the launcher row) — still
  deferred (§6); every merge hunk carrying it was dropped.
* **`tools/czamd/*.ps1`** — their czamd campaign scripts with `C:\Users\lisab\cz` paths.
* **Their `prewarm.keys`** — ours is the 688-key harvest from this title.
* **Their part 102-108 docs** (`part102-no-popin-plan.md`, `perf-plan-part106/107.md`,
  `picture-plan-part109.md`, `steam-deck-plan.md`, gotchas 514-542) — referenced, not
  copied; `docs/gotchas.md` here continues at 326.

### Found beside it

* The merge introduced **three sibling string literals** that the rename sed could not
  see — `deadrisingprologue-vs.big` (twice in `main.cpp`, once in `shader_prebuild.h`),
  the `cz-xma-decode`/`cz-audio-pump` thread names, `/var/tmp/cz-ffmpeg-build` — and
  `make_icon.py` drew "CZ". All fixed by a grep for `cz\b|CZ_|prologue|DR2CZ` over the
  merged tree BEFORE the first build (gotcha 325's rule, applied at merge time).
* `main.cpp`'s first line still said "Case Zero" from the original transplant. Fixed.

### The performance audit the operator asked for (2026-09-09)

*"You got all the performance improvement like mirror for crowd?"* — so every
performance-bearing commit in the range was checked individually against this tree by a
distinctive marker rather than assumed from the merge. **15 of 15 present:**

| item | marker checked | present |
|---|---|---|
| stream-store device-local mirror (`544ccf2`) | `NO_STORE_MIRROR`, `vkCmdCopyBuffer` at the frame top, `TRANSFER_SRC` on the persist usage | yes |
| `CW_VK_TRI1` / `CW_VK_VRAM_STORE` arms (`e4a59e8`) | both env names | yes |
| `CW_VK_GPU_STATS` / `NULL_PS` / `SCISSOR_1PX` (`ff286b9`) | all three env names | yes |
| the pass-extent census fix, blind since part 8 | reads `scissor.extent`, NOT `R->bound.scissor` | yes |
| fence wait parked (`c324bfa`) | `CW_FENCE_PARK` in `fence_wait.cpp` | yes |
| glyph scan finder + aligned pass (`bbba9f6`, `f08cdf3`) | `CW_KBM_SCAN_LEGACY`, `ScanAligned64` | yes |
| three workers at four cores (`4d9cfc6`) | `floor 3@4c` | yes |
| warm workers BELOW_NORMAL (`ab80b87`) | `ThreadBudget_SetLowPriority` | yes |
| async boot pre-warm (`fcfd4ef`) | `CW_VK_SYNC_PREWARM` | yes |
| first-run vertex pass (`370d02c`) | `CW_NO_VS_RECIPES` | yes |
| MSAA as a setting (`1467d7b`) | `Settings_Msaa` | yes |
| the clang-15 structured-binding fix (`c7ee332`) | `snapBinding` — the old-base build needs it | yes |

**The first version of that audit printed MISSING on all fifteen.** The checker was
broken, not the tree — a shell function whose test could never be true. Gotcha 25 at
small scale, caught only because a row it printed MISSING had been read as present ten
minutes earlier. A detector's own output is a claim about the detector first.

The only performance work NOT taken is the golden texture store's (`200f5b9`, `1501bb0`,
`ff48698`, `5871178`): a store this port never had, so its background writer, its pack
file and its cache-dir fix have nothing here to improve.

### The crowd A/B could NOT be run, and the reason is not the import

The mirror is ON and BINDING — `persist hits bound the MIRROR 100.0% of the time
(5,774,480 dev, 0 host)` — but **no frame-time number is claimed here**, because the
replay route no longer reaches the crowd:

| arm | peak windowed draws med | gate (needs >= 4500) |
|---|---|---|
| new binary, attempt 1 | 930 | REJECTED |
| new binary, attempt 2 | 900 | REJECTED |
| **PRE-IMPORT binary (`build-release`, 2026-09-06), run tonight** | **902** | **REJECTED** |

The control is the old binary run NOW (gotchas 50/51/86), and it fails identically. So
`config/cw_soak_route.seq` is STALE — the recorded press sequence desynchronises in the
frontend and the run never leaves the menus — and it was stale before this import. The
memory note [[debug-jump-recipe]] warns about exactly this class: recorded timings move
under the runtime and a retyped press sequence stops landing.

**What that costs**: the mirror's crowd benefit is taken on the sibling's measurement
(8.84 -> 4.00 ms GPU at 1080p there), not on ours. Re-recording the route needs the
operator to play it once; until then there is no admissible crowd A/B on this box.

### OPEN — an intermittent hang on the EXIT path, seen once, NOT attributed

The first route run did not die at its `timeout`: it printed its exit counter dump and
then sat for 18 minutes until killed. A backtrace of the live process showed the jam:

* one thread inside `write()` from stdio, holding stderr's FILE lock;
* another blocked on that same lock inside `fprintf` (the graphics interrupt pump);
* the guest's own threads blocked behind them.

So everything was queued behind one blocked write to descriptor 2 — which part 11 turned
into a PIPE feeding the new log tee. What argues against the tee being at fault: the
tee's two copies of that run (the console redirect and `cw_runtime.log`) are
**byte-identical and the same length**, so the reader was not behind when it stopped.

**Not reproduced since** — the next three runs, including the pre-import control, all
exited normally. Recorded rather than diagnosed because one occurrence is one sample.
**The cheap next test is a one-variable arm**: run the route with `CW_NO_LOG_FILE=1`
until it either hangs (the tee is innocent) or a hundred runs pass (it is not). A hang
on exit would be player-visible, so this must be settled before v1.0.1 ships.

## §9 — the launcher round, and what the sibling's AMD sittings say about §8 (2026-09-09, part 11)

| | |
|---|---|
| **Imported** | 2026-09-09, commit `28189b5` |
| **Source** | Case Zero `8b67e6a` (21:9 launcher rungs) and `e3981ad` (the pad drives the launcher), both landed after §8's snapshot |
| **Method** | Three-way merge again, base = CZ@`a9e7d95`. ONE conflict: the launcher window's height, because their launcher has ten rows and ours has nine |

* **The pad drives the launcher** — D-pad and left stick move, A selects, START plays
  from any row, B quits, each press becoming the key it stands for so the row behaviour
  is one implementation. Written for a handheld in game mode, where a keyboard-only
  modal window reads as "the game doesn't start".
* **21:9 rungs in the ladder** (2560x1080, 3440x1440, 3840x1600), ordered by height then
  width. **This one matters more here than there**: the operator's own main display is a
  3440x1440 ultrawide, and before this the only way to reach it from the launcher was to
  have the desktop already at that size.
* **AND A DEFECT OF OURS THE SAME FILE REVEALED**: the launcher window has been 720x420
  since it had seven rows. MSAA (§8) and SUBTITLES (§7) made it nine without growing it,
  so the drop-hint footer was drawn at y=416 in a 420-tall window — the line telling a
  new player where to put their game file, clipped. Now sized from the layout's own
  arithmetic (458 for nine rows) with the formula in the comment.

**Gate**: `CW_LAUNCHER_PAD_TEST` — the sibling's own idea, and the reason a machine with
no pad can still gate this. It pushes real SDL controller events through the same cases a
physical pad delivers. Run here: two DOWNs reach RESOLUTION; seven RIGHTs walk
`2560x1440 -> 3440x1440 -> 2560x1600 -> 3840x1600 -> 3840x2160 -> 1280x720 -> 1280x800 ->
1600x900`; `LSDOWN`/`LSUP` move the selection (the stick's edge-trigger); `B` quits, exit 0.

**A hazard, recorded so the next session does not learn it the hard way**: the launcher's
setters persist IMMEDIATELY, so a pad test rewrites the operator's `cw_settings.txt` (this
one walked their resolution to 1600x900). Back it up first and restore it byte-identical
after, sha256 checked — the discipline §7's language experiment used.

### What the sibling's AMD sittings say about §8's performance items

Their `8abdcda` is the closest thing this port has to third-party evidence for the work
§8 imported, and it is worth reading precisely rather than as reassurance. On an **RX
6600 at 1080p with MSAA 2x**, from a cold shader cache, their operator measured a crowd
of 7,861 draws at **70 fps median, p99 19-21 ms, 0.1% of frames above twice the median**,
and confirmed the three part-106/107 items ON AMD: the **stream store in VRAM**, the
**glyph scan at 0.128 s**, and the **fence park with MISSED 0.0** — the same three
engagement facts §8 gates here on NVIDIA, now seen on the other vendor.

**What it is NOT**: a number for this title. It is the sibling's game, their route, their
machine. It raises confidence that the imported code behaves on AMD; it does not stand in
for the crowd A/B this port still cannot run (§8's stale-route note).

### A live AMD lead worth knowing before a player reports it here

Their item 0af (`2b34148`): the **black square on AMD survives v1.0.2 and CLEARS ON
ALT-TAB / Win+PrintScreen**, which points at the **present path** rather than the rendered
image, and their "old driver" theory is refuted by their own log (26.8.1, Vulkan 1.4.315).
This port shares that present path. If an AMD player reports it here, the bisection is
theirs and is already ordered: `CW_VK_NO_SWAPCHAIN=1` first, then the present mode — do
not start from the renderer.

## §10 — the Steam Deck audit, and the glibc floor actually lowered (2026-09-10)

The operator asked whether the sibling's Steam Deck work was done here, naming the glibc
floor. Their plan is `docs/steam-deck-plan.md` §3, seven deliverables. Audited item by
item against this tree:

| their §3 deliverable | here |
|---|---|
| 1. a log file on every platform, plus `--diag` | **in** (§8) — `cw_runtime.log`, `cw_diag.txt`, gated |
| 2. the Wine / lavapipe probes | their investigation, not code; nothing to import |
| 3. REQUIRED features as a checked list, named in the log and `--diag` | **in** (§8) |
| 4. gamescope-awareness for the video-driver hint | **in** (§8) — under gamescope the Wayland hint is NOT set and the log says why |
| 5. the operator's RADV live-USB test | an operator action, not code |
| 6. a Deck test request written for a player | **in** — `.github/ISSUE_TEMPLATE/steam-deck-report.md` (§8) and now `docs/steam-deck-testing.md` |
| 7. a Deck row in the README's requirements and known issues | **in**, 2026-09-10 |

Plus the two things that make a Deck able to run this at all, both already in from §8:
**the glibc floor work** (`tools/release_build_oldbase.sh`, the AppImage script, the
`$APPIMAGE` data root, the clang-15 fix) and **16:10 narrow mode** — the Deck's panel is
**1280x800**, which this port's own resolution rule accepts exactly at its floor
(`w*10 >= h*16` is 12,800 >= 12,800) and which the launcher ladder lists.

### The floor was CODE-complete and ARTIFACT-incomplete, which is not the same thing

Everything above was in the tree after §8, and a player would still have met **glibc
2.43**, because no artifact had ever been built on the old base. That gap is the whole
of what "did you do the glibc thing" was really asking, and it is now closed:

| | before | after |
|---|---|---|
| Linux glibc floor | 2.43 (this machine's) | **2.35** (`libavutil` binds it; everything else 2.34) |
| AppImage | none | `CaseWestRecomp-linux-x86_64.AppImage`, 27,343,352 B |
| ffmpeg x86 assembly | **absent** (no nasm on the dev box) | **present** (the container has nasm) |

Built at source `7d5f42e` by `tools/release_build_oldbase.sh`, which compiles SDL2, the
LGPL ffmpeg and XenonRecomp's static libs inside the container and packages there too —
packaging inside matters, because an `ldd` on the host resolves the bundle's libraries to
Fedora's and would ship this machine's floor straight back. The container image is the
sibling's (`Containerfile` byte-identical after the rename), so `podman tag
cz-oldbase:jammy cw-oldbase:jammy` saved a 1 GB rebuild.

**Gates, and the third is what makes the first two mean anything:**

| gate | verdict |
|---|---|
| clean container AT THE FLOOR (`ubuntu:22.04`), tarball | **GATE PASSED** — full first-run flow, **1,429 shaders, 0 failures**, overlay byte-identical to the Python reference, 261 `.big` archives read, honest refusal with no game |
| clean container AT THE FLOOR, AppImage | **GATE PASSED** |
| clean container BELOW THE FLOOR (`rockylinux:9-minimal`, glibc 2.34) | **REFUSED**, exactly as documented: `GLIBC_2.35 not found (required by libavutil.so.60)` |

A gate that only ever passes has not been shown capable of failing (gotcha 30); the Rocky
9 run is that demonstration and is deliberately NOT counted as a pass.

The AppImage also self-checks three paths of its own: `--appimage-extract-and-run` with no
FUSE, the data root resolving BESIDE the image with `assets/package/` seeded, and the FUSE
mount a double-click takes.

**Still owed for v1.0.1**: the Windows leg on czwin (nothing here can build it), and the
operator's play sitting. Neither is a Deck item. **And no Deck has run this** — every row
above is a cause removed, not a success observed.

## §11 — the pre-release completeness audit (2026-09-10)

The operator's instruction: *"Make sure everything is good from case zero before we
release v1.0.1."* Not a commit sweep this time — commit sweeps are what let the defect
below hide — but four checks that come at it from different directions.

**1. Every file.** Sixteen files exist in the sibling's runtime and not here. All
sixteen are deliberate: `boot_skip` (deferred), `camera_fov` (backlog item 1),
`shadow_distance` (below), `guest_probe`/`debug_tunables`/`d3d_hooks`/`d3d_draw`
(port-pending per-title RE), `pc_options.{cpp,h}` (we have `pc_options_cw`),
`pit_gravel_tex.h` and the four `rt_*` files (a Case Zero asset; ray tracing).

**2. Every arm.** 458 `CW_*` names in their runtime against 412 here. All 46 absent ones
fall in four groups and every group is intentional: ray tracing (40), the golden texture
store (6 — a store this port never took), the parked shadow-distance experiment (2), and
per-title probes including the native-options experiment. **`CW_VK_NO_DECK_SKIP` is not
what it looks like**: it is the gas-station rooftop DECK, a Case Zero location keyed on a
Case Zero shader hash, not the Steam Deck.

**3. Every range boundary.** This port imported the sibling in ranges, and the ranges do
not meet. Each junction checked for runtime commits that fell between:

| junction | verdict |
|---|---|
| the RT era (`5b9fbba..ef52c7b`) | three non-RT commits, all the game-side FOV/culling work — the renderer half is here, the CPU half is `camera_fov.cpp`, backlog item 1 |
| parts 72-81 into `adca819` | that IS §4's own range; the release A.1-A.4 infrastructure is here |
| `ecb6775..55a9d4e` | **THE GAP THAT MATTERED — see below** |
| `55a9d4e..95611b9` | fully accounted for: §6's list, §7's language row, the deferred skip-intro toggle, and the part-99/100 boot-hang probes |

**4. The one that was actually missing.** `74ab694` — the prompt WORDING device-follow —
landed at their part 97, between the range this port took at their part 93 and the range
that resumed at their part 98. Nothing was skipped on purpose; the ranges simply did not
meet there. The defect was live here in identical form: **on a controller, the struggle
prompt said MASH**. Fixed in `db1bab5`, with two divergences their version needed here
(the bank follows the SELECTED LANGUAGE — the operator's own setting is Japanese, so
their hardcoded `str_en.bcs` would have followed nothing — and a located bank must
recognise its own regions, because two languages' id tables agree past 4 KB).

### Checked and deliberately NOT taken

* **`shadow_distance.cpp`** — CLAUDE.md's backlog item 4 said to watch for this landing.
  **It has landed, and it does not work**: their own header calls it "a NON-WORKING
  experiment", two hook targets tried, scaling the globals did not move the shadows,
  operator-confirmed, shipped off and bit-identical. Nine per-title addresses for a
  feature that does nothing. **Backlog item 4 is closed by this, not deferred.**
* **The golden texture store's part-102/104 refinements** — a store this port never had.
* **Skip-intro-logos (`42f99bc`)** — still deferred; a data patch on this title's own
  `intro.txt`, which needs its own recon here.
* **`camera_fov.cpp`** — backlog item 1, and the honest statement is that this is NEW
  per-title reverse engineering, not an import: two hooked functions and several data
  addresses, none of which exist at those addresses here. **Consequence while it is
  absent**: at 21:9 and 16:10 the renderer widens what is DRAWN but the game still CULLS
  to its own 16:9 frustum, so objects at the extreme flanks can pop. v1.0.0 has this too;
  it is a standing limitation, not a regression.
* **The part-99/100 kernel probes** — diagnostics for a boot hang whose FIX is here.

**Nothing else is outstanding.** Every other commit in every range is either imported,
inapplicable by construction, or flowed the other way (three sibling commits are imports
FROM this port).

## §12 — the ultrawide CULLING fix: game-side fov (2026-09-10, operator-verified)

| | |
|---|---|
| **Imported** | 2026-09-10, commit `5467a3e` |
| **Source** | Case Zero's `cpu/camera_fov.cpp` (their parts 62 and 108) — the MECHANISM only |
| **Why now** | Operator: *"For the culling in ultrawide we fixed that in case zero can you get it."* §11 had just named this as the one remaining absence with a player-visible consequence |
| **Re-measured here?** | **Every address. None of theirs exists here** — this is derivation, not transcription |

### The defect

The renderer's composite patch widens what is DRAWN at 21:9 (and what is drawn tall in
16:10 narrow mode), but the title's own CPU culling kept testing against the frustum the
GAME believes it has, which is 16:9. The flanks therefore showed regions the game thought
were off-screen, and scenery popped in and out there. Projection patching cannot reach it;
the game has to be handed a wider fov.

### How the three addresses were derived

| what | here | Case Zero | how |
|---|---|---|---|
| named-property binder | `sub_8236F648` | `sub_82375518` | the FOV_* registration walk at `0x82462384..0x824623CC` calls thunk `0x82395A88`, which tail-calls it |
| camera param getter | `sub_8246D1A0` | `sub_8246BF48` | its 28-byte accessor shape occurs EXACTLY ONCE in the image; no direct callers (vtable-only) |
| the fov CALL SITE | `0x8246F730` | `0x8246E31C` | a runtime census — it cannot come from static reading |

**The struct offsets are identical on both titles** — FOV_Min/+0x15C, FOV_Max/+0x160,
FOV_Default/+0x164, FOV_Rate/+0x168 — which is the cross-check that the registration walk
found the right object, not a lookalike.

**And the site is confirmed by two independent instruments**, which is what makes it a
measurement rather than a guess. The census printed exactly one distinct site:

```
[fovparam] lr=8246F730 this=A5AD5AC4 value=43.000000
```

and the OTHER hook — the property binder — printed `"FOV" obj=A5AD5930 count=1
field=A5AD5AD8`. `A5AD5AD8` is `this+0x14`, the very field that site reads. The authored
43.0 is the value the sibling measured for the same asset.

### What it does

At 3440x1440 the substitution hands the game **55.79°** in place of 43.0 (factor 1.3438):
the angle whose 16:9 frustum covers the 21:9 view exactly. The renderer narrows the
projection back, so the picture is unchanged while the culling covers all of it. **[Corrected
2026-12-29, §65: the renderer did not narrow it back on this title, so the world was drawn
stretched sideways until then.]** **16:9
with the slider at 0 is untouched by construction** — the block is skipped unless the
slider is non-zero or the aspect factor is not 1.

The field is STATE, not a constant: the authored value is captured the first time the site
fires for an object and base+N is enforced absolutely, never restored, because the game
writes its own smoothed fov back through the same node — their first form compounded to
the 120° clamp in seconds.

### Gates

* **The operator, on their own 3440x1440 display: "Seems to be working perfectly."**
* Engagement line at ultrawide; `CW_NO_GAME_FOV=1` is the control arm and announces itself.
* 16:9 default: the substitution does not run.

**NOT measured headlessly, and the reason is recorded rather than papered over**: the only
scene reachable without the operator is the ANIMATED title screen, and the replay route is
stale (§8), so a draw-count comparison between arms would not be matched arms. Two runs
were taken and DISCARDED for exactly that reason — they reached different scenes, and the
per-window numbers would have supported either conclusion. Their own culling evidence
(draws 4,984 -> 5,309 at 43->60°) stands as the mechanism's proof on the sibling.

**Backlog item 1 is closed.** The remaining deferred item is skip-intro-logos.

## §13 — Case Zero parts 109-118 and the co-op release round (2026-09-12, part 12)

| | |
|---|---|
| **Imported** | 2026-09-12 (part 12), on the `xlive-integration` branch |
| **Source** | Case Zero `a9e7d95..5102330` — 125 commits (their parts 109-118 plus the co-op parts 1-5 and the v1.1.0 release round), of which 76 files / ~21,000 lines touch `runtime/` and `tools/` |
| **Why now** | Operator: *"Did a bunch of thing on case zero need you to do it here too"* |
| **Method** | The part-8/§8 three-way merge: base = CZ@`a9e7d95` renamed, theirs = CZ@`5102330` renamed, ours = the working tree, `git merge-file` per file. The rename gained three entries the xlive work needed (`CzXlive`→`CwXlive`, `CzOverlay`→`CwOverlay`, `CzLanguage`→`CwLanguage`); the other `Cz*` identifiers (`CzDisplayMode`, `CzGuestFunc`, …) were never renamed here and stay. **26 conflicts in 6 files**, every one at a kept seam (below). The `xlive_*` files were NOT merged that way — they flowed the OTHER direction (this port wrote them; the sibling's "Mirror Case West" commits copied them) — so for those the sibling's renamed HEAD was diffed straight against ours and the three deltas taken by hand |
| **Re-measured here?** | Engagement of every default and every control arm, one headless boot each (below); **two guest-address re-derivations by a new tool** (`tools/shape_match.py`, positive-controlled on two of §8's pairs); and **one measured divergence from the sibling that changed the code** — this title does not name its threads |

### What came across, and what proved it here

| fix / feature | source | state on this image | gate run here |
|---|---|---|---|
| **`cw_runtime.log` capped at 256 MB** (166 GB of it reached a player's disk there) | `3500a64` | Present, shared code. `CW_LOG_MAX_MB=N` raises, `=0` removes | Build; the cap line is the sibling's, not exercisable in a 40 s boot (136 KB) |
| **A disabled trace re-armed itself after 2^31 draws and halved the frame rate** | `0dc554a` | Present, shared code — the same signed counter was here | Build |
| **THE TWO-CORE PUMP** (`gpu/pump_split.{h,cpp}`): the PM4 walk stays on `cw-pump`; draws, stores, swaps, interrupts and first-sight shader binds execute in stream order on `cw-draw` from ONE ordered stream against a replica register file. **ON by default from 6 physical cores or 8 logical CPUs** | `2ec17a9` `51807ff` `c4798e9` `f870eac` `4d761bf` | Present. New file, no per-title content (PM4 level). `CW_PUMP_SPLIT=0` is the one-thread control — **and it now announces itself** (the sibling's forced-off arm printed nothing; a bisection log with no `[split]` line could not be told from a build without the split) | `[split] two-core pump by default (8 physical cores)…`; per-frame `[split]` census; `[fps]` gains `walk cpu`. `CW_PUMP_SPLIT=0`: `[split] one-thread pump: CW_PUMP_SPLIT=0 (the control arm…)`, `walk cpu -1.00` |
| **Wait-any wakes per OBJECT, on the signal** instead of a 1 ms poll; **ON under the split**, the poll on the one-thread pump | `de0fd3c` `35ec03a` `f674b3d` | Present (`kobject.h` grows `AddAnyWaiter`/`RemoveAnyWaiter`; Event/Semaphore notify their parked wait-anys). `CW_WAITANY_WAKE=1/0` forces either | Build; boots on both arms |
| **The spin before the park** (`CW_WAIT_SPIN_US`, their item 4 — built, measured, KILLED, knob kept at 0) | `59fc0a9` | Present at 0 | Build |
| **THREAD PLACEMENT** (`CW_GUEST_PIN`): Main Thread, Draw Thread, `cw-pump`, `cw-draw` each on a physical core with its SMT sibling kept empty, everything else confined to the other four; a `/proc/self/task` sweep catches inherited masks. **ON by default from 8 physical cores with SMT** | `28ca89c` `a6d2c22` `30f4415` `0f726ff` | **Present — but it could not engage as imported. See the divergence below.** `CW_GUEST_PIN=0` control | `[pin] thread placement mode 2 …`, `[pin] 'Main Thread' -> cpu 15 (ok)`, `[pin] 'Draw Thread' -> cpu 14 (ok)`, `'cw-pump' -> 13`, `'cw-draw' -> 12`; `CW_GUEST_PIN=0` prints `thread placement OFF` |
| **Guest threads named on the host; their CPU per frame and their waits on the `[fps]` line** (`guest main N draw N ms/frame`, the `[guestwait]` census by kind, `CW_WAIT_CALLERS=1` by guest caller) | `fc60b48` `b01756e` `68f521e` | Present — with the same divergence: the names are bound by IDENTITY here | `guest main 7.84 draw 4.09 ms/frame`; `[guestwait] … draw: multi 5.61/2.0 fence 0.14/4.6` — the sibling's three-stage shape |
| **`CW_HAVOK_WORKERS=N`** — the title's Havok pool size hooked at its two constructors (stock 2; 4 measured there and KILLED: Main CPU −0.21 but waits +0.5, wall +0.46) | `d60a79e` | **Both constructors RE-DERIVED** (`cpu/havok_threads.cpp`): pool ctor `sub_828B9E70` (theirs `sub_828B5B60`, 155 instrs, 1.000, unique), job-queue ctor `sub_828B1CD0` (theirs `sub_828ADA60`, 309, 1.000, unique); the ONE caller of both is the physics init `sub_8282D6F0` with the same `li r30,3` / `li r29,2` at +0x68/+0xB0; **0 struct-offset differences** (the only immediate diffs are vtable `lis/addi` pairs). Stock default | `[havok] thread pool: 2 workers (stock)`; `CW_HAVOK_WORKERS=4`: `thread pool: 4 workers (stock 2)` + `job queue: 5 cpu threads (stock 3)` |
| **`MADV_HUGEPAGE` on the guest map** (the views need root's `shmem_enabled=advise`) | `c4798e9` | Present. `CW_NO_HUGEPAGES=1` control — **now announces itself** | `[mem] MADV_HUGEPAGE: private range advised, physical views advised \| THP policy: always [madvise] never \| shmem: … [never]` — so on this box the private range takes it and the views do not, as there |
| **`ProfScope`'s off-check inlined**; the phase profiler states its own coverage; the pump's CPU per frame on the `[fps]` line; `CW_VK_NO_DODRAW=1` (the serial-floor probe); `-DCW_WHOLEFUNC=1` sampled whole-function timers | `c4798e9` `ee616d2` `c1c8b1d` `514be3b` | Present, shared renderer code | `pump cpu 7.04 ms/frame (72% of a core)` on every `[fps]` line |
| **Part 109-111 opt-ins**: per-fetch-slot texture memo (`CW_VK_TEXMEMO=1`, −0.33 ms there, under its kill rule), scoped shared-constant zero (`CW_VK_SCOPED_SHARED_ZERO=1`, −0.21), the pre-zero worker (`CW_VK_PREZERO`), the pardraw census, the AVX2 register-run swap **built, gated and REVERTED there** (`03823a3` — the line was never the byte swap) | `e0f30b7` `6c9d045` `1bc3e07` `9aa3591` `4a64839`/`03823a3` | Present, all OFF by default as there | Build |
| **`CW_VK_GUARD_NTA=1`** (prefetchnta ahead of the content guard's fold — a null there) | `e6e31da` | Present, OFF | Build |
| **Codegen arms on the recompiled TUs** (`-DCW_PPC_OPT`, `-DCW_PPC_PGO`, `-DCW_PPC_LTO` — LTO and -O3 measured as nulls there) and the PGO flush hook (GNU-only) | `b01756e` `3be52ca` | Present, OFF | Configure |
| **XenonLive ONLY through its launcher, and saves PER PROFILE** (operator decision, their v1.1.0): a game started without `CW_XLIVE_ONLINE=1` is the default profile, offline — libxlive is not even started; a signed-in account's saves live in `<SavedGames>/<gamertag>/`, the offline default keeps the root | `a03a7af` | Present (`xlive_glue.cpp`, `content.cpp` `ContentSetProfile`). **Behaviour change for this port**: it used to load the cached identity and show its gamertag while telling the title it was signed out | `[kernel] [xlive] not started through the XenonLive launcher (CW_XLIVE_ONLINE is unset): the default profile, offline — no account, no co-op` |
| **A gateway drop is not a sign-out until it has lasted** (30 s grace; the token's hourly refresh closed the first co-op session on both machines) | `33dd91c` | Present (`xlive_glue.cpp`). `CW_XLIVE_SIGNIN_GRACE_MS=0` is the immediate-post control | Build; a co-op session of over an hour is the behavioural gate — **owed** |
| **The friends-only session search filter** (`XliveSession_SetSearchHostFilter`) | `3646327` | Present and **inert**: its caller is their `coop_friends.cpp`, a Case Zero screen. Kept so the file stays byte-identical to the sibling's | — |
| **Both release legs carry XenonLive** — static libcurl+OpenSSL built in the old-base container (the launcher's recipe; distributions disagree about libcurl's symbol versioning), the overlay checkout mounted and REQUIRED, curl-for-win's DLL beside the Windows exe, the licence rows | `823a3b8` `767b009` `c23138a` | Present, renamed. `C:\cw\curl` is the sibling's own path too (the curl lives in this port's tree on czwin) | **NOT run** — the next artifact build's first step |
| `.gitignore`: every `runtime/build-*/` and `*.configure.log` | `b86f6cc` | Present | — |
| The part-109/110/116/117/118 probe and campaign scripts, `phase_vs_perf.py`, `read_crowd.py`, `func_strings.py`, `tools/windows/crowd_ab.ps1` | various | Present, renamed, **untested here** — most drive the crowd route, which is stale on this port (§8) | — |

### THE DIVERGENCE: this title does not name its threads

The sibling's placement, per-thread CPU columns and wait census all key on the names
the TITLE gives its threads through the `SetThreadName` exception (`RtlRaiseException`
with code `0x406D1388`): "Main Thread", "Draw Thread", "JobThread0..5",
"cAsyncFileSystem". Case Zero's A1 capture has 19 such raises. **Case West's A1 has
exactly two, both `HavokWorkerThread`** (Havok names its own workers; the title names
nothing), and a boot here prints the same two. So the first boot after the merge read

```
[pin] 'cw-pump' -> cpu 13, 'cw-draw' -> cpu 12          (and no Main/Draw line)
[fps] … guest main -1.00 draw -1.00 ms/frame
```

— the process confined to four cores with the two guest threads that matter left in
the crowd. And a comment in our own `imports.cpp` said "A1 raises 19 exceptions …
SetThreadName(6, Main Thread)": **a Case Zero sentence transplanted in part 1 and
never re-measured here** (gotcha 3 in a new dress; the comment is corrected in place).

The names are now bound BY IDENTITY, with the log line saying so:

* **Main Thread** = the thread that runs the XEX entry point. `GuestThreadParams`
  gained `hostName`; `main.cpp` passes "Main Thread"; `GuestThread::Run` binds it
  after registering the host thread. `[kernel] thread named 'Main Thread' guest
  tid=00000F00 (by IDENTITY — this title never names it)`.
* **Draw Thread** = the guest thread created with entry `0x8276FAC8`. Derived, not
  guessed: the sibling's Draw Thread (their tid F34, named by the title) starts at
  `0x827D3B40`, a 9-instruction stub whose shape matches `0x8276FAC8` here uniquely,
  and the body it calls — `sub_8276F820`, their `sub_827D3898` — agrees instruction
  for instruction over its whole length and reads the same `+0x9b0` their Main
  Thread's frame-boundary wait keys on. It is also the CPU's answer: the
  second-busiest guest thread of a boot (our tid F34 as well, 60% of the Main Thread's
  time). `ExCreateThread` sets the name at creation.
* **A first attempt was wrong and is recorded**: "the first guest thread on the D3D
  ring-space wait" bound the MAIN Thread, which reaches that wait during the boot's
  own D3D setup; the title's Draw Thread arrived third (F00, F08, F34). The pin sweep
  then chased two threads under one name. What survives of that attempt is a
  one-line-per-tid census in `fence_wait.cpp` of who actually reaches the ring-space
  wait (`[fencewait] guest tid 00000F34 reached the D3D ring-space wait (the Draw
  Thread)`), so the binding is checkable against behaviour in every log.

With both bound, the `[fps]` line reads the sibling's shape at the title screen's
attract demo (~5,700 draws, ~100 fps): `guest main 7.84 draw 4.09 ms/frame`,
`[guestwait] … main: single 0.07/5.9 multi 0.82/5.0 fence 0.00/1.0 | draw: multi
5.61/2.0 fence 0.14/4.6` — Main busy, Draw waiting on Main.

### Kept seams (where the 26 conflicts were)

`CMakeLists.txt` (their source list names `boot_skip`, `shadow_distance`, `pc_options`,
`guest_probe`, `debug_tunables`, `online_log`, the seven `coop_*` — none taken);
`vk_renderer.cpp` (the golden texture store and `pit_gravel_tex.h`, never taken);
`imports.cpp` (the `KobjActivity`/`CW_KOBJ_DUMP` bookkeeping — their part-99/100
boot-hang probe, declined in §11 and declined again: the wait-any and spin blocks
were taken WITHOUT the `act.*` lines; the four address blocks and comments that are
this port's own); `import_stubs.cpp` (generated, ours: 247 imports); `window.cpp`
(the 458-tall nine-row launcher); `overlay_gen.cpp` (**resolved to OURS entirely** —
every change there is the co-op DATA patch, below).

### Not imported from this range, and why

* **Co-op parts 1-5** (`coop_host/join/friends/call/transport/outfit.cpp`,
  `online_log.cpp`, `patch_coop_menu.py`, `patch_coop_outfit.py`, the overlay_gen
  co-op data). Case Zero shipped without co-op and those parts ADD it: a data-patched
  JOIN CO-OP GAME row, a JoinGame screen driven from the host side, the partner's
  missing chest piece, a connection-listener site their release byte NULLs. **Case
  West ships with co-op** — its own menus, its own join flow, its own outfits — and
  its Live surface is the ORIGIN of theirs (their commits say "as in Case West"; their
  `coop-plan.md` closes with *"For Case West this whole doc's shape transfers — it
  already got past step 3"*). Their `online_log.cpp` is the twin of our
  `guest_log.cpp` (`CW_GUEST_LOG=1`). What a Case West co-op session may still want
  from that range is the sign-in grace — taken.
* **`kBoardView`** in `xlive_stats.cpp`: theirs is 4, ours stays 1 — a per-title
  leaderboard view id, each measured on its own title.
* **`imports.cpp.orig`** — a merge artefact they committed.
* `part47_gates.sh`, `part50_thread_cpu.py`, `part53_symbols.py` — Case Zero tools that
  predate the range and were never here.

### Measured here, and what was NOT

* **Every default and every control arm engaged** in a headless boot at 16:9, on this
  box (Ryzen 7 5700, 8c/16t): the lines in the table.
* **RETRACTED IN PLACE — "the attract demo is a crowd".** Three of the engagement
  boots reached a ~5,000-6,000-draw scene (pump 7 ms/frame, Main 7.8 ms) about 50 s
  in, and this section first called it an attract demo the title plays on its own.
  It is not: those boots ran in the FOREGROUND with the window focused (`mouse camera
  CAPTURED`) and an Xbox controller attached, and their kcall trace has
  `XamShowDeviceSelectorUI` — PRESS START was accepted, so the scene past it was
  reached by INPUT (a pad at the desk or a click on the focused window), not by the
  title. The four background A/B runs, identical env, sat at the title screen's 751
  draws for 110 s. **There is still no crowd this port can reach headlessly**; the
  soak route is stale (§8) and this was a presence read off the wrong cause — the
  mirror image of gotcha "an absence is about what was looked at". The per-thread
  numbers quoted above are still real measurements of that scene; only the claim
  about how it was reached is withdrawn.
* **The frame-time verdict is the sibling's**, not this port's: −1.19 ms wall median at
  their crowd (split), a further −0.5 ms per stage (pin), operator-verified there
  ("feels smoother, above 100 fps almost all the time"). **No admissible A/B was
  obtained here**: the six background runs (three a side, new defaults vs
  `CW_PUMP_SPLIT=0 CW_GUEST_PIN=0 CW_WAITANY_WAKE=0`) all stayed at the title screen
  (~751 draws, ~2.5 ms), where the pump is 1.3 ms of a core and there is nothing for
  a second core or a placement to move; `docs/part12-kickoff.md` §2c records the
  title-screen numbers for what they are. The crowd verdict is owed to the operator's
  sitting. What WAS measured at the title screen (the kickoff's addendum): the new
  defaults cost +0.3 ms of a 2.6 ms frame there, and the one-factor arms put it on
  the split, not the pin — a light-scene hand-off cost the sibling's crowd number
  does not show. Invisible under the 60 fps cap; recorded.
* **Validation**: same single VUID as the pre-import binary run NOW (topology-08773,
  8 lines each), nothing new.
* **Windows**: the placement's Windows spelling and the thread clocks came across
  (`a6d2c22`, `30f4415`, `0f726ff`) but the czwin compile is **owed**.
* **The old-base build with the static curl** is **owed** — it is the next artifact
  build.

### §13 addendum — the first v1.1.0 sitting (AMD, 2026-09-12, evening)

**The invisible overlay.** The operator on czamd (RX 6600, Windows 10, keyboard/mouse):
*"I lost control of the game clicking on start game"* — then the cause, found by
them: *"I tried Shift+Tab that should show up the overlay but it did not show up but
it gave me the mouse control of it."* Mechanism: since online became launcher-only
(the `a03a7af` import above) an offline start returns from `CwXlive_Start` BEFORE
`CwOverlay_SetClient`; the overlay's `Render` returns false without a client, but its
`QueueSdlEvent` still toggled `open` on Shift+Tab, so an invisible overlay owned the
pad and the mouse. Before that change libxlive started on every run and the overlay
always had a client. Fixed in `aae9fca` in this port's glue (no client → every event
refused, `Open()` false, one log line naming the launcher). **The sibling has the
same two commits and, as far as this port can see, the same bug in its v1.1.0** —
told to the operator, not fixed there from here.

**The performance report was the same thing**: with the invisible overlay gone the
operator's verdict on the default arms (two-core pump ON at 6 physical cores, the
placement OFF below 8) was *"now it's good"*. The `[fps]` lines from that sitting,
1080p, RX 6600: **77-100 fps median at 4,000-6,600 draws, p99 14-22 ms** — the
sibling's v1.0.2 on the same machine read 70 fps median / p99 19-21 at 7,861 draws.
A headless title-screen A/B there (split vs one-thread) read identical medians
(201 fps, the 5 ms timer quantum) with p99 7.0 vs 6.2 — the split's light-scene cost,
as on the dev box, invisible in play.

## §14 — Case Zero parts 119-120 and the v1.1.1 fix round, plus the F4 debug menu (2026-09-17, part 13)

| | |
|---|---|
| **Imported** | 2026-09-17 (part 13), on the `xlive-integration` branch |
| **Source** | Case Zero `5102330..4860435` — 77 commits (their v1.1.0 release round, the six player reports of 2026-09-13, co-op part 6, parts 119-120's lighting work, the v1.1.1 staging), of which 63 files / ~15,000 lines touch `runtime/` and `tools/` (7,800 of them miniz, already here) |
| **Why now** | Operator: *"Did some update to case zero can you grab the ones that also applies to you. Also implement that F4 open the in game debug menu like case zero"* — and, mid-import: *"For the co-op stuff don't implement the new thing in 1.1.1 of case zero it's only for case zero issues since it didn't release with co-op"* |
| **Method** | The §8/§13 three-way merge: base = CZ@`5102330` renamed, theirs = CZ@`4860435` renamed, ours = the working tree, `git merge-file` per file. The rename sed is now written down (this section's "Reproducing the merge"). **28 conflicts in 12 files, every one at a kept seam** (the RT/golden-store/deck-skip/skip-intro/shadow-distance/co-op absences, our own instruments, our own Deck defaults). Files that flowed the OTHER way (`bug_report`, `xlive_*`, the overlay glue, the release scripts) were diffed straight against ours and the deltas taken or declined by hand |
| **Re-measured here?** | Engagement of every default arm on the DebugJump route (`tools/cw_hud_capture.sh`, three runs: default, `CW_VK_NO_RESOLVE_WRITEBACK=1`, default with the profiler); **eleven guest addresses re-derived** (five for the leaderboard, three hooks and four vtables for the F4 menu — `tools/shape_match.py` plus the string/constant referrers and a vtable enumeration); **the consumer of the resolve write-back found here as a unique 1.000 shape match**; the validation gate (below) |

### What came across, and what proved it here

| fix / feature | source | state on this image | gate run here |
|---|---|---|---|
| **TINY COLOUR RESOLVES ARE WRITTEN BACK TO GUEST MEMORY** (their part 120): the title's auto-exposure reads its luminance chain's final 1x1 16_FLOAT resolve with a plain `lwz`; this renderer never wrote a resolve back, so the guest read 0, took the `lum == 0 -> 1.0` sentinel, and the exposure sat on the lighting table's minimum at every hour — their "black night interiors", 5.8 -> 32.1 mean luma at midnight. PM4-level code: colour resolves of <= 64 pixels, copied whole, in 16_FLOAT or 8_8_8_8, staged in the frame's command buffer and stored at the retire after the fence, at `PhysToVa(dest)` (gotcha 267) with the UNORM channel re-encoded as a half at its bucket centre so a black bucket is never the sentinel | `6f4b4b7` | Present, shared code. **The consumer exists here**: their `sub_825D65A8` is our `sub_825A8F78`, a unique 1.000 shape match, 22 instructions, the same `lwz`/`lha` of the resolve's first word and the same constant on zero. `CW_VK_NO_RESOLVE_WRITEBACK=1` is the control | **Engaged**: `resolve: write-back to guest memory recorded 92720` / `bytes written back 92715` on a DebugJump run (86k on the second); the counter is ABSENT on the control arm. **The picture effect is NOT measured here**: mean luma of the four F9 captures reads 57.1-58.3 (default, two runs) vs 54.0-56.7 (control) at the DebugJump safehouse by day — a difference inside one animated scene's sample noise (gotcha 133), and the sibling's effect was at the NIGHT floor, which no headless route here reaches. The consumer being identical is the evidence the mechanism transfers; the operator's sitting in a dark room is the gate |
| **A tile replay begins with the shader bindings its first run began with** (their player issue #3a): the title's tiled command buffer carries no PS load before its early actor prepass (D3D filtered it as redundant at record time), so tile 0 replayed it with the null shader and tile 1 with the last material shader of tile 0 — the operator's hard vertical edge through a near zombie there. The executor keeps, per frame, the bindings in force when each ring-level indirect buffer first ran and restores them on a replay (`CW_PM4_NO_REPLAY_RESTORE=1` the control) | `3aee6a0` | Present, shared PM4 code. The null pixel shader it names, `ps_438c2af84c78a133`, is D3D's, and **it is in this title's own shader cache** (501 entries) | **Engaged: `tile-replay shader restores 893 (1.00/frame)`** and `1226 (1.00/frame)` on the two profiled runs — this title replays a tiled buffer with the same once-per-frame drift. Whether the drift ever showed as a seam here is unmeasured (no report); the restore is what hardware does at BeginTiling |
| **An EDRAM-space draw inside a tile replay lands on the tile being replayed** (their #3b): D3D's Clear(Z) after the prepass resets the window offset to 0, and our full-width EDRAM stand-in wiped the LEFT half twice. `Pm4Draw::tileWindowOffset` carries the tile's offset; the window-coordinate path uses it when the draw's own is zero (`CW_PM4_NO_TILE_OFFSET=1`) | `0e0b8b4` | Present, shared code | **Not exercised**: `EDRAM-space draws given the tile's offset 0 (0.00/frame)` on every run — the DebugJump levels here spawn no near actors (they spawn nothing: `autochuck-is-the-heavy-scene` memory), so the prepass + Clear(Z) sequence never occurs on the route. Rides on the sibling's measurement (350 control frames, 140 right-only survivals -> 0) until a crowd sitting |
| **Alpha-to-mask as Vulkan alpha-to-coverage on the MSAA EDRAM** (their #2, hardware-faithful; it did NOT close their hair flicker) | `0e0b8b4` | Present. `CW_VK_NO_A2C=1` the control | **Engaged**: `draw: ALPHA-TO-MASK as Vulkan alpha-to-coverage on the MSAA EDRAM 125673` (2x MSAA default) |
| **The display gamma ramp** captured off the ring (`DC_LUT_30_COLOR`) and applied at present under `CW_VK_GAMMA_RAMP=1`; `CW_VK_GAMMA_RAMP_FIRST=1` holds the first table (their part 119: the Xenia-equivalent output, **OFF by default because it darkens** — their part 120 then found the real cause above) | `d5baba6` `fc3e68f` | Present, OFF. `gpu/gamma_ramp.hlsl` + the prebuilt `gamma_ramp_spv.h` (their `build_rt_shaders.sh` is not here — RT is out; the header is committed as built there). Every `sub_` in those comments is the sibling's and is marked so in place | Build only |
| **F8 = TWENTY CONSECUTIVE presented frames**, the whole burst written full-size to `../bursts/<name>/` beside the captures (a flicker is a frame-to-frame diff) | `790ed92` | Present (`host/bug_report.cpp` is byte-identical to theirs after the rename bar one line: **`title_id` stays `58410b00`** — the rename sed does not know title IDs, and their copy of our file carries THEIR id; caught by the grep this section prescribes) | `[bugreport] F9 (one frame) / F8 (twenty consecutive frames)` on every boot |
| **Launcher + settings-panel labels in the subtitle language** (EN/FR/IT/ES; JA/KO read as English — the 5x7 font is Latin-only), `host/ui_strings.{h,cpp}` | `8c43c27` | Present. Merge seams: the panel's shadow row stays `% 3` (no RT rungs), no SKIP INTRO LOGOS row (never taken), our part-11 language-measurement comment kept | Build; `[launcher] labels in English (the SUBTITLES language, id 1 …)` |
| **XMA: the loop fields of a context's first three hardware loops** under `CW_XMA_DECODE_LOG=1` | `7a922f5` | Present | Build |
| **THE PP LEADERBOARD FLUSH TIMER 360 s -> 2 s** (their player issue #4: a player who saves and opens the board sees the old number for up to six minutes) | `8f23fb6` | **`cpu/leaderboard_flush.cpp`, every address RE-DERIVED** — and one of them is a genuine per-title difference: the PP board is **index 0 here, index 1 there** (Case Zero's name table has a `LEADERBOARD_GAME_1` in front; this title's has three boards, not four), which the Update's own `li r4, 0` says. Update `sub_82537660`, WriteBoard `sub_825375E8`, WriteStats `sub_8259FD90` (unique 1.000 matches; WriteStats' three trace offsets identical); the constructor `sub_82549838` (0.70 lead confirmed as the ONLY other reader of the 360.0 constant and a 3-board loop at stride 0x68); CacheStat `sub_825374C8` (the one referrer of "caching a stat to leaderboard %s"). The constant is `0x820757BC` (two readers, as there); the dirty byte is `+0x80` (theirs `+0xE8`), the timer `+0x168` (`+0x1D8`) — one board's worth less. The trial byte the trace prints is `enable_trial_experience` from OUR table (0x82A744F2) and here it gates CacheStat, not WriteBoard | `[leaderboard] PP board flush timer 360 s -> 2 s` at the constructor; `CW_LEADERBOARD_TRACE=1` shows the update ticking (`timer 32.1 s, dirty 0 -> 0`). The write itself needs a save on a signed-in profile — owed to a sitting |
| Tools: `d3d9_disasm.py` (DX9 SM2/3 disassembler — DR2 PC's shaders as the readable second implementation of this engine's math), `guest_poke.py` (live guest reads/pokes, u8/u16/u32/float), `xtr_frame_extract.py` (hardware's front buffer out of a capture), `xtr_gamma_ramp.py`, `xtr_resolve_census.py` (format pair + swap), `xtr_draw_bindings.py --dump-texture` creating its dir | various | Present. **`xenia_poke.py` REFUSES TO RUN**: its five guest addresses (the `DISABLE TIME OF DAY` byte, the pinned-hour float, the gamma meter, the clock vtable, the string anchor) are Case Zero's and are not re-derived; the script exits with the message until `ADDRESSES_RE_DERIVED_FOR_CASE_WEST` is flipped. `guest_poke.py`'s addresses are command-line arguments; only its docstring examples are the sibling's | `python3 tools/xenia_poke.py` prints the refusal |
| Release README: the F9/F8 paragraph; the Windows THIRD_PARTY row for miniz; the clean-container gate's `CW_GATE_SYSTEM_CXX` comment | `69423cc` `790ed92` | Present (F8 wording updated to twenty frames) | — |

### THE F4 DEBUG MENU (the operator's second ask)

Case Zero's F4 is its host-rendered copy of the title's own `cDebugMenu` tree (their
`debug_tunables.cpp`, 2,600 lines, parked here unbuilt in `port-pending/` since part 1
because its 29 hook addresses are that title's). The host half — the overlay renderer,
Up/Down/Enter/Left/Right, the input gate that keeps those presses from the game —
was already here as shared code in `host/window.cpp`; `imports.cpp` already routed
F4 to `DebugTunables_ToggleFullDebugMenu`, which printed "not ported". What was
missing was the guest half, and it is in `cpu/debug_tunables_cw.cpp` now with every
address derived on this image (the file's header is the derivation record):

* constructor `sub_824AB2E0` (theirs `sub_824AAEB8`): found by the "System Menu"
  string's one referrer (the sibling's builder maps at +0x428) and a mnemonic diff at
  the same shift — the same function minus a 48-instruction block of item insertions
  their tree has and ours does not (0.76 ratio, every other block identical). Reads
  `limited_debug_menu` (0x82A7433F, our table) right after storing the cDebugMenu
  vtable `0x8206CBEC`;
* node base `sub_824A8528` (theirs `sub_824A8120`): `stw r28, 0x14(r27)` — the label
  at node+0x14 the sibling reads — the 0x12c bound and the `twui` assert; it ends in a
  tail `b`, which is why `shape_match.py`'s blr-terminated pattern missed it;
* destructor `sub_824AA970` (theirs `sub_824A8FE0`): one of two 1.000 matches, the one
  whose vtable stores land in the debug-menu region;
* the six node vtables (`8206C690/C738/C768/C798/C8A4/C8E4` ↔ their
  `8206FF34/82070018/48/78/184/1C4`): enumerated by their shared slots, bool/int/action
  confirmed by unique 1.000 matches of the slot functions the sibling's differ in.

**Measured on the first boot** (`CW_DEBUG_MENU=1`): `captured cDebugMenu object AAE39030
(158 nodes, 45 labelled: 17 bool, 4 int, 14 action, 2 selector, 8 other)` — the 8 are 5
submenus and 3 floats, the same shape as the sibling's dump. Two synthetic F4 edges ->
two toggles, the mouse camera released while the menu is up.

**A divergence, measured rather than assumed.** The sibling's retail DESTROYS its startup
menu before gameplay, and its hook preserves it. Here, through a DebugJump level load,
**the destructor hook ran on zero objects and the menu was INTACT** (vtable word and first
label checked at the F4 toggle, which now prints both plus the destructor count) — this
title keeps the tree alive itself, or tears it down through a path that is not that
function. Either way the menu works past a load; the preserve hook stays as a guard, and
the toggle line is the instrument that would say if that ever changed.

**Not ported, deliberately**: AutoChuck, the zombie sweep, PP awards, the level cap — a
per-title surface with no addresses here (and the DebugJump levels spawn nothing to
drive). The five curated categories of the title's OWN tunables ARE here, resolved by
NAME into this title's extracted table (41 of the sibling's 46; five have no name in one
table or the other and are not offered). `CW_DEBUG_MENU_DUMP=1` lists every node.

### Not imported from this range, and why

* **Co-op part 6 and every player-issue fix on it** — operator's instruction. That is
  `coop_outfit_default.cpp` (the save-less joiner's outfit), `prop_attach_guard.cpp` (the
  military-arrival crash), `trial_flag.cpp` (rode in with the call fix), the friend join
  (`coop_friends.cpp`), the fall guard and the slow-zone-open dev arm (#7),
  `ContentHasAnySave`, the coop pair harnesses, the KB/M map's `KEY_RIGHT` for the phone
  (this port's join prompt already answers on the d-pad feed, `466edd1`/`c140339`).
* **Player issue #6 (the string-follow read str_en's offsets)** — **already fixed here by
  another mechanism**: part 11 (§7) made `LoadStrSwap` read `str_<lang>.bcs` by the
  language mapping measured on this image, operator-confirmed in fr/ko/ja. The sibling's
  version follows the bank the VFS served instead; equivalent here, since the settings
  language IS what the title opens. Not taken, so the two ports differ in this file.
* **Player issue #1 (the gas-station deck skip by shader, not address)** — Still Creek;
  the skip was never here.
* **`main.cpp`** — no delta (the timer fix came in part 12).
* `release_build_oldbase.sh`, the Deck README/script, the oldbase Deck knobs — ours are
  the originals; theirs were ported back from here and the Deck README is Case Zero's
  text renamed (its title ID, "the military arrival").
* `build_rt_shaders.sh` — RT is out of scope; the one shader it now also builds is
  committed as its header.

### Validation gate

New binary vs the pre-import `build-release/cw_runtime` (2026-09-14), both
`CW_VK_VALIDATION=1`, 100 s, run NOW: **the same single VUID
(`VkGraphicsPipelineCreateInfo-topology-08773`, 8 lines each) and nothing else** — the
standing baseline (§6/§8/§13). Two things learned running it, so the next part does not
relearn them: the Khronos layer prints to STDOUT (this renderer installs no messenger), so
a run with stdout to `/dev/null` reads as "zero VUIDs" — an absence about what was looked
at — and under the layer the process outlives `timeout`'s SIGTERM by minutes (a slow
teardown, not a hang in play); `timeout -s KILL` is the spelling.

### Reproducing the merge

The rename applied to both sibling revisions before `git merge-file` (this is the sed
that earlier sections called "the rename"; it lives here so the next part does not
reconstruct it):

```
sed -e 's/CZ_/CW_/g' -e 's/cz_/cw_/g' -e 's/cz-recomp/cw-recomp/g' \
    -e 's/CzXlive/CwXlive/g' -e 's/CzOverlay/CwOverlay/g' -e 's/CzLanguage/CwLanguage/g' \
    -e 's/cz-pump/cw-pump/g' -e 's/cz-draw/cw-draw/g' \
    -e 's/Case Zero/Case West/g' -e 's/CASE ZERO/CASE WEST/g' -e 's/CaseZero/CaseWest/g' \
    -e 's/cz-oldbase/cw-oldbase/g' -e 's/CzDeck/CwDeck/g'
```

Then, on what came across: `grep` the diff for `CZ_|cz_|Case Zero|sub_82......|0x82......|58410`
— that is how the `title_id` and the five comment addresses were caught this time.

## §15 — Case Zero's post-v1.1.1 fix round (2026-10-03)

| | |
|---|---|
| **Imported** | 2026-10-03, on the `xlive-integration` branch |
| **Source** | Case Zero `4860435..8fa89ca` — 81 commits, of which **six** were taken. Most of the range is their co-op (player issue #9, co-op part 13) |
| **Why now** | Operator: *"Also did multiple fix on dead rising 2 case zero bring the ones that would fix things in case west"* |
| **Method** | Per COMMIT this time, not per range: `git merge-file` with base = CZ@`c^` renamed, theirs = CZ@`c` renamed (§14's sed), ours = the tree, applied in source order so each import is its own commit. Two conflicts (`main.cpp`: ours already had `--gen-overlays`; `build_shader_spv.sh`: ours still read the sibling's `CZ_DXC_DEFINES`), one at a kept seam (`overlay_gen.cpp`'s generator version — ours 2 -> 3). The split commits were checked equal to the tested tree (`cmp` on the two files that carry several imports) |

### What came across, and what proved it here

| fix | source | here | gate run here |
|---|---|---|---|
| **User clip planes are the translator's default**; the cache's recipe is stamped (`shader_recipe.txt`, "clip=1") and a mismatched or absent stamp drops and rebuilds the vertex half; `shaderClipDistance` REQUIRED; `--shader-cache-status` (their player issue #10: a sliced zombie rendered as two whole bodies) | `dbc17ef` | **The defect is present, measured**: the guest enables user clip plane 0 (33,548 draws in the part-13 F4 sitting) and 0 of 109 vertex modules in the installed cache declared ClipDistance. Unlike Case Zero, no Case West cache ever had the epilogue, operator sessions included. `CW_NO_CLIP_SHADERS=1` | Dump set both ways: 391/391 PS identical, 109/109 VS different; shell vs in-process 500/500. Installed-cache copy: OWED -> rebuild arms dropped 219/215/215/0, ClipDistance 107/107, 0/107, 107/107, 107/107. `CW_VK_CLIP_POISON=1`: clip cache luma 0.0 (4/4), old cache 57.6-58.7. **A sliced zombie is NOT seen** — owed to the operator |
| **The resolve write-back averages the host footprint** instead of one corner texel (their "overexposed in shadow" at 3440x1440) | `91ee0c1` | Identical code here; default internal res is 2x. `CW_VK_WB_POINT_SAMPLE=1` | **No visible difference** at the DebugJump safehouse, 2560x1440, two runs an arm (56.8-59.2 vs 57.3-58.9). Engagement is arithmetic; effect owed to a dark-room sitting |
| **Widescreen: full-screen fills keep their overscan margin** (above 2.1333:1 the logos showed the scene behind in the flanks) | `e9c51b6` | Present. `CW_VK_NO_WIDE_FILL=1` | 3440x1440 boot, two runs an arm: control shows the Blue Castle logo over the frontend scene (flanks 37.0) in 3 frames of one run; fix 0 of 78 captures |
| **KB/M: x_button_ig and RTbutton_ig keep stock art** (both LEFT MOUSE -> identical chips -> one address claimed by both; X read RT after a pad flip) | `fe775c0` | Present: every logged scan here read "26 of 26 (29 copies)", the sibling's signature | Python == C++ generators byte-identical (24 of 139 patched, was 26); boot: "26 of 26 glyphs located (27 copies, 0 ambiguous claims refused)" |
| **`--debug-menu`** (a Windows shortcut can switch F4 on) + README routes | `426acf1` | Present | Flag in either order with `--smoke`; `[option] --debug-menu -> CW_DEBUG_MENU=1` |
| **CI clones libxlive over a deploy key; skips without it** | `ca4c0ce` | Our CI has failed every push the same way since co-op | **Owed: the `XLIVE_DEPLOY_KEY` secret on this repo** (the operator's) |

**The dev tree's own cache** (`assets/shader_spv`, a dump-built developer cache the stamp
logic never touches by design) was switched to the clip translation: 109/109 VS with
ClipDistance; the previous one is `assets/shader_spv_noclip` (the control, gitignored). Two
first-sight VS not in the dump set were removed so they re-translate with the epilogue.

### Not imported, and why

* **Issue #9 and co-op part 13** (item replication, the found flag, the clothing repair,
  `coop_items.cpp`) — Case Zero's ADDED co-op; operator rule (§14).
* **The EXPOSURE row and `CZ_VK_LUM_SCALE`** — a player-choice control over a trade Case
  Zero measured between ITS daylight and night; not a fix, and this title has no outdoors.
  Revisit only if a Case West player reports exposure.
* **The debug menu's TIME OF DAY submenu / mission clock** — Case Zero addresses, a feature.
* **The speedrun block** — a Case Zero feature and published contract.
* **Gotcha 615** (docs only).

## §16 — Case Zero's far-zombie variant-name enhancement (2026-10-14)

| | |
|---|---|
| **Source** | Case Zero `78632f1` — `zombie_variant_names.cpp`, originally for two misnamed meshes in `zombie_soldier_3.big` |
| **Final source status** | Case Zero later retracted the claim that this was a defect: Xenia showed the same LOD behavior. Its operator explicitly chose to keep the behavior change as an enhancement. This import follows that choice; it is not presented as fixing a Case West correctness regression. |
| **Why checked here** | The Oct 14 import pass reached the candidate while checking the remaining applicable Case Zero updates; the Case West archives were censused before deciding whether to transplant it |
| **Finding** | Case West has matching malformed body-part names in `zombie_security.big` (`chestupper_neckShape1Deformed`, `chestupper_neckShape3Deformed`) and `zombie_soldier.big` (`chestupper_neckShape2Deformed`, `headwearShape2Deformed`). Neighboring model names establish the intended convention: the variant digit precedes `Shape` (`chestupper_neck2ShapeDeformed`, `headwear2ShapeDeformed`). The archive also has `geo_lodShape4Deformed`; it is outside the two body-part families covered by this fix, and its classification was not measured. |
| **Address derivation** | Case Zero's classifier `sub_827A2E10` uniquely matches Case West `sub_8273B160` over 80 instructions; the table builder `sub_827ACF00` uniquely matches `sub_827468F0` over 80 instructions. Both are function starts in `ppc/`. The hook's name pointer remains in `r5`. |
| **Change** | The classifier wrapper temporarily moves the digit before `Shape` for only `chestupper_neck` and `headwear` names followed by `Deformed`, then restores the original guest string. `CW_ZOMBIE_NAME_FIX=0` is the control. |
| **Gate** | **Deferred to the next build**, per the operator. The archives and the positive-control classifier shape match are established; the guest hide-mask values and in-game appearance still need the DebugJump default/control A/B. |

## §17: Case Zero's ring write pointer fix for arm64 (2026-12-25)

| | |
|---|---|
| **Source** | Case Zero Recomp Forward `e9e0766` (#1): on arm64 the pump walks the ring to `CP_RB_WPTR` with an acquire fence, not to the device's mirror of it |
| **Method** | `git merge-file` with base = CZ@`e9e0766^` renamed, theirs = CZ@`e9e0766` renamed, ours = this tree. 0 conflicts, one file (`runtime/gpu/vd.cpp`). The comments were then adapted to this image |
| **Kick site, read here** | In `sub_825B6418`: mirror store `0x825B6608`, `sync`, `CP_RB_WPTR` store `0x825B6614`. Each store instruction occurs once in the image. The backport plan's `0x825B64F0` is the loop head before them, not the store |
| **Why it applies** | The mirror is stored BEFORE the guest's barrier and the register AFTER it. x86 keeps the packets visible first either way; arm64 does not. x86 builds are unchanged |
| **Control** | `CW_RING_WPTR_MIRROR=1` reads the mirror. It keeps the new acquire fence, which v1.1.2 did not have, so it undoes only the choice of word. The unmodified v1.1.2 binary is the stricter control |
| **Status** | The defect is present here, and crowd runs of about two minutes no longer show it: 10 failures in 18 uncapped runs with the old read, 0 in 10 with this one. A long idle and a play session are still owed |

**Runs.** M4 Pro, macOS 27.3, AutoChuck (DebugJump, RIGHT x4), `CW_VKDRAW=1`, windowed, no
save. The new build uses the control's own `ppc/` and XenonRecomp (`14f2e00`), so generated
code is the same in every row. All runs had the Metal HUD and `CW_RING_TRACE=1`, except the
control's first, which had neither.

| speed | arm | runs | froze or crashed |
|---|---|---|---|
| uncapped (about 120 fps) | v1.1.2 control | 6 | 4 |
| uncapped, `tools/crowd_bench.py` (section 18) | v1.1.2 control | 9 | 5 |
| uncapped | new build, `CW_RING_WPTR_MIRROR=1` | 3 | 1 |
| uncapped | new build, default | 4 | 0 |
| uncapped, `tools/crowd_bench.py` | new build, default | 6 | 0 |
| `CW_FPS_CAP=30` | new build, `CW_RING_WPTR_MIRROR=1` | 4 | 0 |
| `CW_FPS_CAP=30` | new build, default | 4 | 0 |

* With no window v1.1.2 did worse, 5 freezes in 6 runs. The new build has not been run that way,
  so those runs are not in the counts below. See `docs/baseline-v1.1.2-macos.md`.
* The ten failures: nine freezes (38 to 117 s after launch) and one guest null read in
  `sub_82812410` while opening DebugJump. Of the eight freezes that had the ring trace on,
  seven read `truncated` above 0 and ONE READ 0, so a clean counter does not rule a freeze
  out. Every full-length traced run read 0. The null read had `truncated=0`,
  happened once, and is not shown to have this cause.
* 10 failures in 18 uncapped runs against 0 in 10 is about a 1 in 300 result by chance. Most
  of the old read's runs are the v1.1.2 binary (9 of 15 failed); on the new build with
  `CW_RING_WPTR_MIRROR=1` it is 1 of 3, so the same-binary comparison alone does not separate
  the arms. Two uncapped runs of each new-build arm lasted only 100 s, and the runs mix two
  routes to the level (a fixed title wait, and `WAITJUMP`).
* The 30 fps cap says nothing about the fix, because the old behaviour did not fail under it.
* `FeProbe_Report` faults at exit in some runs of the control and of both arms. It is after the
  last frame and is not counted.

**Owed:** more same-binary pairs with `CW_RING_WPTR_MIRROR=1`, the long idle at the title, a play session, and the
PM4 oracles (there are no captures on this Mac). `vd.h` still calls the choice between the two
words free, which holds only on x86. If a default run ever freezes with `truncated=1`, look
next at the opposite direction: the read pointer and fence words are published with plain
stores, with no release barrier on arm64.

## §18: Case Zero's crowd bench, with a Case West route (2026-12-25)

| | |
|---|---|
| **Source** | Case Zero Recomp Forward `tools/crowd_bench.py`: `65c7f27`, `bc9860d` (#25), `599d45a`, `5a208ce` (#32), `2e22bd8`; and `tools/title_bench.py` as at `5afe659` (`e36b02c`, #24, and later), for five helpers |
| **Method** | Both files are new here, so there was nothing to merge: Case Zero's end state, renamed, then adapted. `title_bench.py` is a rename only. It needs `CW_PACING_LOG` and does not run here yet |
| **Route** | AutoChuck (DebugJump, RIGHT x4), from `tools/cw_autochuck_soak.sh`, with the fixed 21 s title wait replaced by a held F2 and `WAITJUMP`. No save needed. Case Zero's recorded route does not exist here |
| **Isolation** | One `CW_SAVE_DIR` per run, for saves and settings. The real settings file kept its hash over every run |
| **Ready and frozen** | v1.1.2 logs no "world loaded" line, so the peak draws on the `[fps]` lines decide (2,000 needed before the first camera move; about 3,700 seen). No `[fps]` line for 12 s, or for 7 s at the end, is a freeze and gets no score |

**What is scored, and why it differs.** Case Zero scores the median of the whole soak. Here the
camera sweeps and the level's AI wanders, so that median is mostly quiet views. Only frames of
2,500 draws or more are scored, and they must be at least 10% of the soak. Measured on four
saved uncapped runs (two of v1.1.2, two of the section 17 build): 27-29% of the soak, median
3,394-3,463 draws. A title-screen run has 0%.

**On the unmodified v1.1.2 binary** (M4 Pro, windowed, 1600x900 setting, Metal HUD on, FIFO):

| set | scored | froze | crowd draws | GPU ms | packet walk ms | frame ms, mean |
|---|---|---|---|---|---|---|
| a | 2 | 1 | 3,532 / 3,529 | 6.81 / 6.72 | 1.28 / 1.27 | 8.33 / 8.35 |
| b | 1 | 2 | 3,550 | 7.39 | 1.42 | 10.19 |
| c | 1 | 2 | 3,588 | 7.27 | 1.36 | 9.52 |

* **v1.1.2 is a noisy subject.** Across its four scored runs the crowd is the same within 2%,
  but GPU time spans 0.67 ms (10%) and the packet walk 0.15 ms. Set b ran beside other work;
  set c did not, and why it was slower is not known.
* No set reached three scored runs, because v1.1.2 froze in five of nine.
* **On the section 17 build the bench repeats.** Two sets, six runs, all scored: GPU 6.70 /
  6.76 / 6.68 and 6.85 / 6.76 / 6.73 ms, packet walk 1.17-1.23 ms, crowd 3,460-3,599 draws.
  `compare` puts the sets 0.06 ms of GPU and 0.01 ms of packet walk apart. The runs span
  0.17 ms of GPU time, so on this build a difference under about 0.2 ms means nothing; against
  v1.1.2, under about 0.7 ms.
* These frame times are paced by the display. `compare` says so. A headless run
  (`CW_NO_WINDOW=1`) has not been tried with this bench.
* **Refusals shown to work:** a title-screen run is `INVALID`, exit 1; the five freezes are
  `FAILED`; a stand-in that stops 10 s before the end is `FAILED`.

**Left out:** the iPad mode, the `full` route, `CZ_DEBUG_FLAGS`, `CZ_SETTINGS_FILE`,
`CZ_STATE_TRACE` and the pacing graph, none of which exist here. `tile-once` is kept but cannot
score until `CW_PM4_TILE_ONCE` is ported. Windows and Linux have not been run.

## §19: Case Zero's whole functions: the lost last instruction, and memset (2026-12-25)

| | |
|---|---|
| **Source** | Case Zero Recomp Forward `d684ced` (XenonRecomp patch 0016), `d3b44cb` (the size fix) and the config part of `7e046e1` (memset), all #3. `patches/` as at `5afe659` |
| **Method** | The tool: `git merge-file`, 0 conflicts, then its comment adapted. The config: Case West's own addresses, edited from this image's recompiler log |
| **Defect** | Xenia's coverage record gives the address of a function's LAST instruction. The tool took it as the end, so every entry it wrote lost that instruction. Patch 0016 reports each one as an `ERROR:` line; before it they were silent |
| **Here** | 97 entries. The dropped word is a `blr` in 52, which changes nothing because the generated function returned there anyway, and a `b` in 45, whose jump was skipped |
| **Fix** | 96 entries are 4 bytes longer, 1 is removed, memset is added. The other 38 are unchanged |
| **Control** | No switch is possible: the change is in generated code. Compare with a build of the old `ppc/` |

**The entry that was removed.** `0x8235BEC8` is two instructions inside `sub_82358CA0`, a store
and a branch back to `0x8235907C`. It never was a function. Its old size hid that: with the
branch included, `find_dropped_branches.py` reported it as a split function. Every direct
branch to it is inside `sub_82358CA0`, which has its own correct copy, and no word in the image
holds its address. **For another port: rerun the dropped-branch check after correcting sizes.
A cut-off entry hides a bad one.**

**memset.** `.pdata` gives its last byte stores an entry of their own (`0x8282ECD0`), and memset
(`0x8282EC40`) reached them only by running off its end. The old code returned there, so a fill
whose tail was 2 or 3 bytes left the last 1 or 2 unwritten. It is now one function of `0xA0`
bytes, up to the `blr` at `0x8282ECDC`.

**Ten other functions** run on into the next one and now continue there as a tail call. The
recompiler lists them as `Fall-through:`. In v1.1.2 they returned early.

| check | before | after |
|---|---|---|
| `ERROR:` lines | 97 | 0 |
| `jump outside function` | 0 | 0 |
| `Fall-through: sub_8282EC40` | 1 | 0 |
| dropped branches | 0, with the last instructions missing | 0 |
| unlowered switches | not run | 0 defects |

`tools/coverage_to_function_overrides_test.py` feeds the tool a one-record trace: size `0x14`
for a last instruction at start + `0x10`. The old tool gives `0x10`.

**patches/** Both sets apply with `git am` to fresh upstream clones, and the trees are identical
to the local checkouts. 0015 and 0018 come along and do nothing while the options are off.

## §20: Case Zero's fused multiply-add (2026-12-25)

| | |
|---|---|
| **Source** | Case Zero Recomp Forward `a7cab03` (#14): XenonRecomp patch 0017 |
| **Defect** | `vmaddfp` and `vnmsubfp` were a multiply and then an add, so they rounded twice. The console rounds once |
| **Here** | 4,429 `ppc_vmaddfp` calls (115 from `vmaddcfp128`) in 57 generated files, and 1,263 `ppc_vnmsubfp` calls. v1.1.2 has none |
| **Control** | None in one binary, as in section 19 |

**The smear evidence is Case Zero's.** There, bone weights that summed to 254/255 moved some
vertices by about 0.6 m, and motion blur smeared Chuck when the camera was close. A player
compared a close camera on Chuck here, before and after, and saw no smear in either build. So
Case West has not been shown to have it, and this import is for correct arithmetic.

The change reaches every use of these instructions, so physics and animation can also differ
slightly from v1.1.2. On x86 without FMA the helper computes through double; that path has not
been compiled or run for this port.

## Runs for §19 and §20

M4 Pro, macOS 27.3, one run each, in a window: `CW_FPS_CAP=30`, `CW_VK_MSAA=1`, no sound, Metal
HUD, `CW_RING_TRACE=1`, a save folder per run. "Before" is the section 17 build, which has
v1.1.2's generated code.

| run | build | time | result | peak draws |
|---|---|---|---|---|
| `--smoke` | after | | exit 0 | |
| title | after | 50 s | clean | 769 |
| DebugJump, Case 2-1 | after | 130 s | clean | 1,823 |
| DebugJump, Case 2-1 | before | 129 s | clean | 1,823 |
| AutoChuck crowd | after | 145 s | clean | 4,937 |

* Clean means 0 guest faults, 0 `no translated shader`, `truncated=0` and no freeze.
* A frame captured at the same moment of both Case 2-1 runs shows the same scene.
* Both Case 2-1 runs opened `809_monitors.bik`. A player then watched the New Game intro
  (`800a_intro.bik`) on the after build and reported it good, without sound.
* The after build wrote a save (`DR2E000.DSF`), and after a restart the title read it back with no
  error. The log shows no world loaded from it.
* One session faulted in `FeProbe_Report` while closing, after the save. v1.1.2 does that too
  (section 17).
* At 30 fps these runs say nothing about speed or about the section 17 freeze.

**Owed:** continuing a game from a save, and any run on Linux or Windows.

## §21: Case Zero's macOS submit path, and the crash fix for parallel recording (2026-12-25)

| | |
|---|---|
| **Source** | Case Zero Recomp Forward, all #2: `ab93a33`, `a35f13f`, `5f1de57` (`7e20bc4` measured it again and kept it), `0e5edc3`, `d6125ca`. Then `af6f8ec`, which came later |
| **Method** | `git merge-file` per commit, renamed. 0 conflicts in the five; the plan expected one in `fence_wait.cpp`. `af6f8ec` conflicted in six places, because later Case Zero work surrounds it, and was fitted by hand |
| **Guest addresses** | None added or changed. The fence wait keeps this game's own two |
| **Platforms** | The first five change defaults on macOS only. The crash fix and the slot fix are for every platform |
| **Status** | Correct in the short capped runs below. **Speed has not been measured here** |

| change | source | control |
|---|---|---|
| The fence wait sleeps on the fence word (macOS 14.4 or later), at most 1 ms at a time | `ab93a33` | `CW_FENCE_PARK=0` |
| MoltenVK turns commands into Metal on its own queue | `a35f13f` | `CW_MVK_SYNC_SUBMIT=1` |
| Three frames in flight, was two. One more frame of latency | `5f1de57` | `CW_VK_FRAMES_IN_FLIGHT=2` |
| Recording chunks of 2048 draws, was 512 | `0e5edc3` | `CW_VK_RECORD_CHUNK=512` |
| No second 1 GB copy of the vertex store | `d6125ca` | `CW_VK_STORE_MIRROR=1` |
| A recording worker can no longer take a chunk of the previous frame | `af6f8ec` | none, as in Case Zero |

**Not from Case Zero: one vertex slot per frame in flight.** A review of this import found that
three frames in flight broke the vertex store. A stream that the game rewrites every frame
alternated between two slots, which is safe only with two frames in flight. With three, frame
F overwrote the slot that frame F-2 could still be drawing from: a wrong mesh, with no error.
It now rotates through as many slots as there are frames in flight. A small model of the ring
gives an overwrite on nearly every rewrite with two slots and three frames, and none with three
slots. It was never seen on screen here. **Case Zero has the same code at `5afe659` and also
defaults to three on macOS, so it needs this fix too.**

**Why `af6f8ec` came now** and not with the per-draw caches, as planned: this game has the same two counters, and they
are reset every frame. Case Zero crashed in 7 of 7 uncapped crowd runs before it and in 0 of 4
after. That crash has not been identified here.

**One difference from `a35f13f`:** the explicit `MVK_CONFIG_SYNCHRONOUS_QUEUE_SUBMITS` variable is
tested first, so the log names the side in use when both variables are set.

**For a wrong or flickering picture on a Mac,** try `CW_MVK_SYNC_SUBMIT=1`, then
`CW_VK_FRAMES_IN_FLIGHT=2`.

**Left out:** `187e943` makes Case Zero's fall guard read the clock less often. The fall guard is part
of that port's added co-op and was never imported (section 14). There is nothing here to change.

**Chunks of 2048 all but switch parallel recording off here.** With them the crowd level recorded
0.0 chunks a frame in all 21 samples of the run (the counter rounds, and two chunks were seen):
the draw thread records nearly everything itself. With 512 it was 0 to 3.2 chunks a frame. No
pass in this game's crowd is big enough, unlike in Case Zero. Fewer chunks cost the GPU less and
the draw thread more, and which one wins here is not known. **Measure this value first when
speed is measured.** It also means the race that `af6f8ec` closes is rarely met at the default.

**Runs.** M4 Pro, macOS 27.3, in a window: `CW_FPS_CAP=30`, `CW_VK_MSAA=1`, no sound, Metal HUD,
`CW_RING_TRACE=1`, a save folder per run. "Before" is the section 19 and 20 build.

| run | build | time | result | peak draws |
|---|---|---|---|---|
| `--smoke` | after | | exit 0 | |
| title | after | 50 s | clean | 771 |
| Case 2-1 | after, without the slot fix | 130 s | clean | 1,823 |
| Case 2-1 | after | about 70 s, stopped by hand | clean until then | 1,821 |
| crowd | after | 110 s | clean | 4,612 |
| crowd, `CW_VK_RECORD_CHUNK=512` | after | 75 s | clean | 3,845 |
| title, all five controls at once | after | 42 s | clean | 767 |

| part | default | control |
|---|---|---|
| Fence wait, a frame | 25.9 parks: 24.1 end at the 1 ms limit, 1.7 woken, 0.1 missed | 0 parks, the log says SPINS |
| The same on the "before" build | about 630 parks that return at once, so it was spinning | |
| Metal encoding, in a thread sample | all on MoltenVK's queue, none on `cw-draw` | all on `cw-draw` |
| Frames in flight, in the log | 3 | 2 |
| Chunk size, in the log | 2048 | 512 |
| Vertex store mirror, in the log | off | 1024 MB |

* Clean means 0 guest faults, 0 `no translated shader`, `truncated=0` and no freeze.
* A frame captured at about the same moment shows the same scene before and after, in Case 2-1
  (without the slot fix) and in the crowd level.
* **Crowd level played automatically on both builds,** 145 s each, same settings, one run a side,
  both clean:

  | | before | after |
  |---|---|---|
  | Crowd draws, median | 3,440 | 3,460 |
  | Parks that return at once, a frame | 593 | 0 |
  | `pump cpu`, median | 4.82 ms a frame | 2.31 ms |
  | GPU, crowd frames | 11.03 ms | 11.12 ms |
  | Packet walk, crowd frames | 1.88 ms | 1.99 ms |

  The encoding left that thread for MoltenVK's queue, so this is not half the total CPU. Another
  build was compiling on the machine at times, and the cap hides any change in frame rate.
* The slot fix is in use: 3,069 spare slots were taken in the crowd run.
* No "refused a stale chunk claim" line appeared.
* At 30 fps these runs say nothing about speed, about the crash that `af6f8ec` fixes, or about
  the section 17 freeze.

**Owed:** the uncapped speed runs against the "before" build, each control alone, a full Case 2-1
run, a long idle at the title, a play session, continuing a game from a save, and any run on
Linux or Windows.

---

## §22: One settings menu for the launcher and the game (2026-12-25)

| | |
|---|---|
| **Source** | Case Zero `ced4abe` and the menu fixes after it, read at `5afe659` |
| **Guest addresses** | None added or changed. The panel still opens from this game's own "Visuals" hook in `cpu/pc_options_cw.cpp` |
| **Settings file** | Same keys, same ranges, same defaults. Looking at a menu does not write it |
| **Status** | Built, and checked without a window. **Neither menu has been opened on a screen yet** |

| change | source |
|---|---|
| The 5x7 font is its own file, and "(" is a parenthesis again | `f0d4abb` |
| Only user 0 drives the panel, so a held key is one press | `36af6c3` |
| The launcher and the first-run window fill a high-DPI window | `1c02da2`, `441e316` |
| The panel and the F4 menu are centred on screens taller than 16:9 | `e8412cc`, part of `30414c4` |
| The shared menu | `ced4abe`, `640dcb8`, `30414c4`, `6e3d2b7`, `8f3335e`, `d74aee8`, `6c030ae`, `c0613df`, `062c67a` |
| The press that closes the panel stays out of the game, and the left stick steers it | `e512ed6`, `5069340`, `9f236e7` |

**The rows.** Both menus have all eleven.

| tab | row | values | launcher before | panel before |
|---|---|---|---|---|
| Display | RESOLUTION | sizes that fit the screen | 11 fixed sizes and the screen's own, unfiltered | the display's modes |
| | DISPLAY MODE | window, borderless, fullscreen | same | same |
| | VSYNC | off, on | same | same |
| | FRAME CAP | off, 30, 60, 90, 120, 240, 480 | off, 30, 60, 120 | same |
| | FIELD OF VIEW | -10 to +30 by 1 | 0 to +20 by 5 | same |
| Graphics | SHADOWS | low, medium, high | same | same |
| | SHADOW BIAS | 0.25 to 1.00 by 0.25 | none | same |
| | MSAA | off, 2x, 4x (next launch) | same | same |
| | ZOMBIE DETAIL | 0.5 to 5.0 by 0.5 | none | same |
| Game | MOUSE SENSITIVITY | 1 to 10 | none | same |
| | SUBTITLES | six languages (next launch in game) | same | none |

**What players will notice besides the look.** PLAY without an installed game stays in the
launcher and says how to install. Enter plays from any row. A pad's B asks once before it quits
the launcher. SHADOWS stops at its ends, it used to go round. X still applies a resolution, and
Enter now does too.

**Where this differs from Case Zero.**

* **A saved size larger than the screen** runs at 1280x720 here, and the row says so. Case Zero
  runs it at the screen's own size, which is a change to the renderer and not taken.
  `Settings_FitInternalRes` holds the menu's copy of the rule and says where the other one is.
  The file keeps the saved size.
* **Screen sizes are the desktop's own units,** points on a Mac, because this renderer compares
  the saved size with that number. The Mac's own display modes stay in the list, as before.
* **FRAME CAP** keeps this port's fixed list. Case Zero's depends on the screen's refresh rate.
* **DISPLAY MODE** keeps three modes on a Mac. Case Zero has two there.
* **Held keys.** A key that went down in the panel also stops sending repeats to the game after
  the panel closes. Case Zero has no such guard.
* **The install text** gives this game's size, 1.2 GB, and only says to drop the file, because
  there is no file picker here.

**Left out, and where a later import joins.**

| left out | seam |
|---|---|
| MetalFX, brightness, world detail, intro logos, performance panel (F6) | A value in `Row`, a line in each switch of `settings_menu.cpp`, two strings |
| Controller layout, PlayStation and Nintendo names | `PadButtonName` in `settings_menu.cpp` |
| Caps from the screen's refresh rate | `kCaps` in `settings_menu.cpp` |
| Two display modes on a Mac | `Settings_DisplayModeCount` and `Settings_DisplayModeName` |
| Guided install, folder drop, file picker | `install` in `Host_RunLauncher` keeps this port's package drop |
| Build label in the launcher's heading, the "could not start" message box, opening on the display under the pointer | `DrawLauncher`, `Host_RunLauncher` |

**Controls.** `CW_NO_PC_OPTIONS=1` opens the shipped screen. `CW_LAUNCHER_PAD_TEST` also takes X,
Y, LB, RB, `MOVE:x:y`, `CLICK:x:y`, `WHEEL:n` and `DROP:path`. A row whose variable is set shows
LOCKED and names it.

**Checks run** (Apple Silicon Mac, `RelWithDebInfo`):

* `cw_runtime --smoke`: exit 0.
* `settings_menu_test`: 0 failed. It lays out 3,264 pictures: every tab and row, both menus, all
  six languages (Japanese and Korean show English, as before), keys and pad, every tag. It loads
  an old file with retired and unknown keys, finds every value kept, opens both menus on every
  row, and finds the file's bytes and date unchanged.
* The test can fail. Five planted faults were each caught: a line too long in French, a cap of 90
  read as 60, a menu that saves when it opens, a field of view that wraps, and a launcher window
  38 lines too short.
* The pictures of each tab were looked at, for both menus.

* The owner tried the menus on a Mac on 2026-12-25 and reports that they work. Which rows and
  which devices were tried was not recorded.

**Owed:** dropping a package; a 16:10 screen; Windows and Linux builds. The
commits of this section were built together, not one by one.

## §23: Case Zero's main menu without the online rows (2026-12-25)

| | |
|---|---|
| **Source** | Case Zero Recomp Forward `111c4ab`. `ed26c2c` for the encoder part only. `e8126aa` removed a row that Case Zero had added itself, so there was nothing to take |
| **Change** | JOIN CO-OP GAME, LEADERBOARDS and ACHIEVEMENTS leave the main menu |
| **Why** | The first two need the online service, which is not planned here. The third asks for a screen that only an Xbox 360 has |
| **Files** | `tools/patch_title_menu.py` is the reference, `RewriteTitle` in `runtime/host/overlay_gen.cpp` the port. Generator version 4 |
| **Control** | `CW_NO_PATCHED_ASSETS=1` shows the shipped menu. It also turns the key prompt files off |
| **Status** | The files are proven below. **The menu has not been seen in the game yet** |

The rows are this game's own, read from its `title.txt` in `mainmenu.big`:

| row | shipped Y | new Y |
|---|---|---|
| StartGame | 0.48611 | 0.48611 |
| JoinGame | 0.54167 | removed |
| Pictures | 0.59722 | 0.54167 |
| Leaderboard | 0.65278 | removed |
| Achievements | 0.70833 | removed |
| Options | 0.76389 | 0.59722 |
| TrialUnlock | 0.81944 | 0.65278 |
| ExitToArcade | 0.87499 | 0.70833 |

The focus chain is StartGame, Pictures, Options, then TrialUnlock and ExitToArcade as shipped.
Two hidden debug rows above StartGame are unchanged.

**The game's code does not look the removed rows up.** Widgets are found by a hash of their name
(`sub_827815D0`, times 33 then XOR).

* `Leaderboard` (`9F455B81`) is not in the image as a string, a hash or an immediate.
* `Achievements` is hashed once at startup into `82A75000`. Its only two readers, `sub_824F7CB8`
  (main menu) and `sub_824FEB50` (pause menu), compare it with the action of a pressed row.
* `JoinGame` is also the name of a screen. Its three uses are the screen table (`824B0BD8`),
  opening that screen (`sub_824E48B0`) and the action of the pressed row (`sub_824F7CB8`).
* The title screen looks up StartGame, DebugEnter, DebugJump, TrialUnlock and ExitToArcade
  (`sub_824C8220`, `sub_824C7E68`) and does not test the first, fourth and fifth for null. All
  stay. On a full game it hides TrialUnlock and copies that row's Y to ExitToArcade, so the menu
  closes up by itself and EXIT GAME is drawn at 0.65278.

**What differs from Case Zero:**

* The file goes to a new `assets/game_patched`, which the VFS already served. In `game_kbm` the
  menu would change back when the key prompts are off. So `CW_NO_NATIVE_KBM=1` no longer skips
  the generator.
* The archive is padded to its shipped 17,542 bytes, so `layout.bin` is not touched. That is how
  this port already treats `fecmn.tex`.
* The text is 34,403 bytes, over one 32 KB chunk, so the encoder needed the multi-chunk option.
  The shipped entry has two chunks too, and the game reads this archive as a loose file.

**Checks,** on the real generator source built alone, with the output in a scratch folder:

| check | result |
|---|---|
| C++ and Python `mainmenu.big` | identical, SHA-256 `4f70537e...` |
| Archive read back | 8 entries; the other 7 are byte-identical to the shipped ones |
| `title.txt` decoded again | 41,717 to 34,403 bytes; only the rows, links and Y values above differ |
| `game_kbm` from generators 3 and 4 | identical, except the version stamp |
| Generator 4 over a generator 3 install | asks to regenerate, then equals a fresh install |
| An archive that is already patched, given as the shipped one | refused by both, nothing written |

**Left alone:** the pause menu's own Friends, LeaderBoards and Achievements rows, which §28 takes out.
The unused
`Demo` menu in `title.txt` keeps its JOIN row: only the `enable_e3_demo_experience` setting shows
it, and no text file in the game's archives sets that.

**In the game** (Mac, 2026-12-25): the log shows the title served the new `mainmenu.big`, with 0 guest
faults and no freeze. The owner tried the menus and reports that they work. Which rows and which
devices were tried was not recorded.

**Owed:** Windows and Linux.

## §24: The draw thread does less per frame (2026-12-25)

From Case Zero Recomp Forward #4: `3a2fe71` and `0db0ebe`, each with its part of the review fix
`86a4f85`. On for every platform, as there.

| part | what changes | control |
|---|---|---|
| Frame reset | A helper, `cw-cbreset`, resets a slot's command buffer and recording pools once its fence signals. Each slot has a command pool of its own | `CW_VK_NO_ASYNC_CB_RESET=1`; `CW_VK_SHARED_FRAME_POOL=1` also restores the one pool |
| Replay progress | The draw thread publishes `g_tail` after a draw only every 4,096 dwords. Stores, interrupts, swaps and shader binds still publish at once | `CW_SPLIT_PUBLISH_EVERY=1` |

* **Merge:** one conflict, the MetalFX block, which is not here. No guest address is involved.
* **Left out:** `e746052`, a page filter that Case Zero measured as no gain. `5a9fae9`, a later change
  to the same lines, separates the two threads' cache lines and stays with #33.
* **Not from Case Zero:** the list in `cpu/thread_budget.cpp` now has a lock. Several threads add to
  it during boot, and this change adds one more.
* **The progress control is not store for store the old code:** both sides skip a repeated store of
  the same value at the end of a batch.

**The ownership rule** was compiled out of `vk_renderer.cpp` and run against a simulated GPU under
the thread sanitizer: 20,000 frames each with 1, 2 and 3 slots, with and without failed waits. No
early, missing or double reset, and no data race. Two copies broken on purpose both failed.

**Runs.** M4 Pro, 30 fps cap, MSAA off, no sound, one run each. All clean: 0 guest faults, 0
`no translated shader`, `truncated=0`, no freeze.

| run | default | both controls |
|---|---|---|
| Crowd, 110 s: frames reset ahead by the helper | 3,383 of 3,386 | 0 |
| `tail pub` a frame, samples at 2,500 draws or more | 3,663 | 6,075 |
| `wspace` waits | 0 | 0 |
| Packet walk, crowd frames | 1.77 ms | 1.84 ms |
| GPU, crowd frames | 11.12 ms | 11.68 ms |

* The three frames not reset ahead are the first use of each slot.
* Capped, one run a side, with few `tail pub` samples: no speed claim.
* Title with the validation layer, against the section 21 build: the same three messages on both,
  the same number of times. The layer has to be found first: Homebrew's needs
  `VK_LAYER_PATH=/opt/homebrew/share/vulkan/explicit_layer.d`, and without it the log says
  `NOT INSTALLED`. Its messages go to standard output, not to the log.
* The crowd level shows the same scene as the section 21 build at the same frame.
* The first launch of a new build took 39 s to its first frame, the next one about 1 s.

**Owed:** speed runs, a long play session (the helper resets sooner after the fence than before),
Windows and Linux.

## §25: PlayStation and Nintendo controllers, in the menus and in the prompts (2026-12-25)

| | |
|---|---|
| **Source** | Case Zero Recomp Forward at `5afe659`: `16d4c4e`, `54755de`, `aabd962` (layout setting, buttons by position), `037c126` (menu names), `2d41966` (takeover), `b174ca4`, `d3c7d9d`, `369f802` (icons), `4b9734c` (texts), `8894976` (release scripts) |
| **Method** | Three-way merge with the names changed. In `cpu/native_kbm.cpp` only the logic was taken |
| **Guest addresses** | None. The art is found by its texels and the texts by id in this game's own banks |
| **Status** | On a Mac with a real DualSense and Switch Pro Controller: the launcher, and the title with the DualSense. **Not yet played in a level** |

**What a player gets**

* CONTROLLER LAYOUT in the shared menu: AUTO, XBOX, PLAYSTATION, NINTENDO, saved as
  `controller_layout`. AUTO names the pad it found. An old settings file keeps every value.
* Buttons are read by **position**. The bottom one confirms and the right one goes back on every
  pad: Cross and Circle, or B and A on a Nintendo pad. The layout changes names and icons only.
* 18 of the 26 swapped prompt icons have PlayStation and Nintendo art. The sticks, R3 and the
  D-pad keep the game's.
* "Press A to continue" (39600) says X or B. PRESS START (10611) says PRESS + for Nintendo and
  stays START for PlayStation, because a new text has to fit in the old one's bytes.

**Derived here, not copied**

| what | how |
|---|---|
| the 18 icon slots | names, sizes and DXT5 records read from this game's `fecmn.tex`; they match Case Zero's, so the art is the same bytes |
| the two text ids | a census of the six string banks. Case Zero's 10015 does not exist here, and the dodge roll text names no button |
| the `+` in PRESS + | present in this game's `arialblk46` and `arialblk18` fonts |

**Added here, not in Case Zero**

* A Sony or Nintendo pad is known by its maker (054C, 057E) when SDL does not know the model.
* All connected pads are open, and a button press on a waiting one makes it the pad in use.
* A PlayStation or Nintendo pad is named in the launcher as soon as it is connected, and its
  prompts carry into the title screen when PLAY was pressed on it.

**With real pads** (Mac, 2026-12-25): a DualSense (054C:0CE6) is read as PLAYSTATION and a Switch Pro
Controller (057E:2009) as NINTENDO. With the first disconnected in the launcher, the second came into
use. At the title the log shows the PlayStation art in 27 places and 4 texts, with 0 guest faults.

**The launcher answered late, fixed here.** A DualSense lying still sends about 72 stick movements a
second, each one twice, and the launcher redrew its window for every event. When the screen took 60
redraws a second, events waited up to 516 ms. Events that change nothing no longer cause a redraw:
after the first second the longest wait was 6 ms (M4 Pro, one 12 s run each). Case Zero's launcher
has the same loop.

**Checks run**

* `settings_menu_test`: 0 failed, 6,912 pictures with nothing cut, six languages, three layouts.
  Six planted faults each made it fail.
* Virtual pads against the code of `window.cpp`. SDL2 2.32.10, which releases ship: 20 of 20
  models right, among them DualShock 4, DualSense, Switch Pro and the Joy-Con pair. sdl2-compat
  2.32.76, which a Homebrew build uses: 18 of 20; the Hori and PowerA Switch pads read as XBOX.
* Takeover on unplugging and switching by a press, both ways, on both SDL versions.
* The swap code on the real art and the six real banks: every art is recognised, no text changes
  length, and going back to keys restores every byte.
* The packaging loops copy 36 icons and refuse when one is missing (macOS and Linux run, the
  PowerShell one only read).
* macOS build, and `cw_runtime --smoke` exits 0.

**Owed**

* Prompts in a level, the pause menu, the Nintendo prompts in the game, and changing from one pad to
  the other by a press.
* Windows and Linux builds.
* The photo camera shows LB/RB for zoom, or the same buttons of the other layouts, while a pad
  zooms with its right and bottom buttons. Older than this section, for every pad;
  `native-kbm-import.md` has the reason.
* The How to Play picture is a photo of an Xbox 360 pad, two tutorial pictures have a painted RB,
  and the LS/RS labels stay.

## §26: The register hazard check, and no more interrupt bits in the translated code (2026-12-25)

First step of story 3.1. Every other recompiler option is still off. (Section 25 belongs to another
branch.)

| | |
|---|---|
| **Source** | Case Zero Recomp Forward #3, as of `5afe659`: `0e4190f`, `97b8f0d`, `53cf245` and `7e046e1` for the check, the accepted list and the options-off script |
| **Change** | `skip_msr = true`: `mfmsr` and `mtmsrd` are no longer translated |
| **Why it is safe** | The game uses them only to turn interrupts off around a `lwarx`/`stwcx.` pair. The host never read the value, and the pair works through a compare and swap that does not use it |
| **Control** | `tools/gen_ppc_options_off.sh`, then a build with `-DCW_PPC_DIR=` pointing at its output |
| **Runtime code** | None changed |

**What differs from Case Zero:**

* **Two rules in the check.** A small direct callee that never writes a register preserves it, and a
  call ends the life of the `mfmsr` value in `r0` and `r3` to `r12` unless the callee reads it. Case Zero
  needed neither. The evidence is in [register-hazards.md](register-hazards.md).
* **It refuses a tree made with a checked option on.** Such a tree has no `mfmsr` left to check, and the
  original reported it clean.
* **The options-off script refuses unsafe places:** another checkout, this one's own `ppc/` or `assets/`,
  a tracked folder, or a folder with links in it.
* **The accepted list is our own,** made from this image: 7 functions. Their tripwires are not written.
  `skip_msr` does not use the list, so the check asks for them only when `cr`, `ctr`, `xer` or `reserved`
  is checked. That check fails on purpose until they exist.

**The generated code, compared with the `ppc/` in use:**

| | |
|---|---|
| Files | 233 on both sides, 186 identical, 47 changed |
| Lines removed | 850: 268 `ctx.rN = ctx.msr` and 582 `ctx.msr = ...`, each under its own `mfmsr` or `mtmsrd` comment |
| Lines added | 1, `#define PPC_CONFIG_SKIP_MSR` in `ppc_config.h` |
| Anything else | None. The old files with those 850 lines taken out equal the new files |

**Checks:**

| check | result |
|---|---|
| Recompiler output | 0 `ERROR`, 0 `jump outside function` |
| Hazard check for `msr` | clean, 0 of 268 sites. Before the rules: 2 |
| Its self-test | 48 of 48. Seven faults planted in the rules each fail it |
| `find_dropped_branches.py` | none |
| `find_unlowered_switches.py` | 0 defects, 2 harmless thunks |
| `fix_switch_function_bounds.py` | nothing new |
| Atomic add `sub_8285B4C8`, 8 threads, 2,400,000 calls | no add lost, every result returned once, with the option off and on. A copy with a plain store loses most of them |
| 64-bit exchange `sub_825B5B38`, 200,000 random inputs | same results off and on |
| macOS build, then `cw_runtime --smoke` | builds, exit 0. Machine code of the translated part: 36,570,007 bytes, was 36,587,019 |

**Runs.** M4 Pro, 30 fps cap, MSAA off, no sound: title 79 s, crowd level 104 s, Case 2-1 134 s with one
Bink movie. 0 guest faults, 0 `no translated shader`, `truncated=0`, no freeze, and the pictures look
right.

**Owed:** a save and load; a longer session; Windows and Linux builds. Speed is not measured, and no
gain is claimed.

## §27: Held items show their own texture (Case Zero #12: `395458c`, `a214cc2`), 2026-12-25

A held item can show another object's picture. Case Zero found two ways for that to happen, both in
code this game shares. It later found a third, the one it could show in play: see §44.

| part | what changes | control |
|---|---|---|
| Slot reuse | With the texture heap full, a new texture that fails to build gives its recycled slot to a free list. It used to move the counter back, which handed out a slot a live texture still owned | none |
| Captured scenes | A block-compressed fetch at a captured scene's address is served from guest memory. A resolve cannot write a compressed format, so it is never the scene | `CW_VK_SNAPSHOT_ANY_FORMAT=1` |

* **Merge:** no conflicts. No guest address is involved.
* **Not covered:** an uncompressed texture at such an address. By format alone it looks like a real
  read of the scene.
* Case Zero never confirmed in play that these cause the wrong textures its players reported.

**Forced failures.** A temporary build, not committed, failed every eighth image built in a recycled
slot and counted live owners each time a slot was handed out. Crowd level, 80 s,
`CW_VK_MAX_TEXTURES=256`:

| | this code | old slot code |
|---|---|---|
| Forced failures | 94 | 81 |
| Reused from the free list | 94 | 0 |
| Slot handed out while still owned | 0 | 264 |

Judge a run at 256 slots by its counters only. Most textures find no slot, so the picture is broken
on both sides. At the default 65,536 slots this path is not reached in these runs.

Since §44 the free list also holds the slots of textures freed by the memory limit, and it is used before
new slots are taken. The table above is from before that.

The same build treated one captured scene's address as compressed, on the title: refused 159 times by
default, 0 with the control.

**Final build, default settings.** M4 Pro, 30 fps cap, MSAA off, no sound: two crowd runs, 115 s and
105 s, with 0 guest faults, 0 `no translated shader`, `truncated=0` and no freeze. Neither fix engaged:
0 compressed fetches at a captured scene and no full heap. The picture looks right.

**Owed:** a play session that picks up, throws and swaps items at the default heap size; Windows and
Linux.

## §28: The pause menu without its online rows (2026-12-25)

Not an import. It finishes §23, which cleared the main menu only.

| | |
|---|---|
| **Change** | FRIENDS, LEADERBOARDS and ACHIEVEMENTS leave the pause menu. QUIT follows OPTIONS |
| **Why** | As in §23. FRIENDS only invites players to a co-op game |
| **Files** | `tools/patch_pause_menu.py` is the reference, `RewritePause` in `runtime/host/overlay_gen.cpp` the port. Generator version 5 |
| **Control** | `CW_NO_PATCHED_ASSETS=1` shows the shipped menu. It also turns the key prompt files off |

The menu is `igpause_master.txt` in `ingame.big`. The rows stand together, so QUIT moves from Y 0.87472
to 0.65603 and BOOT from 0.94761 to 0.72893, both values of removed rows. BOOT removes the other
player of a co-op game. It stays: the title hides it while there is none.

**The game's code and the removed rows:**

* `LeaderBoards` and `Achievements` are never looked up on this screen.
* `Friends` is looked up by `sub_824C0128`, which keeps the row at `+0x44`. Of the pause menu's own
  methods only `sub_824EC2F0` reads it. It hides the row and gives its Y to QUIT, with no null check,
  when the byte at `82A744EE` is set.
* That byte is the `enable_prolog_experience` setting, Case Zero's mode. The shipped pause menu
  shows FRIENDS, so it is off here. **Never turn it on together with this file:** the game would
  read through a null pointer.

**Two layers carry `ingame.big`,** this one and the key prompts (`game_kbm`, the camera bar), and only
one is served. Both now leave the rows out.

**The size.** `layout.bin` pins the archive at 110,788 bytes.

* The keyboard version was 111,056 bytes, 268 over its pin. That was an open finding, and it is closed:
  both versions are now padded to exactly 110,788.
* Without the rows the archive was still 111,788 bytes, because our LZX encoder packs large text worse
  than the original one. It gained an opt-in mode that picks matches by their real cost
  (`tight_parse`). The entry is 11,610 bytes with it and 13,358 without; the shipped one is 12,358.
* The stream format is the same. Only this entry uses the mode, so every other generated file keeps
  its bytes.

**Checks on the files:**

| check | result |
|---|---|
| C++ and Python, both `ingame.big` and `mainmenu.big` | identical |
| Archives read back | 48 entries; only `igpause_master.txt` differs, and `cameraview.txt` in the keyboard one |
| `igpause_master.txt` decoded again | only the rows, links and Y values above differ |
| Generated files against version 4 | only `ingame.big` and the version stamp differ |
| Version 5 over a version 4 install | equals a fresh install |

**In the game.** M4 Pro, crowd level, 30 fps cap, MSAA off, no sound, 205 s, over a version 4 install:
0 guest faults, 0 missing shaders, no freeze. The menu shows ten rows, from RESUME GAME to EXIT GAME. DOWN
from EXIT GAME goes to RESUME GAME and UP goes back. HELP & OPTIONS opens and closes, and the game
resumes. The game served the keyboard version. The pad-only version holds the same menu bytes and was
not run by itself.

**Owed:** Windows and Linux.

## §29: The storage device prompts are hidden (Case Zero #48: `9ed4b20`), 2026-12-25

| | |
|---|---|
| **Change** | "Select storage device" is gone from the file selection screen and from Help & Options, opened from the title or the pause menu. Its button does nothing there |
| **Why** | The console could save to a hard disk or a memory unit. There is one place for saves here |
| **Files** | `runtime/cpu/storage_device_button.cpp` |
| **Control** | `CW_STORAGE_DEVICE_BUTTON=1` brings the prompts and the button back |

The addresses are this game's own:

| | Case Zero | here | how it was matched |
|---|---|---|---|
| File selection, setup | `824D8ED0` | `824C8588` | same instructions, only match; looks up `w_button_device` |
| File selection, buttons | `825027F0` | `824F8720` | same slot (12) of the same class table |
| Options, setup | `824D6600` | `824C5C08` | same slot (18); looks up `button_select_storage_device` |
| Options, buttons | `825002C0` | `824E24A8` | same instructions, only match; same slot (23) |
| Pause menu, setup | `824CEA18` | `824C0128` | looks up `button_changestorage` |
| Pause menu, its prompt | `+448` | `+456` | where that lookup is stored |

**What differs from Case Zero:**

* The file hooks the Options setup itself. Case Zero does it from its PC options file, which already
  hooked that function; nothing here did.
* Case Zero clears the caller's return address before it calls game code. That matters only with the
  recompiler's `skip_lr`, which is off here. **Add it back if `skip_lr` is turned on.**
* `sub_824F8720` is written differently: Y can open a warning first. It still leads only to the same
  choice of device.

**Checked on an M4 Pro, macOS, 30 fps cap, MSAA off:** three runs of 89 to 175 s, each with 0 guest
faults and 0 missing shaders.

| Screen | Default | `CW_STORAGE_DEVICE_BUTTON=1` |
|---|---|---|
| Options from the title | no prompt; Y does nothing | "Select storage device" is shown |
| File selection | no prompt; Y does nothing | "Device selector" is shown |
| Options from the pause menu | no prompt, "Select" stays; Y does nothing; going back and resuming work | not run |

Y shows nothing in the control runs either, because the runtime has no device picker to open. So the
pictures prove that the prompts are hidden, not that the button is blocked.

**Owed:** Windows and Linux.

## §30: Frame times can be seen and logged (Case Zero #16, #24, part of #50), 2026-12-26

| | |
|---|---|
| **From** | `a0af8e6` (the graph), `6c48209` and `d20541b` (the log), `c403d9a` (the frame trace's new columns), `9a066ed` (thread CPU time on a Mac), one helper of `48bd173` |
| **Change** | F6 shows a graph of the time between frames. `CW_PACING_LOG=<file>` writes the same samples: a P line per present, a D line per completed present wait, an X line when a wait times out |
| **Files** | `runtime/host/pacing_graph.*`, `vk_renderer.cpp`, `window.cpp`, `vd.*`, `file_imports.cpp`, `guest_thread.cpp`, `tools/title_bench.py` |
| **Controls** | `CW_VK_NO_PRESENT_WAIT=1` leaves the present wait out, and the samples are then present calls. `CW_PACING_GRAPH=1` starts with the graph shown |

**On macOS these are not display times.** Case Zero measured that MoltenVK completes the present wait
when the GPU has finished, not when the frame is shown. Judge pacing there with `CW_VK_PACE_TRACE` (§31).

**What differs from Case Zero:**

* There is no name for the engine's state here, so every P line ends in `?`. `title_bench.py` finds the
  title screen by its draws instead: about 135 a frame while it loads, 730 or more on the title.
* There was no `CW_SETTINGS_FILE` then (added in §43). `title_bench.py --settings` copies the file into a save folder of the
  run's own.
* The graph uses the font the menus already share.

`CW_VK_FRAME_TRACE` rows gain six columns: `nowNs`, `mainCpuUs`, `guestDrawCpuUs`, `fileReads`,
`fileKB` and `fileUs`. They split a long frame into busy, reading or waiting.

**Checked on an M4 Pro, macOS, 1280x720, 30 fps cap, MSAA off:** build and smoke; title 49 s and crowd
115 s (peak 3,956 draws) with the graph and the log on, 0 guest faults, 0 missing shaders,
`truncated=0`. `title_bench.py` scores the title's log. The graph was drawn from sample data and looked
at; the F6 key itself was not pressed.

**Owed:** F6 in play, Windows and Linux.

## §31: Each frame is timed to a screen refresh (Case Zero #2, #10, #22, #50), 2026-12-26

| | |
|---|---|
| **From** | `48bd173`, `1aace5d`, `a29fbda`, `8240490`, `be065d6`, `8f565e5`, `05384de`, `249f387`, `b2f44c1`, `f4c637e`, taken as one end state |
| **Change** | With VSync on and a cap below the refresh rate, each present names the refresh it is for, so frames stay up equally long |
| **Why one end state** | Before `f4c637e` (#50) a finished frame waited for a share of the frame period, which Case Zero measured as 44 ms at 30 fps against 21 ms after |
| **Files** | `runtime/gpu/present_pacing.*`, `vk_renderer.cpp`, `tools/present_pacing_test.cpp` |
| **Controls** | `CW_VK_PRESENT_PACING=0` (off), `CW_VK_PACE_LOW_LATENCY=0` (the longer wait), `CW_VK_PACE_FRACTIONAL=0` (whole ratios only) |
| **Instruments** | `CW_VK_PACE_STATS=1`, `CW_VK_PACE_TRACE=<file>`, `CW_VK_SWAP_IMAGES=N` |

It uses `VK_EXT_present_timing` where the driver has it, else `VK_GOOGLE_display_timing` (macOS). With
neither, or when the reported times are not on the clock they should be, it stands down and the `[pace]`
lines say why. The method is in Case Zero's `docs/present-pacing.md`. No guest address is involved.

**What differs from Case Zero:** the MetalFX parts are left out, because MetalFX is not here.
`present_pacing.cpp` is the same as there.

**How to measure it:**

* Fullscreen. In a window MoltenVK can report the time its own callback ran in place of the display time.
* With the game in front. As soon as another app is, most times are stand-ins again.
* With the cap from the settings file. `CW_FPS_CAP=30` gives 31.25 fps, which does not divide 120 Hz.

**Measured on an M4 Pro, macOS, borderless, 120 Hz, VSync on, title screen, 1280x720, MSAA off.** One run
an arm. Only stretches with real display times are scored. "Wait" is from the present call to the display.

| Cap | Arm | frames scored | held evenly | median wait |
|---|---|---|---|---|
| 30 | pacing off | 950 | 99.8% | 14.1 ms |
| 30 | `CW_VK_PACE_LOW_LATENCY=0` | 800 | 99.6% | 33.6 ms |
| 30 | **default** | 1,000 | 99.7% | 15.7 ms |
| 40 | pacing off | 1,100 | 4.5% (mostly 2 and 4 refreshes) | 15.8 ms |
| 40 | **default** | 1,100 | 99.8% | 15.0 ms |
| 60 | pacing off | 400 | 0.8% (mostly 1.5 and 2.5 refreshes in turn) | 16.1 ms |
| 60 | **default** | 550 | 100% | 18.6 ms |

**Corrected 2026-12-27:** the 30 fps figure depends on where the run starts. Some runs are uneven. See the
end of §39.

So at 30 fps pacing changed nothing that can be seen here and costs 1.6 ms. At 40 and 60 fps it
made uneven frames even. An earlier 30 fps run of the long-wait arm read 26.1 ms, so that figure moves between runs.

`present_pacing_test` passes, and a copy of the scheduler broken on purpose fails it. Crowd level, 115 s in
a window (peak 4,254 draws): 0 guest faults, 0 missing shaders, `truncated=0`.

**VSync off and on from the menu during a run:** no faults, and the setting was saved. On macOS the present
mode is FIFO either way, so this does not test a tearing mode.

**Found on the way, not from this change:** in Fullscreen, and after switching to Borderless from the menu
during a run, the swapchain was rebuilt many times (110 and 16). It did not happen in the nine runs that
started in Borderless. **Corrected:** this entry first said that it went on for the whole run and that points
against pixels was the likely cause. The logs show a burst that ended by itself, and §36 has the cause.

**Owed:** play with a pad, Windows, Linux, other refresh rates.

## §32: The menu offers only caps the screen can show (Case Zero #23, #10), 2026-12-26

| | |
|---|---|
| **From** | `fcbc495` (the caps), `b91025c` (the live change) |
| **Change** | FRAME CAP offers OFF and the refresh rate divided by a whole number, down to 20 fps. On 120 Hz: 20, 24, 30, 40, 60, 120. A cap changed in play also updates the refresh rate the game keeps |
| **Why** | A cap that does not divide the refresh rate cannot hold every frame equally long |
| **Files** | `runtime/host/refresh_caps.*`, `display_refresh.*`, `settings_menu.cpp`, `settings.cpp`, `window.cpp`, `runtime/gpu/vd.cpp`, `runtime/cpu/refresh_rate_sync.*`, `tools/refresh_caps_test.cpp` |
| **Control** | `CW_NO_REFRESH_SYNC=1` leaves the game's rate as it was at launch |

A saved cap that does not fit runs at the nearest one that does, and the log says so. The file is not
rewritten, so the old cap comes back on the old screen. A tie goes to the lower cap: 90 on 120 Hz is 60.
`CW_FPS_CAP` and `CW_VBLANK_MS` are never moved.

The addresses are this game's own:

| | Case Zero | here | how it was matched |
|---|---|---|---|
| Display setup | `8284CA80` | `825BFEE8` | calls `VdQueryVideoMode`, adds 0.5 and stores the rate at device `+21764` |
| Swap scheduler | `82841878` | `825BE690` | reads `+21764`, works out how much of the refresh has passed and may add a tick. Not hooked |

**What differs from Case Zero:** its `pc_options.cpp` part is in `settings_menu.cpp` here, as in its own
later menu, and `settings_menu_test.cpp` checks the caps on 120 Hz.

**Checked on an M4 Pro, macOS, 120 Hz, in a window, VSync on:**

* `refresh_caps_test`, `settings_menu_test` and `present_pacing_test` pass.
* Title screen, cap changed in Options > Visuals from 30 to 24 and back: the game ran at 24.0 and then 30.0
  fps, and the log shows `[refresh] guest refresh rate 60 -> 48 Hz` and `48 -> 60 Hz`. With
  `CW_NO_REFRESH_SYNC=1` it says the rate was left as it was. No difference in speed was looked for there.
* Cap changed in the menu 30, 40, 60 and back: 40.0 and 60.0 fps, and the refresh rate followed each time.
* A settings file with `fps_cap=90` ran at 60 and still said 90 afterwards.
* Crowd level, 114 s at 30 fps (peak 4,246 draws): 0 guest faults, 0 missing shaders, `truncated=0`.

**Owed:** a real screen at another refresh rate, moving the window between screens, Windows, Linux.

## §33: Repeated draws and new textures cost less (Case Zero #17, #19), 2026-12-26

| | |
|---|---|
| **From** | `26883dc` (caches), `65bcf48` (decode on workers), `b125fd4` (images, staging, transfer queue), `a9d22d0` (log line) |
| **Change** | The per-draw tables are smaller to read, and the first decode of a texture leaves the draw thread |
| **Why** | Both are draw thread time. Case Zero read 6.92 to 6.45 ms on one pair of runs and called it preliminary |
| **Files** | `runtime/gpu/vk_renderer.cpp` |
| **Guest addresses** | None |

| Control | What it brings back | In the log |
|---|---|---|
| `CW_VK_TEXMEMO_1WAY=1` | One texture memo entry per slot | `[texmemo] two memo entries` or `one memo entry` |
| `CW_VK_TEXMEMO_OLD_LOOKUP=1` | Two table lookups on a memo miss | `[texmemo] one lookup` or `two lookups` |
| `CW_VK_NO_TEX_WORKERS=1` | Decode, image and staging copy on the draw thread | `[texasync] ON` or `OFF`, and the counter `texture: async decode queued` |
| `CW_VK_COPY_QUEUE=1` | Not a control: turns the transfer queue on | `[texcopy] ... ON` or `OFF` |

The new table layouts, the pipeline table and the capture filled in place have no switch, as in Case Zero.
The comparison for those is a build from before this section.

Since §44, images are freed during play and their place in the memory blocks is used again. The blocks this
section moved to the workers only filled up.

**What differs from Case Zero:**

* **The transfer queue is off by default.** Case Zero turns it on where the device has one. A texture
  refreshed in place is copied into an image that an earlier frame may still be reading, and nothing orders
  two queues there. MoltenVK has no such queue, so it has run in neither port. Case Zero has the same gap.
* The golden texture store and its gravel texture are not here, so those parts of the moved code are left out.
* `CreateImage` writes a log line, not a counter, when a memory block cannot be allocated, because a worker
  can be the caller and only the draw thread may write counters.
* `CW_VK_TEXMEMO_1WAY` and `CW_VK_TEXMEMO_OLD_LOOKUP` log both sides.

`af6f8ec`, the stale chunk fix that Case Zero made later, is already here (see the log entry of the
macOS submit changes).

**Checked:** each commit builds and passes `--smoke`; `present_pacing_test`, `refresh_caps_test` and
`settings_menu_test` pass. Two throwaway tests on code taken from the file: the pipeline table and
`FlatCache` against `std::unordered_map` (2.2 million random operations, address and undefined behaviour
sanitizers) match, and the worker queue ran 43,979 decode and copy jobs under the thread sanitizer with no
race and no wrong byte.

**In the game** (M4 Pro, 30 fps, MSAA off, all with 0 guest faults, 0 missing shaders and `truncated=0`):

| Run | Result |
|---|---|
| Title, default | 125 textures decoded on workers, memo served 82.9% |
| Title, build before this section | memo served 80.0% |
| Crowd 115 s, default | 1,342 textures on workers, memo served 74.8% |
| Crowd 115 s, all three controls | none on workers, memo served 71.5% |
| Crowd 115 s, `CW_VK_TEXMEMO_VERIFY=1` | 0 disagreements |
| Title, `CW_VK_TEXMEMO_VERIFY_POISON=1` | all 1.18 million checks disagree, so the check can fail |

Two pictures a side in play show the same scene with the same textures. Neither has a crowd in view.

Title with the validation layer, against the build before this section: the same three messages on both, the same
number of times. Together with §34 to §36, crowd level in fullscreen for 115 s (peak 4,228 draws) is clean too.

**Speed: no difference found.** Six uncapped crowd runs without a window (`CW_NO_WINDOW=1`), MSAA off, 1600x900, in the
order old, new, new, old, old, new with 60 s between them. "Old" is the build before this section. Frames of 2,500
draws or more, in ms:

| | old | new |
|---|---|---|
| Mean frame, each run | 8.67, 8.57, 8.62 | 8.49, 8.81, 8.59 |
| Mean frame, all | 8.62 (116.0 fps) | 8.63 (115.9 fps) |
| Packet walk, all | 2.69 | 2.73 |
| GPU, all | 6.43 | 6.65 |

macOS Low Power Mode was on for all six, and two of the old runs started with a load average above the bench's limit
(9.03 and 3.71), so its own rule does not admit those. No run froze. The new code is kept for what it takes off the draw
thread, not for a gain seen here.

**Owed:** speed outside Low Power Mode, pictures of a crowd, `CW_VK_COPY_QUEUE=1`, Windows and Linux.

## §34: The Mac window uses the screen's real pixels (Case Zero #2), 2026-12-26

| | |
|---|---|
| **From** | `becaab2` (the window), `ac6c8d4` (sizes compared in pixels), `1ee9c29` (the size at launch); the size lists as they are on its master (`f695a7e`, `ced4abe`) |
| **Change** | The game window is created with `SDL_WINDOW_ALLOW_HIGHDPI` on macOS, and window sizes in points are converted to pixels wherever they meet a resolution |
| **Why** | The drawable was the window's size in points. On a 2x screen the picture was shown at half the screen's pixels and stretched |
| **Files** | `runtime/host/window.cpp` |
| **Control** | `CW_NO_HIGHDPI=1` |

One change, because the window alone would open a saved 1280x720 at 2560x1440 pixels. It also ends a wrong
limit: the screen was read as 1147x745 (points) where it has 2294x1490 pixels, so every saved size above
1280x720 ran at 1280x720 and the RESOLUTION row had no sizes to offer.

**What differs from Case Zero:** a saved size larger than the screen still runs at 1280x720. Its fit to the
screen (`39dfd09`, `b147f6e`) is not taken here.

**Checked:** build, `--smoke`, `settings_menu_test`, `refresh_caps_test`, `present_pacing_test`.

**In the game** (M4 Pro, 30 fps, MSAA off, one run an arm): a 1280x720 window has a 1280x720 swapchain, and 1058x596
with `CW_NO_HIGHDPI=1`. Fullscreen has 2294x1438 against 1147x719. Crowd level, 115 s each in fullscreen: 0
guest faults and 0 missing shaders on both sides, and mean heavy frame 34.68 and 34.70 ms.

**Owed:** sharpness by eye, the RESOLUTION list, the mouse in the settings panel, a 1x screen, moving between
screens.

## §35: The Mac offers WINDOW and FULLSCREEN (Case Zero #2), 2026-12-26

| | |
|---|---|
| **From** | `34cc4fd` |
| **Change** | On macOS DISPLAY MODE has two values. FULLSCREEN is SDL's desktop fullscreen, stored as Borderless (1). A saved 2 loads as 1. Windows and Linux keep three |
| **Why** | macOS has no exclusive fullscreen. With `SDL_WINDOW_FULLSCREEN` the wanted size was the panel's 2294x1490 and the layer stayed 1147x612, so the swapchain was rebuilt on every frame until the first window event corrected it (110 times in one start) |
| **Files** | `runtime/host/settings.cpp`, `settings.h`, `tools/settings_menu_test.cpp` |
| **Control** | None, as in Case Zero |

**What differs from Case Zero:** the menu already asked `Settings_DisplayModeCount` and
`Settings_DisplayModeName`, so no menu code changes.

**Checked:** `settings_menu_test` loads a saved 2 as 1 on macOS and reads the two names.

**In the game:** a start with `display_mode=2` loads as 1, opens at 2294x1438 and has 0 rebuilds, against 110
before. The very first start of the new build drew nothing in 50 s; the same run later was fine. A first start
on this Mac is known to be slow.

## §36: The swapchain waits for a moving window (Case Zero #2), 2026-12-26

| | |
|---|---|
| **From** | `3f9eb09` |
| **Change** | On macOS a rebuild for a new size waits until the wanted size has held for 150 ms, and retries go at most every 100 ms. The old swapchain keeps presenting. The first one is never held |
| **Why** | See below |
| **Files** | `runtime/gpu/vk_renderer.cpp` |
| **Control** | None, as in Case Zero. The counter `swap: rebuild held until the window settles (macOS)` shows that it engages |

**The cause.** Two threads disagree about the size. The wanted size is published by the window thread when it
handles a window event. The real size is read from the surface by the draw thread. `SDL_SetWindowFullscreen`
does not return until macOS has finished its animation, so the window thread publishes nothing while the
layer already has its new size. Each frame then saw "wanted 1058x596, swapchain 1147x719", rebuilt, got
1147x719 again and asked for another try. The log shows it: 16 rebuilds, then `display mode -> borderless
fullscreen` and `window drawable 1147x719`, and none after that.

So the rebuilds were a burst during the switch and not a loop that went on, and points against pixels was
the cause only in the old Fullscreen mode (§35).

**Limit:** while the window thread is held up, retries still happen ten times a second. Case Zero measured 7
swapchains for one switch, down from about 55.

**Checked:** build, `--smoke`.

**In the game:** WINDOW to FULLSCREEN and back from the menu took 5 rebuilds each way, against 16 for one switch
before. The last size was right both times, and the game stayed at 30 fps with no faults.

**Owed:** dragging the window's edge.

## §37: The tiled scene is drawn once (Case Zero's `tile-once`), 2026-12-26

| | |
|---|---|
| **From** | `a4ef12a` (stream dump and replay diff), `bc9a957`, `43a46bb`, `a408dfc` (the change), `359a346` (on by default) |
| **Change** | The first of the two tile runs is drawn at full width and the second is skipped |
| **Why** | The second run repeats the whole scene's draws. Case Zero measured 43% fewer draws at its crowd, and it is the same here |
| **Files** | `runtime/gpu/pm4.cpp`, `pm4.h`, `pump_split.cpp`, `pump_split.h`, `vk_renderer.cpp`, `vk_renderer.h`, `runtime/main.cpp`, `tools/pm4_tile_replay_diff.py`, `tools/crowd_bench.py` |
| **Control** | On by default. `CW_PM4_TILE_ONCE=0` is the old way, `N` alternates. The log names the side |
| **Record** | `docs/tile-once.md` |

**What differs from Case Zero:** a scene in three bands is refused, because this
title has that layout and Case Zero's rules would lose the middle band without a word. Poison 1 clears
to the opposite depth, because this title clears to 0.0. The replay diff has a `--check` verdict. The
dump waits for 2500 draws, not 7000.

**Guest addresses:** none in the code. The tiling functions named in `docs/tile-once.md` were found in
this image, and their code is the same as Case Zero's.

**Checked without the game:** build, `--smoke`, the three unit tests, `tools/pm4_tile_replay_diff_test.py`, the state
machine compiled alone, and the bench on saved runs.

**Measured in the game, 2026-12-26:** 115 tiled scenes from the crowd, the title, Case 2-1 and the New
Game intro pass `--check`. With it on, all four report 0 unexpected. On a paused scene
2 of 921,600 pixels differ between the two ways, by at most 3 of 255, and poison 1 makes the right half
magenta. `docs/tile-once.md` has the details.

**Speed, 2026-12-26:** three uncapped AutoChuck runs on an M4 Pro, heavy views without zombies. GPU about 3.7 -> 3.0 ms, packet walk 1.3 ->
0.8 ms, frame 0.17 to 0.26 ms shorter (about 4%). The bench refused two of the runs, so the numbers come
from the frames around each switch. `docs/tile-once.md` says how, and where the bench disagrees.

**With zombies in view:** the tutorial's fight, paused three times. Depth is identical, and 2 to 11 of
921,600 pixels differ past a brightness drift that both ways have. Every scene there held a tile rect, and
drawing those at the left origin only (poison 2) visibly broke 194,221 pixels. After that the default
went from 0 to 1.

**Owed:** speed with zombies in view, Windows and Linux.

## §38: Late frames go out at once, and small CPUs are left unpinned (Case Zero #27, #28, #18), 2026-12-26

| | |
|---|---|
| **From** | `98aeb20` (#28, late frames), `80c23b9` and `a332176` (#27, the wake), `c57f936` (#18, thread placement) |
| **Change** | A frame that is late for the cap has its vblank brought forward. A ring kick ends the walk's nap, and on Windows a walk held for the vblank waits for that exact moment. A Windows PC with four or fewer performance cores gets no thread placement by default |
| **Why** | The cap is two vblanks, and the title releases a frame only on one. At 30 fps a frame that needs 34 ms was held to 50 |
| **Files** | `runtime/gpu/vd.cpp`, `runtime/gpu/pump_split.cpp`, `pump_split.h`, `runtime/cpu/ring_kick.cpp` (new), `runtime/cpu/thread_budget.cpp`, `runtime/CMakeLists.txt` |
| **Control** | `CW_CAP_LATE`, `CW_PUMP_WAKE` (`2` is the kick alone), both `1` on Windows and `0` elsewhere, `N` of 16 or more alternates. `CW_GUEST_PIN=1` or `2` forces placement, `0` turns it off |
| **Instruments** | `CW_PUMP_NAP_CENSUS=1` says what the walk's naps wait for. `CW_PUMP_NAP=1` naps by spinning, a bound and not a setting |

**What differs from Case Zero:** the kick hook has its own file, because Case Zero's sits in a probe
file that is not built here. `CW_PUMP_WAKE=0` and `CW_CAP_LATE=0` are logged on every platform, at the
start. Case Zero turned late frames on for iPadOS later. That is not taken.

**Guest addresses, found in this image:** the ring kick is `sub_825B6418` (Case Zero `828455C0`, all 319
instructions match, one match only). It stores the write pointer at `+0x2ACC` and then in `0x7FC80714`,
and no other code in the image writes that register. The swap scheduler is `sub_825BE690` (Case Zero
`82841878`, 149 instructions, one match only). It is read, not hooked: it queues a late frame for the
next tick, which is what the change relies on. Threads are still bound by identity (§13).

**How it meets present pacing (§31).** The two work at different points. The early vblank decides when
the title may go on. Present pacing decides which screen refresh shows the frame. No code is shared.
- **On time:** nothing changes. The rule needs a frame due on the very next tick and a whole cap period
  since the last release.
- **Now and then late:** the next frames start sooner, so fewer refreshes are missed. Present pacing may
  read the late frames as a sign to wait longer, which adds some delay.
- **Always slower than the cap:** frames come at their own pace and no longer in whole vblanks. The
  frame rate goes up. On a 120 Hz screen the frames then stay for 4 or 5 refreshes in turn, where before
  they could all stay for 6. Faster, but less even.
- **VSync off or cap OFF:** pacing is not used with VSync off, and the early vblank still works. With
  the cap OFF the early vblank does nothing.

An early vblank also moves the ones after it, so the title counts a few more of them in a second. With
the cap OFF it already gets one every millisecond.

These cases come from a small simulation of the title's rule, this file's pacing code and a 120 Hz
screen. They are not measurements of the game.

**Checked:** build on macOS, `--smoke`, and the three unit tests. The Windows parts were not compiled.
Case Zero measured the gain on Windows only, and says Linux and macOS are still to be measured.

**Measured in the game, 2026-12-26, M4 Pro, 30 fps cap, MSAA off:** no gain, because this Mac is almost
never late at that cap. Five runs, no fault and no missing shader.
- **Title, fullscreen, in front, 120 Hz:** frames held for exactly four refreshes 100.0% with
  `CW_CAP_LATE=0` and 99.9% with `1`, one run each (some later runs were uneven, see the end of §39). The early vblank came 2 times in 4,096.
- **Crowd:** `CW_CAP_LATE=120`, `CW_PUMP_WAKE=2`, and both at `1`. Median 33.3 ms and 99th percentile
  33.5 ms in all three.

So the rule leaves frames that are on time alone. What it does for late ones is not shown here.

**Owed:** a machine that misses the cap, a Windows build, and a run on a PC with four performance cores.

## §39: Less work and less sharing between the two graphics threads (Case Zero #33, #36), 2026-12-27

| | |
|---|---|
| **From** | #33: `76a7f96`, `f9cf90b`, `4b07b98`, `2f8b454`, `5a9fae9`, `aedc6cd`, `ca837cd`, `2d1b75f`. #36: `ff65134`, `fae5a55` |
| **Change** | The walk writes the constant screen extents itself. A run of vertex constants that changes nothing is dropped. The two threads' counters and cursors have cache lines of their own. The walk runs again right after a vblank. Entering a critical section no longer reads the clock |
| **Fix that must come with it** | A saved bone palette is reused only when it is long enough for the draw |
| **Why** | Case Zero measured a 5 to 7.6% shorter frame on a Windows laptop |
| **Files** | `runtime/gpu/pm4.cpp`, `pump_split.cpp`, `pump_split.h`, `vd.cpp`, `vk_renderer.cpp`, `runtime/kernel/imports.cpp`, `audio.cpp`, `runtime/cpu/thread_budget.*`, `guest_thread.cpp`, `ab_arm.h` (new), `tools/ab_blocks.py` (new), `tools/thread_cpu.py` (new, Windows) |
| **Control** | `CW_PM4_EXTENT_DIRECT=0`, `CW_PM4_SKIP_SAME_CONST=0`, `CW_VBLANK_REWALK=0`, `CW_VK_PALETTE_BOUND_CHECK=0`. All are on by default. A value set by hand is logged as `[ab] NAME=value` |
| **Instruments** | `CW_AB=CW_FOO,CW_BAR,NULL:50` alternates switches inside one run, read with `tools/ab_blocks.py`. `CW_VK_VERIFY_STALE=1` counts vertex copies drawn out of date |

**Never take `2f8b454` without `ff65134`.** A skinned draw copies its bones up to the end of the last run
the title wrote. When a dropped run was longer than the saved copy, the draw reused the short copy and
polygons stretched across the screen. Case Zero shipped that for a day.

**What differs from Case Zero:** nothing in the logic. `win_sample_thread.py` was not here, so its part of
`f9cf90b` was left out (it came with §43). This title never names its threads, so on Windows only the runtime's own carry names.

**Not taken from #33:** `a392a44` (profile-guided builds, no gain in Case Zero) and `4f9454e` (plain guest
accesses on Windows, a story of its own).

**Guest addresses:** none.

**Measured in the game, 2026-12-27, M4 Pro, 30 fps cap, MSAA off, in the tutorial's zombie fight:**
- **Bones:** the reused copy was too short for 3,079 and 5,661 draws in two runs, and for none with
  `CW_PM4_SKIP_SAME_CONST=0`. With the check on, `CW_VK_VERIFY_CONST_MEMO=1` reported no stale draw. With it
  off, it did.
- **Picture:** three pauses, `CW_PM4_SKIP_SAME_CONST` alternating. The two ways differ in 0 to 5 of 921,600
  pixels past a 1-level brightness drift. With the bone check off, one of the three pauses had 15,660
  different pixels, so the comparison can fail.
- **Stale vertex copies:** 6 in 2.1 million reuses, one frame each.
- **Stores queued to the draw thread:** about 2,400 to 3,500 a frame before, 23 after.
- **Time:** nothing to report. At the cap every change is within the noise of the `NULL` switch, with 4 to 9
  usable blocks each. The walk itself is 0.6 to 1.0 ms of a 33.3 ms frame.

One run with `CW_PM4_SKIP_SAME_CONST=0` had long interrupt waits (up to 11.9 ms a frame) from its middle
on. They did not come back when that run was repeated once. The cause is not known.

**Frame pacing:** no difference found, but the check turned up a defect that was there before. See the
correction at the end of this entry.

**Owed:** an uncapped run on macOS, a Windows build and its numbers, Linux.

**Correction to §31 and §38: at 30 fps the frames are not always even.** Both entries give 99.7% or more
of frames held for exactly four refreshes, from one or two runs. That depended on where the run started.
Ten short runs on the title screen, fullscreen, in front, at 120 Hz, alternating the build before this
entry and this one:

| build | even runs (98 to 100%) | uneven runs (about 50 to 85%) |
|---|---|---|
| before §39 | 2 of 5 | 3 of 5 |
| §39 | 4 of 5 | 1 of 5 |

The uneven runs hold frames for 3 and 5 refreshes. In all of them the present call comes about 4.4 to
7.2 ms before a refresh. That point drifts by about 0.1 ms every five seconds, so a run can also start
even and turn uneven. The position is not the whole cause: one earlier run was even at 4.3 to 4.5 ms.
Five runs a side are too few to say that either build is better. **Fixed in §40.**

## §40: Frames stay even at 30 fps wherever the run starts (found here), 2026-12-27

| | |
|---|---|
| **From** | Not an import. Case Zero's `present_pacing.cpp` has the same rule at `5afe659`. It was not tested there |
| **Change** | A frame is late when it is shown later than this display's frames usually are, not later than a fixed limit. A margin that was needed is given up more slowly |
| **Files** | `runtime/gpu/present_pacing.cpp`, `present_pacing.h`, `vk_renderer.cpp`, `tools/present_pacing_test.cpp` |
| **Control** | `CW_VK_PACE_USUAL_DELAY=0`. Both sides are logged at the start |

**Cause.** On this Mac every frame is shown one refresh after its target. The fixed limit is three quarters
of a refresh, so every frame counted as late. Eight late frames in a row mean a display that ignores its
targets, and then the learned margin is set to 0. So the pacer never learned that a frame needs more lead,
and could not tell a frame that slipped a second refresh from one that did not.

**How much lead a frame needs here**, from about 15,600 frames in the traces of §38 and §39:

| target after the present call | slipped a second refresh |
|---|---|
| 11.5 to 14 ms | 69 to 80% |
| 14.5 ms | 19% |
| 15 ms or more | 0.1% or less |

The lead a run starts with depends on its phase, which is why some runs were even and others not.

**Checked:** a new test case models this display. With the fixed limit the worst start is 38.7% uneven, with
the change 0.1%, for 1.2 ms more delay on average. The other pacing cases still pass.

**Measured in the game, M4 Pro, title, fullscreen, in front, 120 Hz, 30 fps cap,** 36 s runs, scored after 12 s:

| | frames held for exactly four refreshes |
|---|---|
| change on, 7 runs | 99.2, 99.6 and five times 100% |
| `CW_VK_PACE_USUAL_DELAY=0`, 3 runs | 51.4, 60.0 and 100% |

A run that starts too close shows each frame one refresh (8.3 ms) later from then on. It corrected itself
within about 7 s of the first scheduled frame.

**Owed:** play, other caps and refresh rates, Windows and Linux, and the same check in Case Zero.

## §41: Content hashes use AES instructions on arm64 (Case Zero #47: `68a400a`), 2026-12-27

| | |
|---|---|
| **Change** | The hash that notices a changed texture or buffer uses AES instructions for blocks of 128 bytes and up. Every byte is still read |
| **Why** | Case Zero measured 23% less guard thread time and 4 to 5% less CPU energy a frame on an iPad Air M1, and no higher frame rate |
| **Files** | `runtime/gpu/guard_fold.h` (new), `vk_renderer.cpp`, `tools/guard_fold_test.cpp` (new) |
| **Control** | `CW_VK_NO_GUARD_AES=1`. The log names the hash in use. x86 always uses the old one |

**What differs from Case Zero:** nothing in the logic. **Guest addresses:** none. Hashes are only compared
inside one process and never saved, so the two methods never meet.

**Checked:** `guard_fold_test` finds all 277,784 changes, and misses 30,208 when built broken on purpose.

**The hash alone, M4 Pro:**

| block | old | AES |
|---|---|---|
| 128 bytes | 15.3 GB/s | 10.2 GB/s |
| 512 bytes | 28.2 GB/s | 30.9 GB/s |
| 2 KB | 33.6 GB/s | 69.0 GB/s |
| 128 KB | 34.4 GB/s | 92.8 GB/s |

So blocks between 128 and about 512 bytes lose a few nanoseconds each. The limit is Case Zero's and is kept.

**In the game, 30 fps cap, two runs a side:** no difference shown. The process used 0.47 and 0.50 CPU seconds a
second with AES, 0.49 and 0.49 without. These runs ended before the zombie fight, so the heavy scene was not
compared. One longer run with AES reached it: the picture was right, and `CW_VK_VERIFY_STALE=1` counted 6 old
copies in 4.2 million reuses, one frame each. §39 counted 6 in 2.1 million with the old hash.

No run had a fault or a missing shader.

**Owed:** power use, Linux on arm64.

## §42: The launcher installs only this game, and says why it refuses (Case Zero #29), 2026-12-27

| | |
|---|---|
| **From** | #29: `e94bb42`, `1db75c5`, `5aca9b7`, `1dc76ef`, `d440bd4`, read at `5afe659`. The rest of #29 is in §22 |
| **Change** | The install reads the title ID and content type before it writes anything. It takes a file or a folder, dropped or picked in the system's file window. The copy shows progress. A game that cannot start after PLAY says so in a message box |
| **Why** | Any file starting with LIVE, CON or PIRS was copied and unpacked, so Case Zero's package went into this game's folder |
| **Files** | `runtime/host/package_install.*` and `file_picker*` (new), `first_run.cpp`, `stfs_extract.cpp`, `host_paths.*`, `window.*`, `ui_strings.*`, `settings_menu_draw.cpp`, `runtime/main.cpp`, `tools/package_install_test.cpp` (new) |
| **Control** | None. `CW_LAUNCHER_PAD_TEST=DROP:path` drops a file or a folder without a mouse |

| given | the launcher says |
|---|---|
| another game, Case Zero, or an update for this one | that package is not Dead Rising 2: Case West |
| a file that is no package, or ends inside its header | that file is not an Xbox 360 package |
| a folder without the game | the game is not in that folder |
| a file the system will not open | could not open that file, and the system's reason |
| a package cut short | install failed: the package is cut short. The launcher's copy is deleted, the player's stays |
| a disk that is full, or a folder that cannot be written | could not copy, or install failed, with the system's reason |

The first run check asks the same question of `assets/package`, and skips a copy that was stopped.

**Case Zero's values that were still here:** the first run messages named the folder `58410A8D` and 825 MB.
This game is `58410B00`. The package is 1,224,163,328 bytes and unpacks to 305 files of 1,216,219,768 bytes.
The unpack time in the message was Case Zero's and is gone.

**What differs from Case Zero:** the message for a file that will not open. The reason comes first when an
unpack fails, because the box shows 54 characters. The last bytes of each unpacked file are checked, so a
disk that fills up there is seen. Every drop is logged when it arrives. The test runs the real unpack on a
small made-up package, where Case Zero's uses a stand-in. After an error with the game installed, the first
press clears the error, as before here. The iPad part of the file window is left out.

**Free space is not checked first,** as in Case Zero. The box says 3 GB before the install starts.

**Already here:** the settings panel centred on tall screens (`e8412cc`), in §22.

**The drop that left no trace:** the launcher did listen for drops, and logged a refusal, a failure or a
success. It logged nothing when the drop arrived. Why that one left nothing is not known. If it happens
again without a `[launcher] dropped:` line, the system never delivered it.

**Guest addresses:** none.

**Checked** (Apple Silicon Mac):
- `package_install_test` passes. With the title ID check removed, 5 of its checks fail.
- `settings_menu_test` passes: every new text fits its box in every language.
- The real package was found in a folder, copied and unpacked outside the launcher. All 305 files are the
  same as the installed game's.
- `cw_runtime --smoke` passes.

**In the launcher's window** (each case in its own empty folder): Case Zero's package, a sound file, a cut
package, a file without read permission and a folder without the game are each refused with the message above.
The real package, dropped as its folder, installs, and all 305 files are the same as the installed game's. The
file window opens. PLAY with a cut package or a damaged `default.xex` shows the message box.

The drops were simulated. sdl2-compat 2.32.76, Homebrew's sdl2, crashes when a program pushes its own
`SDL_DROPFILE`, so `CW_LAUNCHER_PAD_TEST=DROP:path` uses an event of its own. A real drop does not go that way.

**Owed:** a real drag from Finder. Choosing a file in the file window. Windows and Linux builds. A disk that is
really full.

## §43: The performance panel, and more diagnostics (Case Zero #37, #38, #46, #47), 2026-12-27

| | |
|---|---|
| **From** | `2c3c1d9` (the panel), `a41788f` and `1b11e76` (its corner, layout and opacity), `3ec8b98` (the packet walk's clock), `4f0fe43` and `f8cd182` (thread counters), `f279895` (call stack), `4fabf19` (input trace), `148d257` and `f9cf90b` (Windows sampler), `b993b78` (settings file), `05865be` (counter report) |
| **Change** | F6 shows a panel: the frame graph of §30, and under it what each part of the machine costs a frame. The rest are switches and tools for measuring |
| **Files** | `runtime/host/perf_stats.*`, `device_heat*`, `pacing_graph.*`, `settings*`, `ui_strings.*`, `window.cpp`, `runtime/gpu/panel_blend*`, `vk_renderer.cpp`, `pump_split.cpp`, `runtime/cpu/thread_counters.*`, `guest_thread.*`, `crash_report.cpp`, `tools/` |
| **Control** | The panel is off by default. `CW_PACING_GRAPH=1` shows it for one run and leaves the saved setting alone |

**The panel.** GAME LOGIC is the title's main thread, GAME DRAWING its draw thread, COMMANDS the packet walk
(`cw-pump`), RENDERER `cw-draw`, then the GPU. They work at the same time, so they do not add up. The bar is
the share of the frame; a red one is what holds the frame back.

**New rows in the Game tab:** PERFORMANCE PANEL, and under it PANEL POSITION, PANEL LAYOUT and PANEL OPACITY,
which are grey while it is off. Keys: `perf_panel`, `perf_panel_corner`, `perf_panel_wide`,
`perf_panel_opacity`. A file without them loads as before. The launcher window is 68 lines taller.

| Switch or tool | What it does |
|---|---|
| `CW_THREAD_COUNTERS=<frames>` | macOS: instructions, cycles per instruction, clock and core type per thread, and the CPU's energy. Needs the two-thread pump, the default |
| `tools/thread_counters_report.py RUN_DIR` | Compares the start and end of a `crowd_bench.py` run made with it |
| `CW_SETTINGS_FILE=<file>` | Reads and writes that file instead of the player's settings |
| `CW_INPUT_TRACE=1` | Now also names keys and mouse buttons |
| Crash report, macOS | Now has the host's call stack. It starts at the caller of the function that faulted, which is on the `host pc` line |
| `tools/win_sample_thread.py` | Windows: where one thread spends its time. Needs a PDB |

**What differs from Case Zero:**

* It starts bottom left with its two parts side by side. Case Zero's top left covers this game's level and
  health display.
* A reading this machine cannot give says N/A. Case Zero says NO DATA for a thread and leaves out the others.
* This title never names its threads. The panel and the counters find Main Thread and Draw Thread through the
  bindings by identity in `guest_thread.cpp`. Other guest threads show their id in hex.
* COMMANDS needed `3ec8b98`: the walk's CPU time read -1 on macOS and Windows here.
* `tools/build_rt_shaders.sh` compiles only the gamma ramp and the panel's shader. Both come out byte for byte
  as committed.

**Left out:** everything for the iPad: its build, heat log, memory log, touch handling, its settings defaults
and the late frame default. **Already here:** the centred settings panel, the longer bone palette check, the
constant check and the 1x1 texture log line.

**Guest addresses:** none.

**Checked, M4 Pro, without starting the game:**

* Build and `cw_runtime --smoke`.
* `settings_menu_test`: 0 failed, 8,448 pictures. `perf_panel_test` reads the words back from the drawn panel in
  both layouts, two sizes and two opacities. `perf_stats_test` gives the panel a known load. `crash_stack_test`
  faults in a child process and reads the report.
* Each test failed when the code it covers was broken on purpose, 12 faults in all.
* The counters, in a small program: a loop of known length read 18.01 M instructions a frame.
* The report tool was run on made-up counter lines only.

**Cost.** Off: one setting read, about 5 ns, twice a frame. On: drawing the panel took 0.02 ms at
720 lines and 0.03 ms at 1080, on the renderer thread, measured outside the game. The panel shows its own cost.

**In the game** (M4 Pro, 30 fps cap, tutorial with its zombie fight): both layouts, solid at the top left and at 50%
at the bottom right. Every reading is a number, the text stays readable, and the panel's own cost reads 0.1 ms in
the fight. `CW_THREAD_COUNTERS=300` prints its lines. `CW_SETTINGS_FILE` was used for both.

**Owed:** the F6 key and the rows by hand in play; Windows and Linux; the Windows sampler, which has not been run.

## §44: Texture memory has a limit, and a reused image gets the right levels (Case Zero #56, #58, #63), 2026-12-27

| | |
|---|---|
| **From** | `605501b` (`[mem]` line), `f148637` (limit), `693d1c8` (levels). `c312344` and `0bd4ea6` change only Case Zero's documents |
| **Change** | Past 512 MB the textures not drawn for longest are freed. A reused image is built again when the new texture has another number of mip levels. The log says every 10 s where memory goes |
| **Why** | Textures were kept until all 65,536 slots were used, which one play-through of this game did. A reused image kept the old texture's pixels in the levels the new one does not have |
| **Files** | `runtime/gpu/vk_renderer.cpp`, `runtime/gpu/image_blocks.h` (new), `runtime/host/memory_log.h` and `.cpp` (new), `runtime/kernel/heap.h` and `.cpp`, `tools/image_blocks_test.cpp` (new), `runtime/CMakeLists.txt` |
| **Guest addresses** | None |

| Control | What it does | In the log |
|---|---|---|
| `CW_VK_TEX_LIMIT_MB=N` | The limit in MB, 512 by default. `0` turns it off | `[vk] texture memory limit: N MB`, and `freed` and `rebuilt` on the `[mem]` line |
| `CW_VK_NO_LEVEL_REBUILD=1` | Keeps the old image, as before | `refreshed with FEWER` (or `MORE`) `levels than its image` counts on both sides, `image rebuilt` only without it |
| `CW_VK_TEX_FORCE_REUSE=1` | Forces the case. Levels left from the old image are magenta | The same counters |

The counters are in the statistics printed when the game ends. The `[mem]` line, always on while there is a
window (this one is an example, not a measurement):

```
[mem] 20 s, MB: process 3202, game heap 459 | gpu 3125 of 12538 | textures 921 in 63 (blocks 64, freed 0, rebuilt 0) | pipelines 1379
```

**The slot recycler was losing memory.** Texture images share 32 MB blocks, and a block could only fill up. When
the slots ran out, the recycler (`CW_VK_NO_TEX_LRU=1` turns it off) destroyed one image for each new one, but its
place in the block was never used again. Comments in the code still said that texture images are never destroyed.
Now the limit, the recycler and the level rebuild all give an image up the same way:

* The image waits until every frame that could use it has finished. Then it is destroyed and its place is free.
* It leaves its owner when it starts to wait, so its place is given back once. A place that is not in use is
  refused, and the log says so.
* A slot that this frame's draws may name waits the same way. The limit only takes textures not drawn for 120
  frames, and the recycler only those no frame in flight can use.
* An empty block goes back to the driver. One of each kind is kept.

Freed slots are used before new ones, which leaves new ones for captured scenes. The recycler still runs if all
slots are used.

**What differs from Case Zero:**

* The free lists are in their own file, with a test, and refuse a wrong or second return. Case Zero trusts the caller.
* **Fixed here, open in Case Zero at `90dcf92`:** a texture that failed after it was decoded on a worker kept its
  slot for the rest of the run. One too big for the staging buffer kept its image too. No run is known to have
  reached this.
* The `[mem]` line is in `host/memory_log.cpp`. Case Zero has it in `host/perf_stats.cpp`.
* `CZ_VK_TEX_WATCH` and `tools/tex_watch_key.py`, which follow one texture by its content, are not taken.

**Measured by Case Zero, not here:** 88 minutes of play held 54,283 textures in 2,080 MB without the limit. The
512 MB figure was chosen from that. With the magenta test, 17,516 magenta pixels without the rebuild and none with it.

**Checked:** builds on macOS, `--smoke`, `settings_menu_test`, `present_pacing_test` and `refresh_caps_test` pass.
`image_blocks_test` makes 1.2 million checks (overlap, second return, alignment, merging, empty blocks) and passes.
Five faults put in on purpose, one at a time, each made it fail.

**In the game** (M4 Pro, 30 fps cap, MSAA off, tutorial with its zombie fight, one run an arm, 0 faults and 0
missing shaders in all of them):

| Run | Result |
|---|---|
| Limit 32 MB | 1,194 textures freed, 234 built again. Textures held 56 MB after 150 s |
| `CW_VK_TEX_LIMIT_MB=0` | None freed, 148 MB |
| Forced reuse | 289 images rebuilt, no magenta in 26 captures |
| Forced reuse, `CW_VK_NO_LEVEL_REBUILD=1` | None rebuilt, magenta in 5 of 26 captures, 52 to 170 pixels |
| `CW_VK_MAX_TEXTURES=256` | 907 slots recycled, blocks stay at 64 MB |
| Defaults | None freed: this run holds 149 MB, under the limit |

No memory was refused in any run. The validation layer, with synchronization checks, gives the same three messages
with the limit on and off, and the small table adds none.

**Owed:** an hour of play at the default limit, held items in play, frame times, Windows and Linux.

## §45: PlayStation pads vibrate over Bluetooth (Case Zero #69: `affee9f`), 2026-12-27

| | |
|---|---|
| **Change** | SDL is told to use the full mode of DualShock 4 and DualSense pads on Bluetooth, before any pad is opened, in the launcher and in the game |
| **Why** | SDL 2 leaves them in a mode without motors, and every request to vibrate fails with `That operation is not supported` |
| **Files** | `runtime/host/window.cpp` |
| **Control** | `SDL_JOYSTICK_HIDAPI_PS4_RUMBLE=0`, SDL's own variable, which outranks the game. Switch the pad off and on first |
| **Guest addresses** | None |

**Side effect:** the pad stays in the full mode after the game closes, until it is switched off. An older game that
reads it through DirectInput on Windows may see wrong buttons until then.

**What differs from Case Zero:** this game keeps every connected pad open (§25), so the side effect reaches every
PlayStation pad on Bluetooth, not only the one in use. That is also what lets a waiting pad vibrate once a press
makes it the one in use. Read in SDL's source:

| SDL | When a pad changes mode | Without the hint |
|---|---|---|
| 2.32.10, in the releases | DualShock 4: when it is opened. DualSense: when SDL finds it, opened or not | No vibration on Bluetooth |
| sdl2-compat 2.32.76 on SDL 3.4.22, in a Homebrew build | When it is opened | Already in the full mode, so the hint changes nothing |

So a Homebrew build cannot show the fault by leaving the hint out, only with the control. The PS4 hint covers the
DualSense too, unless `SDL_JOYSTICK_HIDAPI_PS5_RUMBLE` is set. On USB nothing changes.

**Checked:** builds on macOS and `--smoke` passes. A small program that opens no pad shows the hint set to 1, and
left at 0 when the environment says 0 (sdl2-compat 2.32.76).

**Owed:** no pad has been tried here. A DualSense and a DualShock 4 on Bluetooth, two of them at once with a switch
between them, a release build (SDL 2.32.10) on each system. Case Zero tested one DualSense on Windows.

## §46: Four register groups live in local variables (Case Zero #3: `7c6e07f`, `4720508`), 2026-12-27

| | |
|---|---|
| **Change** | The condition register, the count register, the carry flags and the reservation are C++ locals in each translated function. Before, every write went to memory that nothing read again |
| **Why** | The compiler can drop a local that nothing reads. It cannot drop a store to the shared context |
| **Files** | `config/CaseWest.toml`, `runtime/cpu/local_register_tripwires.cpp` (new), `runtime/cpu/crash_report.cpp`, `debug_tunables_cw.cpp`, `runtime/kernel/imports.cpp` |
| **Control** | `cr_as_local`, `ctr_as_local`, `xer_as_local` and `reserved_as_local` in the config, then rebuild `ppc/`. `tools/gen_ppc_options_off.sh` makes a tree with every option off |
| **Still off** | `non_argument_as_local` and `non_volatile_as_local`, which have real hazards, and `skip_lr`. See `docs/register-hazards.md` |

**Rebuild `ppc/` for this.** Uses of the shared context in it: `cr` 319,162 to 0, `ctr` 78,403 to 0, `xer` 170,654
to 0, `reserved` 850 to 0. The program is 7% smaller.

**Host code that read these registers:** the crash report and the debug menu printed the count register and now say
that it is not visible. The stubs for exports the runtime makes itself were told apart by that register, so each now has its own
(`4720508`).

**Tripwires.** 7 functions read a register that another function set. Nothing in the image reaches them. Each now
reports in the log if it ever runs. `tools/find_local_register_hazards.py` fails if one has no tripwire, shown by
taking one out.

**Checked:** the hazard check is clean, with 34 places in those 7 functions and none elsewhere. No dropped branch and
no switch left out. `--smoke` and the unit tests pass. Four runs through the tutorial's zombie fight: 0 faults, 0
missing shaders, no tripwire, and the same picture as before.

**Measured** (M4 Pro on battery in Low Power Mode, 30 fps cap, two runs a build in the order new, old, old, new). CPU time a frame:

| Scene | Thread | Before | After |
|---|---|---|---|
| Zombie fight, about 2,400 draws | game logic | 4.67 and 4.58 ms | 4.00 and 3.85 ms (-15%) |
| | game drawing | 5.76 and 5.72 ms | 4.84 and 4.70 ms (-17%) |
| Before the fight, about 475 draws | game logic | 1.68 and 1.68 ms | 1.38 and 1.41 ms (-17%) |
| | game drawing | 2.53 and 2.52 ms | 2.35 and 2.36 ms (-7%) |

The packet walk and the GPU do not change, as expected. Nothing was measured without the cap or outside Low
Power Mode.

**Owed:** a full play session with movies without a tripwire, frame rate without the cap, Windows and Linux.

## §47: One barrier pair for a batch of texture uploads (Case Zero #59: `ade64d4`, `2ba0521`), 2026-12-27

| | |
|---|---|
| **From** | `ade64d4` (barriers), `2ba0521` (buffers freed on a worker) |
| **Change** | A batch of new textures gets one barrier before all its copies and one after. The memory used to decode 16 or more textures is freed by a worker |
| **Why** | MoltenVK ends its copy encoder at every barrier, so each texture had an encoder of its own. This matters in a frame where many textures are new, such as the first one after a loading screen |
| **Files** | `runtime/gpu/vk_renderer.cpp` |
| **Guest addresses** | None |

| Control | What it brings back | In the log |
|---|---|---|
| `CW_VK_TEX_BARRIER_EACH=1` | A barrier pair for each texture | `[vk] texture upload barriers:` at the start, on both sides |
| `CW_VK_TEX_FREE_INLINE=1` | The draw thread frees the memory before the submit | `[texasync] N textures in one frame, buffers freed ...: N ms`, for 100 textures or more |

**What differs from Case Zero:**

* **The workers really do the freeing.** After it hands the memory over, the draw thread waits for the last staging
  copies, and helps with whatever is in the queue. In Case Zero that includes the memory it just handed over. Here it
  leaves that to the workers. In a test of the queue alone, Case Zero's rule gave about two thirds of the buffers back
  to the draw thread.
* The transfer queue stays off by default here (§33). Its batches are recorded by the same code.

**Measured by Case Zero, not here** (M4 Pro, 30 fps, 720p): the first frame of the world was on screen for 67 ms with
a pair for each texture and 50 ms with one pair. Freeing on a worker changed nothing on screen.

**Checked:** builds on macOS, `--smoke` passes. Two throwaway tests on code taken from the file: 2,000 random
batches keep the layout, the copy order and one entry for each image in a barrier call, and 700 textures make 2
barrier calls instead of 1,400. That test fails when a repeated texture does not start a new group. The worker queue
ran 11,680 jobs under the thread, address and undefined behaviour sanitizers with no wrong byte.

**In the game** (M4 Pro, 30 fps cap, two runs a side, from the start into the first area): the log shows both sides.
The largest burst, about 300 textures, is on screen for one frame of 33 ms on both sides, so no gain shows here at 30
fps. Freeing its memory takes 0.01 ms with a worker and 0.1 ms without. The validation layer with synchronization
checks gives the same three messages as before.

**Without worker threads** (`CW_VK_NO_PARALLEL_GUARD=1`, or a CPU with no core to spare) the draw thread frees the
memory itself. Otherwise nobody would.

**Owed:** the same without the frame cap, Windows and Linux.

## §48: The game's sound stays out of a DualSense on Windows (Case Zero #53: `e66cdbc`), 2026-12-27

**Not built and not run on Windows.** The Windows calls are Case Zero's and were tested there.

| | |
|---|---|
| **Change** | While the default output is a PlayStation pad, the game plays through another output of the computer. Any other default is followed as before. The Windows setting is not changed |
| **Why** | A DualSense on a USB cable is also a sound card. Windows can make it the default output, and then the game is silent |
| **Files** | `runtime/audio/audio_route_win.cpp`, `audio_route_win.h` and `audio_route_pick.h` (new), `audio_out.cpp`, `runtime/CMakeLists.txt`, `tools/audio_route_test.cpp` (new) |
| **Guest addresses** | None |
| **Control** | `CW_PAD_SPEAKER=1`: the pad gets the sound, which also serves headphones plugged into it |

The output is checked once a second, so a pad connected during play is noticed. The log says
`[audio] the default output is a controller; using '...'`.

**What differs from Case Zero:** the choice of an output is in a file of its own without Windows calls, so it can be
tested anywhere. The iPad code is not taken. On other systems only the text of the `[audio] output open` line changes.

**Measured by Case Zero, not here:** with the pad as the default output, sound reached only the pad with the control
and only the speakers without it. The pad was connected before the start.

**Checked, on a Mac:** `audio_route_test` passes, and fails with either of two faults put in on purpose. The code that
changes the output during play ran with SDL's silent driver and invented answers from Windows: it moved to the other
output, kept it when SDL did not know a name, and went back to the default. The game builds and passes `--smoke`.

**Owed:** a Windows build, then a DualSense on USB, connected before the start and during play, on both sides.

## §49: A question to the audio thread is answered at once (Case Zero #57: `2427551`, `e67f697`), 2026-12-27

| | |
|---|---|
| **From** | `2427551`, `e67f697` (only the two right sleeps are touched), `c02ead3` (on by default). The rest of that pull request is not taken |
| **Change** | When a thread waits for an answer from the audio thread, the audio thread's sleep is interrupted. It reads its messages, then sleeps until its next tick as before |
| **Why** | The audio thread reads its messages once every 10 ms tick, so each question could cost the main thread a whole tick. Questions in a row cost one each |
| **Files** | `runtime/cpu/audio_ask.cpp` (new), `runtime/CMakeLists.txt`, `tools/audio_ask_test.cpp` (new) |
| **Control** | `CW_AUDIO_ASK_FAST=0`. The log names the side in use |
| **To compare** | `CW_AUDIO_ASK_TRACE=1`, on both sides: `[audioask] 10 s: N questions, N ms in all, longest N ms, N of 3 ms or more` |

**Guest addresses**, all found in this image. Four functions have the same instructions as Case Zero's over their
whole length, apart from addresses, and each is the only match in the image:

| Function | Here | Case Zero | Evidence |
|---|---|---|---|
| Audio thread loop | `sub_827EEDE0` | `sub_82761740` | 92 of 92 instructions, one match. `sub_827EF720` creates a thread at this address with the name "Audio Thread". 160 byte frame in both |
| One turn of the wait | `sub_8279BC68` | `sub_82710568` | 34 of 34, one match. One caller, the wait below. 96 byte frame, ends in a 1 ms sleep |
| Sleep | `sub_827773D0` | `sub_82787908` | 5 of 5, one match. Called for the tick in the loop and for the 1 ms in the turn, once in each. It has no frame, which is how the two are told apart |
| Read the messages | `sub_827DE9B0` | `sub_82753B68` | **Not the same code:** 104 instructions here, 102 there. Found from the loop, which calls both at the same two places and nothing else in the image calls it. The two extra instructions pass a message number by its address. It takes only the audio system, as there |
| Ask and wait | `sub_827DEB50` | `sub_82753D00` | 110 of 110, one match. Same structure offsets. Only timed here |

The object that owns the thread is one field larger here from +0x88 on. The hooks read no field of it.

**What differs from Case Zero:** the time spent in the two sleeps still counts as sleep in the `[fps]` line, and the
trace line is new. Case Zero measured with its hitch recorder, which is not here.

**Measured by Case Zero, not here:** 13 questions in a row took about 130 ms in one frame, and 155 to 167 ms of
waiting in the frame that quits to the main menu became 0.8 ms. That last frame got little shorter, because the time
came back as waiting for the renderer (`docs/renderer-idle-wait.md`).

**Checked:** `--smoke` passes, and each hook is in the program once. `audio_ask_test` runs the hooks against a model of
the title's loop: 100 questions in a row take about 1 ms, and about 1,270 ms with the control. The ticks keep their
distance and no message is read during an update. It passes under the thread sanitizer, and fails with each of three
faults put in on purpose.

**In the game** (M4 Pro, 30 fps cap, `CW_AUDIO_ASK_TRACE=1`, the highest and the sum of the 10 s lines):

| Route | Control | On |
|---|---|---|
| Start to the first area, two runs a side | 5 waits of 3 ms or more a run, longest 9.3 and 9.8 ms | None, longest 0.3 ms |
| Quit from a level to the main menu, one run a side | 31 waits of 3 ms or more, 307 ms in all in the 10 s around it, longest 12.6 ms | None, 1.8 ms in all |

**Owed:** a play session with sound, Windows and Linux.

## §50: The log names the heap that runs out (Case Zero: `5e6fa84`, `34ff589`), 2026-12-27

| | |
|---|---|
| **From** | `5e6fa84`, `34ff589` |
| **Change** | A failed allocation logs the heap's number and name, the bytes asked, and the free and largest free bytes, at most six lines for each heap. No heap size changes |
| **Why** | When a heap is full the title's allocator reads the block it did not get, at guest 0x1C, and the game crashes. The crash report cannot say which heap it was |
| **Files** | `runtime/cpu/heap_watch.cpp` (new), `runtime/CMakeLists.txt`, `tools/heap_watch_test.cpp` (new) |
| **To measure** | `CW_HEAP_WATCH=1`: each heap once with its size, then each new low of its largest free block of 1% of the heap or more, at most once a second. It walks the free lists under the title's lock, so take no frame times from such a run |

The lines:

```
[gameheap] out of memory: heap N "name" (size S): asked A bytes, free F, largest free L
[heapwatch] T s heap N "name": size S, free F, largest free L (first)
```

**Guest addresses**, all found in this image. Case Zero's allocator family has no match here by instruction shape, so
each was read from the code:

| What | Here | Evidence |
|---|---|---|
| Allocator | `sub_82791878` | Size in r3, flags in r4, heap in r5. Takes the heap lock, calls one of the two block finders with the heap number, and reads the block's address at +0x1C of what it got, also when it got nothing |
| Block finders | `sub_82790438`, `sub_82790560` | Only the allocator calls them. When no free block fits they release the lock, call the report below and return 0 |
| Report of a full heap | `sub_8278ED00` | Size in r3, heap in r4. Only the two finders call it, once each. Prints `out of memory! heap: = %d "%s", size requested = %d, total_free = %d, largest_free = %d`, unless the byte at `0x82A02F0C` is set. That byte is 1 in the image, so the title says nothing |
| Total free bytes | `sub_82788FE0` | The report passes its answer as `total_free` |
| Largest free block | `sub_82788F28` | The report passes its answer as `largest_free`, with 16 as the alignment |
| Heap lock | `0x82AA1B90` | Both queries take it with `sub_8285B3E0` and release it with `sub_827772E8`, which are the system's critical section calls. A thread may take it again |
| Sizes, names | `0x82A88180`, `0x82A055A0` | `sub_82790278` makes a heap and stores its r4 (size) and r5 (name) there by heap number. Its callers pass "Streaming world heap", "SW Texture heap" and "Zombie heap" in r5. `sub_82782E20` removes a heap and sets its size to 0 |

**What differs from Case Zero:** there the line comes from the title's assert in the allocator. The allocator here has
no such assert, so the hook is on the title's own report. The numbers of one line are read under one hold of the lock.
A heap that is removed and made again with another size or name starts again in the watch.

**Limits:** the bytes asked are rounded up to 16 by the allocator. Free blocks inside a heap's pools of
small blocks do not count as free. A name made at run time shows as `?`. The last 1% of a heap can be used without a
`[heapwatch]` line.

**Checked:** `--smoke` passes. `heap_watch_test` runs the hooks against invented heaps, with and without the watch, and
fails with each of six faults put in on purpose. A throwaway program ran them on the title's own allocator, heap maker
and queries with the real image in memory: of a 4 MB heap with 1,193,776 bytes free, 3,000,000 bytes failed with the
right line, 1,193,777 failed, and exactly 1,193,776 were given.

**In the game** (30 fps cap, one run a level, about three minutes each, no failed allocation). The lowest that the
largest free block got, with the heap sizes from before §53:

| Heap | Size | First area | Crowd | Case 2-1 |
|---|---|---|---|---|
| Streaming world | 25.4 MB | 0.88 MB | 0.88 MB | 7.05 MB |
| SW Texture | 179.6 MB | 8.80 MB | 19.96 MB | 67.54 MB |
| Zombie, with 16 MB for mods | 44.8 MB | 21.13 MB | 21.38 MB | 25.22 MB |

Several heaps are full from the start by design, such as the clothing heaps.

**Owed:** a long session through every area with the watch on.

## §51: The Mac app uses only its own graphics driver (Case Zero #5, #30: `0e3eb6a`, `c718e08`, `1a3920a`), 2026-12-27

| | |
|---|---|
| **From** | `0e3eb6a` (the app's own driver), `c718e08` (the pick by driver id), `1a3920a` (the message) |
| **Change** | The app gives the Vulkan loader its own MoltenVK and nothing else. Where several drivers are listed, the renderer takes MoltenVK whatever the order. When graphics fail, the message has advice for a Mac |
| **Files** | `runtime/main.cpp`, `runtime/gpu/vk_bringup.h` (new), `runtime/gpu/vk_renderer.cpp`, `runtime/host/window.cpp`, `tools/vk_bringup_test.cpp` (new) |
| **Control** | `VK_DRIVER_FILES` or `VK_ICD_FILENAMES` in the environment wins over the app's own. A build outside an app has no manifest and uses what the loader finds, which is Homebrew's |

**None of this was here before.** Finder starts an app without `XDG_DATA_DIRS`, and the loader then also reads
Homebrew's folders. With Mesa installed, KosmicKrisp is listed first. It does not have
`VK_KHR_portability_subset`, which the renderer enables on every Mac.

**What differs from Case Zero:** the pick is one function, used by the renderer and by `--diag`. `--diag` also sets
the app's own driver first, so it reports what a run would use.

**Found here: no start without the validation layer.** With `CW_VK_SYNC_VALIDATION=1` and no layer installed, the
first request failed with `VK_ERROR_LAYER_NOT_PRESENT`. The second left the layer out but still asked for
`VK_EXT_validation_features`, which only the layer provides, so it failed with `VK_ERROR_EXTENSION_NOT_PRESENT` and
the game stopped at an error box. The old code dropped `VK_EXT_debug_utils` only when it was last in the list, and with
synchronization checks it was not. Each try now builds its list from the start, and the log says what is on. With
`CW_VK_VALIDATION=1` alone the old retry was accepted by the loader. That run could still end in the same error code
from `vkCreateDevice`, when KosmicKrisp was the first device. Case Zero has the same code.

Homebrew's layer needs two variables on a Mac: `VK_LAYER_PATH=/opt/homebrew/share/vulkan/explicit_layer.d` and
`DYLD_FALLBACK_LIBRARY_PATH=/opt/homebrew/lib`. Without the second its manifest is found and its library is not, which
the loader reports as a missing layer.

**Checked** on an M4 Pro with Homebrew's MoltenVK 1.4.2 and Mesa 26.3.2, with `--diag` and `XDG_DATA_DIRS` unset:

| | devices listed | libraries loaded from Homebrew |
|---|---|---|
| the app | 1, its own MoltenVK | 0 |
| control: the app without its manifest | 3, MoltenVK last and picked | 15, among them Homebrew's MoltenVK and Mesa |
| a developer build | 3, MoltenVK last and picked | not counted |

`vk_bringup_test` passes. It shows that the real loader refuses the old request (-7) and accepts the new one.

**In the game** (the packaged app, 30 fps cap): it reaches the title screen at a steady 30 fps on its own MoltenVK, with
no library from Homebrew. With `CW_VK_SYNC_VALIDATION=1` and no layer, it says so and starts. With no driver, the
error box shows the advice for a Mac. A developer build loads 32 libraries from Homebrew in the same check.

**Owed:** a start of the app from Finder. Windows and Linux are not built.

## §52: The Mac release build, and one version number (Case Zero `42f46e6`, `af915de`, `e96b512`, `d3bbd98`), 2026-12-27

| | |
|---|---|
| **From** | `42f46e6` (the version and the bug report's text), `af915de` (names and the release check), `e96b512` (macOS 15), `d3bbd98` (Xenia's licence), in their state at `90dcf92` |
| **Change** | `VERSION` holds the release number, `1.5.0-alpha.1`, and the launcher, the log, `--diag`, the bug report and the Mac packager read it. One script builds everything in the app for macOS 15 and packages it as `CaseWestRecompForward-macos-arm64.zip` |
| **Files** | `VERSION`, `runtime/project_version.cmake`, `runtime/host/project_version.*`, `tools/project_version.sh` and its test, `tools/release_build_macos.sh`, `tools/release_package_macos.sh`, `tools/release_check.sh`, `tools/release/README.md`, `tools/licenses/` |
| **Control** | `CW_MACOS_MIN` sets the oldest macOS. `-DCW_GAME_VERSION` still sets the build string |

**What differs from Case Zero:**

- A version may end in `-alpha.N`, `-beta.N` or `-rc.N`. Apple's two version keys get 1.5.0. There is no Windows version
  resource here or in Case Zero, so nothing else needs numbers only.
- The launcher leaves out the word FORWARD when the number needs the room. `settings_menu_test` found that the two did
  not fit.
- The Vulkan sources are tarballs with a checksum, not clones of a tag.
- The app also carries the licences of MoltenVK, the Vulkan loader and miniz, and the packager stops when one is missing.
- Left out: RecompLauncher, the changelog in the package, publishing, and everything for iPad and MetalFX.

**Already here:** `tools/build_sdl2.sh` is the same as Case Zero's. It is for Linux. The Mac script builds SDL2 itself.

**Not changed:** the executable `cw_runtime`, the save and settings folders, and the names of the Windows and Linux
packages.

**Nothing in the app names the builder's folders.** The compiler, ffmpeg and the Vulkan loader each wrote the build
folder into their output, account name included, and the loader would also have looked for settings there. The build
script removes them. The packager refuses an app that has any, shown with the build from before.

**Checked:** `project_version_test.sh` gives the build's reader and the scripts' reader the same 15 good and bad versions.
The sources of the Vulkan loader were compared with Khronos's tag, commit included. SDL2, ffmpeg, the loader and the
runtime are built for macOS 15.0; the prebuilt DXC says 15.0 and MoltenVK 12.0. The packager refused Homebrew's loader,
which is built for 27.0. The package has no library path outside the app and the system, a valid ad-hoc signature,
passes `--smoke`, runs, and is 26 MB. It holds no game files. As before, it has the translated program, `prewarm.keys`
and `vs_recipes.bin`.

**Owed:** a start on a Mac with macOS 15, a first install from the package, `CHANGELOG.md` and the release notes that
`release_check.sh` asks for, and the Forward names in the Windows and Linux packages.

## §53: More memory for the streaming world (Case Zero #61: `0060d25`, `1773544`), 2026-12-27

| | |
|---|---|
| **Change** | The Streaming world heap gets 8 MB from the texture heap. The 16 MB that the texture heap gave to zombie mods go back to it |
| **Why** | The game crashes when the Streaming world heap is full. It had 0.88 MB free in two of three levels (§50), less than the 1.3 MB Case Zero found |
| **Files** | `runtime/cpu/stream_heap.cpp` and `.h` (new), `runtime/cpu/zombie_heap.cpp` |
| **Controls** | `CW_STREAM_HEAP_GROWTH_MB=0` keeps the title's size. `CW_ZOMBIE_HEAP_GROWTH_MB=16` brings the setup from before back, whole |
| **For mods** | Mods that add zombie types need `CW_ZOMBIE_HEAP_GROWTH_MB=16` from now on. Without it they can run the Zombie heap out and crash |

**Guest address:** `sub_82484BB0` returns the size. Its one caller, `sub_8242EB90`, keeps the answer in r29 and uses it
for the block (`sub_82792530`) and for the heap in it (`sub_82790278`). `sub_82484BF8`, the texture heap's size, is
asked next, and `zombie_heap.cpp` already hooks it. `CW_NO_ZOMBIE_HEAP_GROWTH` is gone, because off is the default.

**Predicted, then measured in the first area:** 8.9 MB free in the Streaming world heap (8.88), and about 16.8 MB in the
texture heap (16.2). The Zombie heap, at the title's size, has 5.1 MB free. With `CW_ZOMBIE_HEAP_GROWTH_MB=16` all three
sizes are the old ones. No fault, no missing shader.

**Not shown:** a crash from this heap in Case West. None was seen here.

**Owed:** a long session through every area, and a mod with new zombie types on both sides.

## §54: An error while closing the game (found here), 2026-12-27

Closing the window prints a report about menu widgets. It follows addresses in the game's memory, and after some menus
one of them belonged to a widget that no longer existed. The report then read address 3 and the exit stopped with a
fault in the log. The pipeline cache is saved right after that report, so it was not saved, and the next start would
have had to build it again.

The report now skips addresses that cannot be read, and the cache is saved before it. Found with the pause menu's
"Quit game?" box open: two runs of two had the fault.

## §55: The Mac app takes the game's icon (found here), 2026-12-27

**Replaced by §75 on 2026-12-31:** the app ships with an icon of its own.

The app ships with no picture, because the game's tile is Capcom's. The Dock already showed the player's own copy of it
while the game ran. Finder kept the generic icon, and so did the launcher until its next start.

Once the game is installed, the launcher shows the tile at once and the app stores it as its Finder icon, as "Get Info"
does. An icon that is already there is left alone.

**Known:** the stored icon is an extra file in the app. The normal signature check still passes and the app starts, but
`codesign --verify --strict` refuses it. The package is checked before that, without the icon. A new version starts with
the generic icon until its first run. The tile is 64x64, so it is soft at large sizes.

## §56: Linux and Steam Deck files from one command, on a Mac too (Case Zero `76e376f`, `aa11e22`, `9230178`, `63302fa`, `b4d2ee0`, `d3bbd98`, `7915d2a`), 2026-12-27

| | |
|---|---|
| **Change** | `tools/release_build_linux.sh` builds the `.tar.zst`, the AppImage and the Steam Deck `.tar.gz` in an Ubuntu 22.04 container, with podman or Docker, and runs a check on each. A compiler cache keeps what did not change |
| **Different here** | Eight cores by default, not three. No RecompLauncher files. The check compares `fecmn.tex`, not Case Zero's options screen |
| **Trial build** | `--untagged`. It accepts a changelog section that says "Unreleased" |
| **Needs** | The game unpacked in `assets/game`, its package (`CW_GATE_PACKAGE`), microcode dumps (`CW_GATE_UCODE`), and `python3 tools/gen_kbm_icons.py --chips tools/release/kbm_chips` run once |

**Found here:**

- The branch did not compile on Linux: X11's `None` macro broke `PackageInstall::Problem::None`. Case Zero has the fix.
- The files named folders of the build machine, with the account's name: in `__FILE__` text, ffmpeg's configure line, the
  library search path and the licence list. They are gone, and the packager refuses a file that has one. Case Zero's
  scripts are the same in these places.
- The Python reference for the prompt icons draws them with a font and gives other pixels with another FreeType version.
  With `--chips` it uses the shipped art and matches the C++ generator byte for byte.

**Measured** on an M4 Pro with eight cores: 19 minutes with nothing cached, 8 minutes for the build before it, on three
cores with most of it cached. On a clean Ubuntu 22.04 each file finds its libraries, unpacks the game, translates all
1,429 shaders and reads the game's files for 45 seconds.

**Owed:** a picture, sound and controllers on real Linux and on a Steam Deck. The AppImage as shipped has not been
started: Docker on a Mac cannot, so its check runs a copy with three marker bytes cleared.

## §57: Ready for a Windows build (Case Zero `4f9454e`, `5c64c9a`, `5b66346`, `eb4ef76`, `abacae5`, `d144a28`), 2026-12-27

Nothing here has run on Windows. `docs/windows-build.md` has the steps and what to check first.

| | |
|---|---|
| **Packager** | `tools/release_package_windows.ps1` checks that every DLL a file needs is in the package, refuses any ffmpeg but the XMA-only one, takes its library folders as options and waits for a locked file. It adds the changelog and the licences of Xenia and of the libraries inside libcurl. Without RecompLauncher's file |
| **Found here** | The packager warns when the program names a folder of the build PC |
| **ffmpeg** | `tools/build_ffmpeg_lgpl.sh` also builds the Windows DLLs, under MSYS2 |
| **Guest memory** | `tools/plain_guest_access.py`, run by the build: guest accesses are `volatile` only where a loop may wait on them. On for Windows, off elsewhere. Control: `-DCW_PPC_PLAIN=OFF` |

**Guest memory, counted here:** 711,817 accesses, and 30,354 stay `volatile`. The tool's nine test loops pass.

**Run on the Mac** with the option on: the zombie fight for 123 s at 30 fps, no fault, no freeze, no missing shader.
It is not faster there. The game's main thread took 2.38 and 2.50 ms a frame (600 to 800 and 800 to 1,000 draws),
against 1.83 and 2.12 ms without it, in one run each. So it stays off on the Mac. Case Zero measured its gain on a
Windows PC; here that is owed.

**Compile check without Windows:** every host source went through clang and GCC for Windows (MinGW headers), next to
Case Zero's, which is known to build. No error is only in Case West. This says nothing about `clang-cl`, the linker, or
how the game runs. The files where both games fail (8 of 71 with clang) are checked only up to that comparison.

**Owed:** the first Windows build and everything on that page's list.

## §58: The memory line without a window, and two long checks (found here), 2026-12-28

| | |
|---|---|
| **Change** | The `[mem]` line is written every 10 seconds on SDL's dummy display too. It was only written after a swapchain present |
| **Files** | `DoSwapImpl` in `runtime/gpu/vk_renderer.cpp` |
| **To use it** | `SDL_VIDEODRIVER=dummy CW_LAUNCHER=0`. Scripted buttons and F9 pictures work there. `CW_NO_WINDOW=1` takes no buttons |

**Checks without a window,** M4 Pro, 30 fps cap, MSAA off, no sound:

| check | result |
|---|---|
| Three crowd levels, twice each, through the main menu, 595 s | 0 guest faults, 0 missing shaders. Process memory peaked at 3,505 MB on the first visits and stayed under 3,370 MB on the second |
| Load a save, save to an empty slot in a restroom, load that slot in a new process | the slot shows the new time (04:10 PM), and the game continues in the restroom |

**Not covered:** the texture store reached 344 MB, so nothing was evicted from it. Pacing on a real display and
fullscreen need a window.

"PLAY ONLINE" at the right of the screen in a debug jump is the default text of the mission list
(`IDS_BACKEND_ONLINE` in `hud_missions.txt`). It showed in levels opened by a jump. With a save loaded, the
case name was in its place.

## §59: The live tuning panel on Dear ImGui, the input delay timer and input timing (Case Zero v1.6.0), 2026-12-29

Backported Case Zero Recomp Forward v1.6.0's development live tuning panel (`CW_LIVE_PANEL=1`,
F5 / Shift+F5) and the prerequisites it needs to compile and run here. Dear ImGui 1.93.1 is
vendored under `runtime/thirdparty/imgui` as one translation unit in the `cwimgui` namespace, the
F6 performance panel is redrawn with it, and the CPU-rasterised panel and its `panel_blend` shader
are removed.

| | |
|---|---|
| **Case Zero source** | Unsaved settings values: `ace5f2c`. Input timing and quick camera: `4c0c514`, `55c7c54`, `3c6bc00`, `c283ceb`, `2adcd07`, `fee6c19`, `9562f1b`, `42dee2b`. Vendor and Dear ImGui layer: `941c2db`, `4c34566`, `4762b4f`, `3b65227`. Panel tabs and instruments: `8eafd32`, `39b1da3`, `81029c6`, `8d89532`, `d8f8edf`, `95606c2`. Performance panel on Dear ImGui: `8c3320b`, `de2b383`, `ba87328`. (This repo's commits name the same hashes.) |
| **Files** | `runtime/thirdparty/imgui`, `runtime/host/dear_imgui.*`, `runtime/gpu/imgui_layer.*`, `runtime/host/{live_panel,perf_panel,hitch_list,input_timer,frame_start}.{h,cpp}`, `runtime/cpu/{input_latency,input_timer_guest,live_values,live_zone,hitch_recorder}.cpp`, `runtime/host/{metal_hud.h,metal_hud_mac.mm}`, plus the hooks in `vk_renderer.cpp`, `window.cpp`, `imports.cpp`, `vd.cpp`, `pm4.cpp`, `pump_split.*`, `debug_tunables_cw.cpp`, `heap_watch.cpp`, `camera_fov.cpp`, `native_kbm.cpp`, `audio_ask.cpp`, `guest_thread.cpp`, `fence_wait.cpp`, `kernel/{file_imports.cpp,heap.*,vfs.h}`, `host/{memory_log.*,pacing_graph.*,perf_stats.h}`. |
| **Manual** | `docs/live-panel.md`, `docs/input-delay-timer.md`, `docs/input-latency.md`. |

### What differs here

- **Out of scope and not offered:** ultrawide cutscene/watch/tight-space fixes and the live panel's row; the macOS frames-in-flight-under-cap default change; the zombie-detail default 1.0; Windows exe icon/version; RecompLauncher; Case Zero-only speedrun block, co-op/online, iPad/MetalFX, RT shaders and game-state name.
- **Case West defaults stay as they were:** the fresh-run settings file, `perf_panel=0`, `quick_camera=0`, `metal_hud=0`, MSAA 2x and the current macOS frames-in-flight count are unchanged. A fresh run with no live panel creates no ImGui context and allocates no extra frame slots; F5 does nothing.
- **No rows Case West does not have:** the Numbers tab has frame cap, VSync, frames in flight, resolution, MSAA, zombie detail, shadows, FOV, quick camera, camera follow, shadow bias and mouse sensitivity. It omits world detail, brightness, MetalFX and ultrawide cutscenes because Case West has no such setting or the feature is out of scope here.
- **No speedrun/state label:** `speedrun_block` does not exist here. Long frames use the neutral state label `?` and are treated as playing.
- **Quick camera and Metal overlay** are new settings rows (default off) from §58's settings commit; `CW_QUICK_CAMERA` and `MTL_HUD_ENABLED` lock their rows. `MTL_HUD_ENABLED` also locks the live panel's Metal overlay box.
- **The F5/F6 drawing seam** is `gpu/imgui_layer.*` with dynamic rendering; it asks for `COLOR_ATTACHMENT` only when the live panel is enabled or F6 is shown. In a headless run (`CW_NO_WINDOW=1`) the panels are drawn on a copy of the frame before the readback instruments.

### Case West guest seams re-derived on this image

Every address below was found on Case West's `default_image.bin`; Case Zero numbers are shown only
for provenance. `tools/shape_match.py` was run against the Case Zero image as the sibling oracle,
and call-graph/disassembly evidence is recorded in the source file headers.

| seam | Case Zero | Case West | evidence |
|---|---|---|---|
| named-property binder (type 1 float, 2 whole, 4 flag) | `82375518` | `8236F648` | shape_match 1.000 unique (39 instructions); thunks `82395A88/98/A8`; parser `82395B38` with the 1/2/4 switch and type table at `0x8203D808`; `kTried` names `FOV` and `PoleLength_Base` (`0x8205E940`) exist. Hooked in `cpu/camera_fov.cpp`. |
| allocator (size r3, flags r4, heap r5; returns block in r3) | `8277E778` | `82791878` | existing `heap_watch.cpp` hook; argument/return verified by disassembly. `LiveValues_Allocated` called after each return. |
| free(block) | `82774CF8` | `82788D88` | 0x38-stride heap slot table at `0x82AA1F8C`, heap lock `0x82AA1B90`, header tags `0x5246`/`0x5355`; 62 callers. Drops named values inside the block under the same lock. |
| streamed-texture maker (size out-pointer r8; returns 0 = left out) | `827CEE78` | `8276A9F8` | caller `8276DA68` is the "Over budget!" handler (`0x820AC5B8` at `8276DBFC`), calls `82788F28`; signature confirmed by `r8` saved to `r24` and `stw r3,0(r24)`; heap chosen by `821D58A8(3)`. |
| largest-free-piece / room check | `8277C1A8` | `82788F28` | existing `heap_watch.cpp` helper; `CW_TEXTURE_REFUSE=N` forces `r3=0` only during the maker call. |
| out-of-memory assert | `8277AEE8` | `8278ED00` | existing hook; only callers `82790438`, `82790560`; every call is a failed allocation. |
| heap lock / total free | `0x82A8...` | lock `0x82AA1B90` (`8285B3E0`/`827772E8`), sizes `0x82A88180`, names `0x82A055A0`, free `82788FE0` | existing `heap_watch.cpp`. |
| input: main loop / queue drain / draw handoff / draw frame | `825D2610`, `82806E28`, `827CC770`, `827D2FC0` | `825A4ED0`, `82801760`, `82767E08`, `8276EF98` | main loop first 17 instructions exact then +17; queue drain shape_match 1.000 unique; handoff/draw same offsets (`kPendingSamples=9876`, `kPendingCount=9132`, `kUserIndex=9236`, sample 16 bytes, max 32; frame counter `+0xB50`) and whole 174-instruction draw body matches. |
| controller poll / stick camera | `82806600`, `8246F9A8` | `82800F38`, `82470DC0` | shape_match 1.000 unique poll; camera offsets `+0x50` time step, `+0x70/0x74` yaw/pitch, stays-behind global `0x82A73A38`. Camera hook already in `native_kbm.cpp`. |
| input latency timer / frame-start | — | same four guest functions | `CW_INPUT_FRESH=0` skips the poll; `CW_INPUT_WAIT=0` skips `FrameStart::Wait`; `FrameStart` reads hold time from the wait before the swap (`pm4.cpp`). |
| Profiler_Submit / load callbacks (files) / wait audio param / wait audio thread | `8276B5F8`, `82771D70`, `8270FFD0`, `82753D00` | `8277E0F0`, `827852E0`, `8279B778`, `827DEB50` | shape_match 1.000 unique (15/92/64/139 instructions). `827DEB50` is already strongly hooked in `audio_ask.cpp`; the recorder now folds its timing in there instead of a second hook. |
| load callbacks (archives) / wait for a file | `82778108`, `8276D588` | `8278C870`, `827806E8` | `8278C870` is the next direct call after `827852E0` in all five matching callers; `827806E8` shape_match 1.000 unique over 29 instructions. |
| finish streamed asset (type top nibble at +4) | `8226D4C8` | `82275DE0` | callee `82270C60` is 1.000 match of `822681E8`; only `82275DE0` calls it twice; same type dispatch 3/6/8/9/10 and caller pair `82276320`/`82278950`. |
| wait until renderer idle | `827C4DF8` | `82760970` | documented in `docs/renderer-idle-wait.md`: same event offsets `+0x9BC`/`+0x9B8` and signal/wait calls; 47 vs 45 instructions and 79 vs 74 callers. Case West has no `Vd_IdleWait` seam, so this is timed only. |
| game update half / zombie manager | `824A1EC8`, `8243F010` | `824A46A8`, `824436C8` | `renderer-idle-wait.md` caller correspondence; zombie manager shape_match 1.000 unique. |
| fenced ring wait | `82845160` | `825B5FB8` | existing `fence_wait.cpp`; device fields `+0x2A9C` issued, `+0x2A90` fence pointer. |
| live zone | `82272128` / `8226CB60` / `82271550` | `8227A9D0` / `82275410` / `82279E68` | `82275410` is same manager with `+0x134` count, `+0x138` entries stride 0x84, `+0x6C` state, `+0x68` flags; `82279E68` is 1.000 unique match of `82271550` and gives `+0x834C` zone slot, `+0x3F0` slot record, `+0x910` volume pointer, `+0x120/+0x124` count/list, `0xD0` stride and `+0x80` sphere. |
| debug switches | existing `debug_tunables_table.inc` | 41 named bytes via `CustomBoolAddress` | table names/addresses already here; live panel reads/writes the same bytes. |
| time of day | — | flag `0x82A7459E`, pinned hour `0x82A74188` | flag is the `disable_time_of_day` tunable; writer `824A714C`, readers `82498AAC`/`82587E74`. |
| mission clock / player | — | root `*(0x82A73DE0)` → `+0x2C` (`82484588`) → `+0x80` → `+0x48`; fields `+0x14/+0x18/+0x1C/+0x20`; player vtable `0x8205A900`, position `+0x1C/+0x20/+0x24` via `8247C860` | `82160168` is 1.000 unique match of CZ `82160078`; `82476EC8` 1.000 match; `824849F8` returns the three position words; `8247C860` lookup chain verified in `82591974..`. The panel validates ranges and vtable before using them. |
| Pacing graph / F6 metrics | — | existing renderer stats | F6 panel on Dear ImGui reads `PerfStats::Read()` and `PacingGraph::Recent/Last`; the old CPU rasteriser was removed. |

### Switches and control arms

`CW_LIVE_PANEL=1` enables the panel; `CW_LIVE_PANEL_KEYS=START_S:STEP,...` drives scripted keys
(500 ms apart; the first step is at `START_S` seconds after the first headless draw). `CW_INPUT_TIMER`,
`CW_INPUT_WAIT=0`, `CW_INPUT_FRESH=0`, `CW_QUICK_CAMERA`, `CW_TEXTURE_REFUSE=N`, `CW_LIVE_VALUES=S:NAME=VALUE`,
`CW_PACING_GRAPH=1`, `CW_HITCH_LOG`, `CW_HITCH_INJECT`, `CW_IDLE_INJECT`, `CW_NO_WINDOW=1` and
`MTL_HUD_ENABLED=1` keep their Case Zero meanings under `CW_*`. Without `CW_LIVE_PANEL=1`, F5 and
Shift+F5 do nothing, no ImGui context or layout file is made, and no extra frame slots are allocated.

### Checks run here (2026-12-29, M4 Pro, headless, 1280x720, 30 fps cap, MSAA 1x, no audio out)

| check | result |
|---|---|
| `cw_runtime --smoke` | `OK: every generated symbol resolved` (58,692 entries), exit 0 |
| `settings_menu_test` | PASS (0 failed), including the new unsaved-value, quick-camera and metal-overlay checks |
| `perf_panel_test`, `perf_stats_test`, `present_pacing_test`, `refresh_caps_test` | all PASS |
| live panel headless run (34 s; F5, tabs, Quick camera, Shift+F5, F5 close/escape; real assets) | 0 guest faults; `[imgui] Dear ImGui 1.93.1 ready, format 37`; `[input-timer] ON`; `[live-panel] Quick camera, side A: ... quick_camera=1`; `switched, side B: ... quick_camera=1`; `Quick camera, side B: ... quick_camera=0`; frame dumps show Settings/Memory/Scene tabs and the changed value marked "Changed here, not saved."; `cw_settings.txt` byte-identical; no preset file written; `live_panel_layout.ini` written beside the settings |
| F5 with `CW_LIVE_PANEL` unset (24 s, same keys) | 0 `[imgui]`/`[live-panel]`/`[input-timer]` lines, 0 guest faults, `cw_settings.txt` unchanged, no `live_panel_layout.ini`, 5 `[fps]` lines |
| F6 with no window (`CW_PACING_GRAPH=1` vs off) | off: no `[imgui]`; on: `[imgui] Dear ImGui 1.93.1 ready, format 37`, `[pacing] present_wait unavailable ...` then the panel drawn over every frame; frame dump shows the F6 panel with readings and icon boxes; 0 guest faults, settings unchanged |
| control arms in one panel run (`CW_INPUT_WAIT=0 CW_INPUT_FRESH=0 CW_QUICK_CAMERA=0 MTL_HUD_ENABLED=1`) | `[frame-start] CW_INPUT_WAIT=0: ...`, `[input] CW_INPUT_FRESH=0: ...`, `[input-timer] ON`, `[live-panel] on`, 0 guest faults, settings unchanged; frame dump shows Quick camera and Metal overlay rows locked/greyed |
| streamed-texture refusal (`CW_TEXTURE_REFUSE=1`) | six `[gameheap] a texture was left out: heap 0 "Primary heap" has no piece of 4096 bytes ...` lines, then the log stops counting at the cap; 0 guest faults, settings unchanged |
| synthetic press through the input timer (`CW_FAKE_PRESS_SEQ`) | `[input-timer] #1 A (synthetic, no step a) a-b N/A, b-c 108.0, c-d N/A, total N/A ms | b-c: taken 12.2, frame 0.9, draw starts 31.0, swap written 31.9, submitted 32.0 | title frame 259, 4 queued samples` |
| hitch recorder | `[longframe] ... The game's own frame: ...; wait until the renderer is idle: ...; Update: ...; wait for a file: ...` — Profiler_Submit, renderer-idle wait and file-wait hooks all engaged on the real boot |

**Unexercised here (recorded rather than claimed):** live named-value change and Values-tab
editing (no level object/registration at the title screen; the binder hook and block tracking are
in place and compile); live zone/player position and mission clock/time-of-day (no level loaded in
the headless title-screen run); real heap-shortage paths (the refusal arm exercises the counter and
`[gameheap]` path, not a real full heap); a windowed monitor/pad sitting and the full-screen visual
check (`NOT VERIFIED`; this session only has headless evidence). Case Zero's measured timings in
`docs/input-delay-timer.md` and `docs/input-latency.md` remain Case Zero's numbers, not re-measured
here.

## §60: Real display times on a Mac, and why a frame was late (Case Zero `3d3c1c5`), 2026-12-29

**The defect.** `VK_KHR_present_wait` ends with the GPU in MoltenVK. A frame that was ready in time
and shown a refresh late was therefore a perfect frame on F5, F6 and in `CW_PACING_LOG`.

| | |
|---|---|
| **From** | Case Zero `3d3c1c5` (its #85, after v1.6.0). The full record is its `docs/present-pacing.md` §10 |
| **Change** | On macOS the samples are Metal's own display times, from `VK_GOOGLE_display_timing`. MoltenVK fills in the time its callback ran when Metal gives none and does not say so, so times are believed only while they lie whole refreshes apart (`host/shown_frames.*`). Otherwise the panels use present calls and say so. Each late frame gets a cause: the game or renderer, the GPU, or the screen (ready in time, shown late) |
| **Files** | `runtime/host/{shown_frames,pacing_graph,hitch_list}.{h,cpp}`, `runtime/host/{perf_panel,live_panel}.cpp`, `runtime/gpu/vk_renderer.cpp`, `tools/shown_frames_test.cpp`, `tools/perf_panel_test.cpp` |
| **What differs** | Names, comments, `perf_panel_test` (Case Zero does not have it; it now checks the count by cause) and one rule, below. No guest address is involved |
| **Not changed** | Frame pacing. Windows and Linux keep their present_wait times and show no causes |

**Checked here** (M4 Pro): `shown_frames_test`, `perf_panel_test`, `perf_stats_test`,
`present_pacing_test`, `refresh_caps_test`, `settings_menu_test` and `--smoke` pass. With no window
F5 and F6 are drawn, and both say that there are no display times.

**A control by accident.** In a 60 s fullscreen run at a 75 cap on a 75 Hz screen another
window was in front of the game. macOS gave no real time for any of 2,259 frames: the reported ones were a
median 0.04 ms off the refreshes, where real ones were 0.0001 ms off in Case Zero. None was believed.

**Real times, in play** (4 min 50 s, windowed and then fullscreen, 75 Hz). They were believed within seconds,
dropped at the change to fullscreen and believed again after it. Of 16 `[longframe]` lines 14 have a
cause: 10 screen, 3 game, 1 GPU. The other two are the change to fullscreen. No guest fault.

**The rule that differs.** With a GPU slower than the refresh rate, the renderer waits for it and
calls late, and the imported rule then blamed the game: in a simulated 18 ms GPU, 95 of 105 late
frames. Now it is the GPU when each of the frames before took it longer than a frame lasts. Two
simpler versions were rejected: counting the late frame itself, or the sum of the earlier ones,
turned late calls in Case Zero's recordings into GPU ones. The final rule leaves all three
recordings as they were. `shown_frames_test` covers both sides. Case Zero does not have this yet.

**Open.** Six of the 10 screen lines come in runs of 9 to 18 long frames, at 2560x1080 and 1920x1080, some with the GPU at
18 to 21 ms. No `CW_VK_PACE_TRACE` was recorded, so whether the screen is the right cause there is
not known. This rule does not touch that case. Windows and Linux builds were not made.

## §61: Zombie detail starts at 1.0 (Case Zero `9782e37`), 2026-12-29

The default for ZOMBIE DETAIL is 1.0 on every platform, the original game's level. It was 2.0, and 1.0
only in the Steam Deck build (`CW_DECK_DEFAULTS`), whose special case is gone. 2.0 shows twice as many
close-model zombies and costs twice their draws. A saved value is kept, so only new setups and a reset change.

**What differs.** Only the setting, its comments and its test. Case Zero's `recomplauncher.json` and
launcher defaults do not exist here. The README said that the setting shows more detail; it now says that it can.

**Checked:** `settings_menu_test` (reset puts back 1.0) and `--smoke` pass. Two runs with no window, into a level:
with no settings file `[crowdlod]` says 1.0 and up to 30 close-model zombies; with a saved 20 it says 2.0 and up to
60. No picture or frame time was compared.

## §62: An icon and version details for the Windows exe (Case Zero `7d3cdd4`), 2026-12-29

`cw_runtime.exe` had no icon, product name or version. A Windows resource, `runtime/host/cw_runtime.rc.in`,
adds them, with the version from `VERSION`. `release_package_windows.ps1` refuses an exe whose version disagrees.

**What differs.**
- **Pre-releases.** Case Zero turns `VERSION` straight into the numeric field, which cannot hold
  `1.5.0-alpha.1`. Here that field is `1,5,0,0` with Windows' pre-release flag, and the text fields
  have the whole version. `project_version.cmake` gives the number (`CW_PROJECT_VERSION_NUMBERS`), and
  `project_version_test.sh` checks that it agrees with `project_version.sh`.
- **The icon** is the one the AppImage already has, in six sizes from 16 to 256
  (`make_icon.py --ico`). Case Zero's new art was not taken: it says CZ. `make_icon.py` stays.

**Checked on a Mac:** `project_version_test.sh`, and the CMake block run by itself for `1.5.0-alpha.1`
and `1.5.0`. `llvm-rc` compiles both, and `lld-link` puts six icon sizes and one version block in a test DLL.

**Not checked:** a Windows build and the packaging script. Prediction: Explorer shows the icon, and
Properties > Details shows `1.5.0-alpha.1`. No claim that antivirus results change.

## §63: MetalFX upscaling on macOS (Case Zero v1.6.0), 2026-12-29

| | |
|---|---|
| **From** | Case Zero at v1.6.0 (`56cb188`): `9f2ef45`, `c54b43b`, `684f1ea`, `1410da0`, `a874a26`, `ec90ee7`, `e4a5993`, `6d72600`, `d1a65b8`, `6b1037a`, `dff01ad`, `f07e7e0`, `79af6ca`, `8b331f4`, `f4d5783`. Its record is in its `docs/macos-build-setup.md`, which does not exist here |
| **Change** | A window larger than the internal resolution is filled by Apple's spatial scaler, not the bilinear blit. The frame is submitted in two parts around a Metal command buffer, in the order that a shared timeline gives. Panels are drawn after it, at the window's resolution |
| **Setting** | METALFX UPSCALING, OFF or ON, last on the Display tab; `metalfx` in `cw_settings.txt`. Off for a new setup since 2026-12-30; it was on in v1.6.1. A saved value wins, and Case Zero's removed presets (2 to 4) load as ON |
| **Files** | `runtime/gpu/metalfx_upscaler.{h,mm}` (the only code that talks to Metal), `runtime/gpu/vk_renderer.cpp`, `runtime/host/{settings,settings_menu,ui_strings,window}.cpp`, `runtime/gpu/vk_bringup.h` |
| **Controls** | `CW_VK_METALFX=0` and `=1` override the row and lock it. With `=0` nothing of it is set up, so the row is locked in the launcher and absent in the game |

No guest address is involved. While it is on, a window keeps its size when a resolution is applied. While it is
off, the window follows the resolution as before.

**What differs from Case Zero.**
- **The copy queue.** With `CW_VK_COPY_QUEUE=1` an ordinary frame waits for its texture uploads. Case Zero's split
  frame leaves that wait out; here its first part has it.
- **Fewer frames in flight.** The live panel can lower them, and a slot that is no longer used would keep its images
  until the game closes. They are now freed at that moment.
- **Validation here** replaced the instance's `pNext` and so dropped MetalFX's declaration, on validation runs only.
  `vk_bringup_test` covers it. Case Zero chains it correctly.
- **Failures that froze the game or came back on every frame.** The present waits for a value that Metal signals. A
  missing command buffer, a failed frame submit or a GPU error now leads to the blit, and a failed export, queue
  or image is not tried again on every frame.
- **Timeline semaphores** are enabled on macOS only. On Linux and Windows they would also have switched on `CW_VK_COPY_QUEUE`,
  which did nothing before because the feature was never enabled.
- The row belongs to this port's settings menu. The live panel has no row for it, as in Case Zero.

**Checked here** (M4 Pro, macOS 27.3, 75 Hz, 75 fps cap, no MSAA, in a window, 1280x720 into 2560x1440 unless it says otherwise).

| check | result |
|---|---|
| `settings_menu_test`, `vk_bringup_test`, `perf_panel_test`, `perf_stats_test`, `present_pacing_test`, `refresh_caps_test`, `shown_frames_test`, `--smoke` | pass |
| `metalfx_upscaler_test` (new): the scaler on the GPU without a game | pass; it fails when the failure path is broken on purpose |
| the row OFF, ON, OFF in the game | each OFF frees three slots of 17.6 MB, and ON builds the scaler again |
| 1600x900 applied | ON: the window stays 2560x1440 and the scaler is rebuilt. OFF: the window becomes 1600x900 |
| Vulkan validation, ON against OFF | two messages more, `vkQueuePresentKHR-pWaitSemaphores-03268` and `VkPresentInfoKHR-pImageIndices-01430`. They are expected: the layer cannot see the signal that Metal gives |
| Metal API validation, ON | no error in 933 upscaled frames |
| the encode made to fail on every frame | 902 frames presented with the blit, no hang, no message more than OFF |
| the scaler build made to fail | tried once, then the blit |
| frames in flight 3, 1, 2, 3 | two slots freed at once, and the scaler still works |
| no window | MetalFX is not set up, and the game runs |
| a level with a crowd | 6,461 frames upscaled, no missing shader, no truncated buffer, no guest fault |
| 45 s ON, then OFF | the game's memory stays level while ON and falls by about 70 MB at OFF (2,947 to 2,874 MB) |

**Speed.** At the 75 fps cap the crowd ran at 75.0 and 75.4 fps with it ON and at 74.7 with it OFF, one to two runs a side on a
busy Mac, so this shows only that the cap holds. The cost of the upscale was not measured. Case Zero measured none at
1280x720 into 2144x1208: 8.18 ms a frame against 8.62 with the blit.

The failures and the frames in flight were forced with temporary code that is not in the tree. The row's OFF, ON, OFF, the failed
scaler build and the frames in flight were run before the last fixes to the failure paths, and the rest after them.

**Limits.** The GPU time on F6 and in the pacing covers the frame up to the upscale. The upscale and the present are not
in it, so with MetalFX on it reads low, and a late frame that they cause can be blamed on the screen. The profiler's
submit time does include the wait for the next screen image, so do not compare it with MetalFX off. Case Zero has both.

**The window at a start.** A windowed game still opens at the size of its resolution, and going from fullscreen to a
window gives that size too. MetalFX then has nothing to do until the window is made larger. Case Zero does the same.

**Not checked:** `CW_VK_COPY_QUEUE=1` with it (MoltenVK offers no such queue on this Mac, so that wait has never run), a GPU
error during an upscale (the code for it has never run), the row seen in the launcher, fullscreen, MSAA, the live panel
open while it upscales, Windows and Linux builds, and a person playing.

## §64: The last register-local option: skip_lr with tracked caller identity (Case Zero #21: `3c2d3f7`), 2026-12-29

| | |
|---|---|
| **From** | Case Zero `3c2d3f7` (PR #21), XenonRecomp patch 0018 (`patches/XenonRecomp/0018-skip_lr-keep-caller-identity-for-a-configured-set-of-hoo.patch`), and its `config/caller_lr.toml`, `tools/verify_caller_lr.py`, `runtime/cpu/caller_lr.h` and `caller_lr_selftest.cpp` |
| **Change** | `skip_lr = true` with `caller_lr_file_path = "caller_lr.toml"` in `config/CaseWest.toml`. Generated code now writes `ctx.lr` only for direct calls to the four tracked targets (and their tail-branch closure) and for every `bctrl`; all other direct calls drop the store. The four targets are `sub_82792530` / `sub_82790278` (zombie-heap growth), `sub_8246D1A0` (camera FOV culling) and `0x829CADE4` (`__imp__XamGetSystemVersion`, session wrapper ranges) — the four behavioural readers documented in `docs/register-hazards.md`. No fifth was found. |
| **Diagnostics** | `runtime/cpu/caller_lr.h` (`CW_*` macros) makes every non-behavioural LR read print `n/a` instead of a stale address, and saved-LR stack walks in `crash_report.cpp`, `guest_thread.cpp` and `KeBugCheck` report that the chain is unavailable. LR prints in `imports.cpp`, `fe_probe.cpp`, `rumble_guest.cpp` and the local-register tripwires were converted. `sub_82792530`, `sub_82790278`, `sub_8246D1A0` and `XamGetSystemVersion` keep direct `ctx.lr` reads because they are the tracked behavioural set. |
| **Host calls** | `CW_RESET_CALLER_LR` clears the tracked field for host-initiated guest calls that have no guest return address: thread entry, `GuestCall` in `native_kbm.cpp`, `CallGuest` and debug-menu callbacks in `debug_tunables_cw.cpp`, the name-hash call in `pc_options_cw.cpp`, `CallMethod` in `storage_device_button.cpp`, command-processor/graphics ISRs in `gpu/vd.cpp`, the audio render-driver callback, and timer/APC routines in `kernel/imports.cpp`. |
| **Files** | `config/CaseWest.toml`, `config/caller_lr.toml`, `runtime/cpu/caller_lr.h`, `runtime/cpu/caller_lr_selftest.cpp`, `tools/verify_caller_lr.py`, `runtime/cpu/{crash_report,debug_tunables_cw,fe_probe,guest_thread,local_register_tripwires,native_kbm,pc_options_cw,rumble_guest,storage_device_button}.cpp`, `runtime/gpu/vd.cpp`, `runtime/kernel/{audio,imports}.cpp`, `runtime/main.cpp`, `runtime/CMakeLists.txt`. |

**What differs from Case Zero.** Case Zero's list has eight behavioural targets, including its co-op and
online hooks (`coop_outfit_default`, `coop_items`, `online_log`, `native_kbm` camera capture). Case West has
no co-op/online feature and `native_kbm.cpp` does not read LR here, so only the four readers above are
tracked; the self-test was rewritten for Case West's two `XamGetSystemVersion` wrapper ranges and the
`GuestCall` stale-LR clear (using the leaf guest function `sub_82833530` with a scratch stack). The zombie-heap
and camera-FOV readers are verified by their generated call sites in `tools/verify_caller_lr.py`, since they
need real guest objects; their live log gates remain in place. `tools/verify_caller_lr.py`'s address table,
behavioural sites and generated-code range were rewritten for Case West (`0x82150000..0x829DC4B8`).

**Checked here** (M4 Pro, macOS 27.x; headless where noted):

| check | result |
|---|---|
| `config/CaseWest.toml` regeneration | clean recompiler log; `caller_lr: 4 configured target(s), 779 indirect-tail seed(s), 802 function(s) tracked after tail-branch closure`; `ppc_config.h` defines `PPC_CONFIG_SKIP_LR` and `PPC_CONFIG_CALLER_LR` |
| `tools/verify_caller_lr.py` | gate OK: 1,994 direct calls with `ctx.lr`, 126,485 without; 30,468 `bctrl` with `ctx.lr`; 32,462 stores total; all five behavioural return addresses present (`0x82588994`, `0x825889AC`, `0x8246F730`, `0x82606798`, `0x82606D5C`) |
| generated-code reduction | 32,462 `ctx.lr = ...` stores remain vs 158,947 in the options-off tree — 79.6% of LR stores removed |
| negative gate control | removing the `XamGetSystemVersion` target makes `verify_caller_lr.py` fail with seven untracked direct-call stores |
| `tools/find_local_register_hazards.py --ppc build-options-off` | 58,445 functions in 229 files; CLEAN: 0 hazards |
| `tools/find_local_register_hazards.py --self-test` | 48 checks pass (42 known-answer and 6 image controls) |
| `cw_runtime --smoke` | OK: every generated symbol resolved (58,692 entries), exit 0 |
| `settings_menu_test`, `perf_panel_test`, `perf_stats_test`, `present_pacing_test`, `refresh_caps_test` | all pass |
| `CW_CALLER_LR_SELFTEST=1` headless boot | `[caller-lr-test] OK: tracked caller identity holds (XamGetSystemVersion wrappers, GuestCall stale-LR clear)`; with `CW_XLIVE_COOP=1` the positive version check also passes; 0 guest faults |
| headless boot to the renderer | renderer UP 1280x720, 1433 shaders; 0 guest faults; 0 `no translated shader` lines |
| headless synthetic DebugJump route into a level (`CW_ZOMBIE_HEAP_GROWTH_MB=16`, `CW_FOV_PARAM_TRACE=1`, `CW_RING_TRACE=1`) | 0 guest faults, 0 `no translated shader`, `truncated=0`; both zombie-heap targets fired (`[zombieheap] SW Texture heap: 205054976 -> 188277760 bytes ...`, `[zombieheap] Zombie heap: 30177280 -> 46954496 bytes ...`); the FOV target fired at its tracked site (`[fovparam] lr=8246F730 ...`, then `site 8246F730 fired 61-63 times in the last second`); 10 `[fps]` windows reached 910-986 draws med |
| `docs/register-hazards.md` | updated in place: the four-target list, header, gate and self-test are in, and `skip_lr` is on |

**Not measured / owed.** A clean-machine guest CPU and wall-time A/B (Case Zero measured a 1.50 MB binary
reduction and marked its guest saving as owed; no Case West frame-time or binary-size comparison has been
made here), a picture-parity run, a human play sitting on a display (the route above was synthetic and
headless), and Windows/Linux builds. The `skip_lr` control is
the options-off tree from `tools/gen_ppc_options_off.sh` with `skip_lr = false` and no
`caller_lr_file_path`; `CW_CALLER_LR_SELFTEST=1` is the runtime self-test switch.

## §65: Ultrawide and 16:10: cutscenes, tight spaces, the watch, and a stretch of our own (Case Zero v1.6.0), 2026-12-29

| | |
|---|---|
| **From** | Case Zero at v1.6.0 (`56cb188`): `5f954e1` and `1b1d789` (cutscenes and their switch), `01c3131` (tight spaces), `d78c834` (the watch) |
| **Change** | Wider than 16:9, a cutscene's own 16:9 frame is shown whole, in the middle, and the scene continues at the sides. The view no longer jumps when the camera is squeezed. A target that is not 16:9 keeps its projection |
| **Not from Case Zero** | The scene transform is now recognised at all: see the next section |
| **Files** | `runtime/gpu/vk_renderer.{h,cpp}`, `runtime/cpu/cinematic_state.{h,cpp}` (new), `runtime/host/live_panel.cpp` |

| switch | effect |
|---|---|
| `CW_VK_CINE_BARS=1` | cutscenes between black bars, the same as the live panel's "Ultrawide cutscenes" off |
| `CW_VK_NO_CINE_FRAMING=1` | control: cutscenes cropped at the top and bottom |
| `CW_VK_CINE_FRAMING_TRACE=1` | one `[cineframe]` line a frame: the decision, the title's state, the first world camera |
| `CW_VK_XFORM_NO_LEAN=1` | control for tight spaces |
| `CW_VK_WIDE_ALL_TARGETS=1` | control for the watch |
| `CW_VK_XFORM_NO_REVERSED=1` | control for the stretch below |

### The world was stretched on every screen that is not 16:9

`SceneXformForm` finds the world's draws by the shape of their matrix, and it was Case Zero's test. It
expects the depth row to be about 1.0 times the view row. **Case West's depth is reversed**: the raw projection
has p22 = -0.0001 and p23 = +0.1 (near 1, far 0), so that factor is about 0 and every world draw was refused. No
counter showed it, because a refused draw counts as nothing.

So at 21:9 only the UI was ever corrected. In play, §12 widened the game's camera and the renderer never narrowed
it back. In cutscenes nothing was done. Both came out stretched sideways, by 1.31 at 1680x720. This
corrects §12, whose text says that the renderer narrows the projection back: on this title it did not.

At 16:10, the Steam Deck's shape, the same defect made the world 1.11 times too tall.

The test now also takes a reversed row: a factor below 0.01 and a positive p23. At 16:9 it does not, so nothing
changes there.

### Cutscenes at 16:10

Case Zero's narrow patch cuts a tenth of the width of a camera that the game did not widen, and a cutscene's is
one. So a cutscene gets the same treatment as on ultrawide with the axes swapped: its 16:9 frame keeps its full width, and
the scene continues above and below it. This half is Case West's own. It has no bars: `CW_VK_CINE_BARS=1` and the
panel's box act on ultrawide only.

### Is a cutscene playing? Read from this image

Case Zero answers this in `speedrun_block.cpp`, which this port does not have. `cinematic_state.cpp` answers it
here. No address or offset is Case Zero's; its functions were only the shapes to search for.

| what | here | how |
|---|---|---|
| the title's state | game manager `*(0x82AF3020)`, id at `+0x24`, 11 names at `0x82A75254` | the title's accessor `sub_824AC8C8`, the only 1.000 shape match |
| the names of the states | 4 FrontEnd, 7 InGame, 8 InGameTut1, 10 GameShow | `sub_829AA3F8` fills the table; its strings were read here |
| the running cinematic | `*(0x82A73DE0)`, `+0x2C`, `+8`, then **`+0x1830`** | `sub_82491868`, the only 1.000 match. Case Zero has `+0x1570`, and the match cannot show that difference |
| exclusive or not | byte `+0x1C` of the cinematic | `sub_8247A690` picks "Exclusive Cinematic" or "Non-Exclusive Cinematic" by it |

The state is needed because the main menu's moving backdrop is an exclusive cinematic too. Seen live: state 4 with
exclusive 1 gives no framing, and state 7 with exclusive 1 does.

### What differs from Case Zero

- The reversed depth row, above.
- Cutscenes at 16:10 are framed, not cropped.
- The live panel's box asks the resolution in force, not the settings, so it also works under `CW_VK_RES`.
- Clip planes: a draw whose projection is left alone keeps its planes too. Case Zero scales them.
- Saved projections are cleared when a resolution is applied. Their key does not tell one ultrawide shape from another,
  so a change from 21:9 to 32:9 kept the old one's. Case Zero has the same key.
- The main menu's backdrop is now cropped at 21:9 and 16:10, as in Case Zero. Before, it was stretched. **No longer: §82.**

### Checked here

M4 Pro, headless, 30 fps cap, no MSAA, 1680x720 unless it says otherwise. The cutscene is Case 1-1's.

| check | result |
|---|---|
| `settings_menu_test`, `perf_panel_test`, `perf_stats_test`, `present_pacing_test`, `refresh_caps_test`, `shown_frames_test`, `--smoke` | pass. None of them covers this code |
| default | 86,991 world draws framed, picture 1680 wide |
| `CW_VK_CINE_BARS=1` | 1280 wide in the cutscene. Against a 1280x720 run: median correlation 0.987 over 73 frames |
| default, its central 16:9 against the same run | median 0.977 over 63 frames |
| `CW_VK_NO_CINE_FRAMING=1` | framing counter absent, 1680 wide, cropped |
| `CW_VK_XFORM_NO_REVERSED=1` | no world draw recognised. The whole picture squeezed to 16:9 matches at 0.983: it was stretched |
| the live panel's box, and Shift+F5 between sides | the picture goes between 1680 and 1280 in the middle of the cutscene |
| the cutscene skipped, then free play in Case 1-2 | 0 missing shaders. The central 16:9 against a 1280x720 run: median 0.988 over 126 frames (the whole picture: 0.597) |
| `CW_RING_TRACE=1` | `truncated=0` |
| `CW_VK_VERIFY_CONST_MEMO=1` and `CW_VK_VERIFY_PATCH_MEMO=1`, with the watch opened | 0 disagreements, the second over 910,679 hits |
| the watch, opened in play | 264 draws keep their projection. The clock is round and fills the face. With `CW_VK_WIDE_ALL_TARGETS=1`: 0 draws, and the clock is squeezed with a dark strip on each side |
| the base of this branch against it, same cutscene | 1280x720: median 0.997 over 45 frames, no new counter |
| 1280x800, the same cutscene | the central 16:9 against a 1280x720 run: median 0.996 over 62 frames. `CW_VK_XFORM_NO_REVERSED=1`: 0.856, and there the whole picture squeezed to 16:9 matches (0.968) |
| 1280x800, `CW_VK_NO_CINE_FRAMING=1` | framing counter absent, the sides are cut |
| 1280x800, free play | the central 16:9 against 1280x720: median 0.999 over 123 frames |
| 1280x800, the watch | 241 draws keep their projection, the clock fills the face. With the control it is flattened |
| 1280x800, both verifiers and `CW_RING_TRACE=1` | 0 disagreements over 829,677 hits, `truncated=0`, 0 missing shaders |
| the cutscene's start, its own end, and its end when skipped | the framing changes on frames that draw no world, so no frame is framed wrongly |
| a census of every recognised draw, in the cutscene, in play and with the watch open (temporary code) | the watch's 128x128 target is the only one that is not 16:9. Every world draw has a 16:9 viewport. The raw projection has one value, the UI's, and never the game camera's |
| open play at 21:9 against 16:9, one matched frame, pixel by pixel | lights, shadows and floor marks are in the same place. The darkening at the edges of the picture is spread wider |
| after the merge with §64 (`skip_lr`) | the same tests, 21:9 and 16:10 play (0.988 and 0.999), and `CW_CALLER_LR_SELFTEST=1` pass |

### Not checked

- **The squeezed camera.** No scripted route reaches it. `CW_VK_XFORM_NO_LEAN=1` runs, and nothing more was shown.
- **Other cutscenes.** The title culls to 16:9, so the sides of a shot can lack things. The cutscene state is read at the
  swap, and the title can be a frame or two ahead, so a cutscene that cuts straight to or from play could show that many
  frames framed wrongly.
- **Other menus and rooms** can hold what the census did not see: a UI panel with a viewport of its own shape on the main
  screen, or a world view drawn into a target that is not 16:9.
- **Slot machines.** Case Zero notes that their reels may have the watch's defect. Unverified there and here.
- **Effects in play at 21:9 and 16:10.** The world is corrected for the first time here. Particles, decals and lights that rebuild
  a position from depth were compared in one room only.
- **A change between two ultrawide sizes during the game,** which the cleared projections are for.
- **Bars in a window narrower than the picture, with MetalFX.** The scaler still sizes for the whole picture, so the 16:9 part
  is enlarged once more and can look softer.
- **Panels without a swapchain** (headless and the SDL fallback) are drawn before the crop, so bars cut their edges.
- **The panel's box locked by `CW_VK_CINE_BARS=1` or `CW_VK_NO_CINE_FRAMING=1`:** written, not seen.
- `[cineframe]` shows no camera at 16:9, because the reversed row is not recognised there.
- A real ultrawide screen, a Steam Deck, Windows and Linux builds, and a person playing.

## §66: Quick taps of X count again (Case Zero #88 `07ca9e7`, #89 `cbcae60`), 2026-12-29

**The defect.** Reported in play here with a Switch Pro Controller: attacks with Y (the title's X) often did
nothing. It came with §59's extra controller read, so no release has it. The title counts a hold in
controller samples, a quick release is one under 20, and that read added a sample every frame.

| | |
|---|---|
| **Change** | The fresh sample replaces the one before it unless a button changed. In a frame with nothing queued it is used for the sticks and not counted |
| **Files** | `runtime/cpu/input_latency.{h,cpp}`, `runtime/cpu/native_kbm.cpp` |
| **Switches** | `CW_INPUT_FRESH=2` is the old behaviour, `=0` the title alone. `CW_INPUT_TIMER=1` prints each press of X in ms and in samples |
| **What differs** | Names and guest addresses only |

**Addresses,** each the only 1.000 shape match: `82803E10` is `827FE7B0` (the counters), `82802E20` is
`827FD7C0` (the limit, `cmpwi r11,20`), `82804AF8` is `827FF4C0`, `828070E0` is `82801A90`, `82806600` is
`82800F38`. The offsets were read in this image: queue count +9132, samples +9876, sources +4568, 48 bytes each.

**Taps of X of 100, 130 and 150 ms,** 24 a run, headless, M4 Pro. How many counted as quick:

| frame cap | before (`=2`) | now | the title alone (`=0`) |
|---|---|---|---|
| 72 | 9 of 24 | 24 of 24 | 24 of 24 |
| none (500) | 0 of 24 | 24 of 24 | 24 of 24 |

A tap of 130 ms with no cap was 46 to 52 samples before, 13 to 14 now, and 12 to 14 in the title alone. The unit tests,
`--smoke` and `CW_CALLER_LR_SELFTEST=1` pass, with 0 guest faults.

**In play,** with a Switch Pro Controller at up to 144 fps: 273 of 276 presses of X counted as quick, and the other three were held
for 207 to 237 ms. The player says that attacks work. A stick push waited 0.0 ms to be taken (median), 7.3 at worst.

**Owed:** Windows and Linux builds.

## §67: Faces the title asks to cull are skipped (not an import), 2026-12-29

**The defect.** Found in play: the binder boxes on the top shelf of the first maintenance room flickered, at 16:9 and
21:9, with the camera still or moving. Two captures from one spot show the lit front and a dark copy of it, with
jagged stripes where they meet. The boxes have an inside and an outside in the same place, and the renderer drew both.

**Why it was missed.** The renderer set no culling, and a census in Case Zero said the title never asks for it. That
census read PA_SU_SC_MODE_CNTL at 0x2280, which holds 00080008 on every draw: it is a point size. The register is
0x2205, which `xenos.h` had as a blend control. The same constant is in Case Zero, so the defect should be there too.

| | |
|---|---|
| **Change** | Polygons are culled as the title asks (bits 0 and 1), with the front it names (bit 2). Points, lines and rectangles are not culled |
| **Files** | `runtime/gpu/vk_renderer.cpp`, `runtime/gpu/xenos.h` |
| **Control** | `CW_VK_NO_CULL=1`. The `cull:` counters at exit say what was asked for |

**Census of 0x2205 at the main menu,** 2,000,000 polygon draws: 00018004, 00018005 and 00018006 are no culling, front and
back culled, 00019804 and 00019805 are the draws with a polygon offset, and 00010000 culls nothing.

| check | result |
|---|---|
| The shelf, by a person at 1600x900 | the boxes no longer flicker |
| Polygon draws that ask for culling, from the save in the Shipping Office | 2.1 of 3.9 million |
| Menu and Shipping Office, against the control | the same picture by eye, nothing missing |
| Front and back swapped on purpose | the menu's backdrop is gone, so the direction is right |
| `--smoke`, 0 guest faults, 0 missing shaders | pass |

**Owed:** a longer look at hair, cut zombies, fences, plants and shadows, the GPU time it saves, the same fix in Case Zero, and
Windows and Linux builds. The polygon offset is still applied without reading its enable bits (11 and 12).

## §68: The Windows zip built on a Mac, and every version from one command (Case Zero #95 `a493f61`), 2026-12-30

`docs/windows-build.md` says how to use it.

| | |
|---|---|
| **Change** | `tools/release_build_windows_cross.sh` builds the Windows zip in a container, on an Apple Silicon Mac or x86-64 Linux. `tools/release_build_all.sh` builds all five files and gathers them |
| **Files** | the two above, `tools/release_package_windows_cross.sh`, `tools/release/windows-cross/`, `tools/build_ffmpeg_lgpl.sh` |
| **Different here** | The music for the decode check is `PressStartDR2.xma`. No RecompLauncher file. The packager refuses a file that names the builder's home folder. Eight cores |
| **Not taken** | Case Zero's compiler cache for everyday builds (its #93). The containers have their own |

**Found here:**

- The Linux version did not compile: `pacing_graph.h` used `size_t` without `<cstddef>`. The Mac and Windows compilers accept it.
- `tools/release_package_windows.ps1` did not ship `msvcp140_2.dll`, which `std::hypot` with three arguments needs
  (`live_zone.cpp`). Its import check would have stopped the build.

**Run** on an M4 Pro with eight cores, as a trial (`--untagged`):

| | |
|---|---|
| Windows alone, first build | 10 minutes, 4 of them the compile. Microsoft's files and the other downloads were copied from Case Zero's volume, so add their download |
| All five, most of it cached | 9 minutes |
| Linux, AppImage, Steam Deck | GATE PASSED, on a clean Ubuntu 22.04 |
| macOS | `--smoke` passes on the packaged app |
| Windows | `--smoke` passes under Wine, 127 imports checked, none missing |
| ffmpeg for Windows | 256 packets of the game's music, none refused, largest difference from the Linux build 1.5e-08 |

**Owed:** the zip on a real Windows PC, `CW_WINE=0`, podman, a Linux host, the download from an empty volume, and a person playing each file.

## §69: A compiler cache for everyday builds (Case Zero #93 `829ca97`), 2026-12-30

`docs/build-speed.md` has the use and the numbers.

| | |
|---|---|
| **Change** | CMake compiles through `ccache` when it is installed, and uses a precompiled header for the image when it is not. `CW_DECK_DEFAULTS` is set only on `settings.cpp`, the one file that reads it |
| **Files** | `runtime/CMakeLists.txt`, `tools/release_text_identity.sh` (a comment) |
| **Controls** | `-DCW_COMPILER_CACHE=OFF`, `-DCW_PPC_PCH=OFF` |
| **Different here** | The image is shared between git worktrees (`CCACHE_BASEDIR`, on the image only). Case Zero did not measure worktrees; without this they got 0 of 230 from the cache |
| **Corrected** | A comment said that `-g` never changes the code. It can. The release identity check is still right, because both of its builds keep `-g` |

**Checked:** the code of all 230 objects is the same with neither, the header, the cache and the cache of another worktree. The desktop
and Steam Deck configurations build, and `--smoke` and `settings_menu_test` pass in both. A `CW_DEBUG_TUS` file compiles with the
header on. Configured with the Linux container's launcher, all 384 compile commands match the ones before, but for the version string.
The Linux and Steam Deck release builds pass their identity check, and the macOS one passes `--smoke` on the packaged app.

**Owed:** a native Windows build, and a person playing a build made from the cache.

## §70: A worker could write outside its result array, and spoil the saved pipeline cache (Case Zero #91 `f6542fc`, #92 `f646874`), 2026-12-30

**The defect.** The guard pool's workers took a job number and only then compared it with the count. Between the two, the
next frame could install a longer list and a new result array. The old number then passed, and the worker wrote into a list
it had no claim on, or past the end of the array. In Case Zero this crashed as the menu loaded, and one such write went into the
pipeline cache in memory: it was saved, and every later start with that file ended at once.
[Case Zero's record](https://github.com/pmarcus93/CaseZeroRecompForward/blob/master/docs/guard-pool-claims.md) has the evidence.

| | |
|---|---|
| **Change** | The claim and the count carry the list's number, and a claim is a compare-and-swap, as the parallel recorder already did (§21). A saved pipeline cache ends in a stamp with a checksum. One without a stamp is dropped once and built again |
| **Files** | `runtime/gpu/vk_renderer.cpp`, `runtime/gpu/pipeline_cache_file.h` (new), `tools/pipeline_cache_file_test.cpp` (new), `runtime/CMakeLists.txt` |
| **Method** | The usual three-way merge. Two conflicts, both between neighbouring lines. No guest addresses |
| **In the log** | `[vk] parallel guard: refused a stale job claim`, once, when a machine meets the race. `[vk] pipeline cache: NOT USED (...)` when a file is dropped |

**The race is here too.** M4 Pro, headless, 240 fps cap, 22 s from the start, with a 100 us sleep added inside the window
in both arms (temporary code):

| | starts | stale claims that ran | refused |
|---|---|---|---|
| before | 3 | 171, 81 and 103 | |
| now | 3 | 0 | seen in all 3 |

None of the stale claims was outside the array, so **a crash from this has not been shown in Case West**. Without the sleep,
four starts of the new code met no stale claim.

| saved cache, M4 Pro | result |
|---|---|
| from the old code | dropped, built again, and used at the next start |
| from the new code | used |
| one bit changed | dropped as damaged, built again |

**Checked:** `pipeline_cache_file_test` and `--smoke` pass, with 0 guest faults and 0 missing shaders in every run. A trial
Windows zip, cross-built on a Mac, starts under Wine with a software graphics driver and draws.

**Owed:** a play session, Linux builds, and the Windows zip on a real PC.

## §71: The frame cap keeps step with the screen, 2026-12-30

| | |
|---|---|
| **Fault** | The cap's period was a whole number of microseconds: 72 fps on 144 Hz ran 0.9 us a frame fast, a refresh every 108 s. The refresh rate the system reports is not exact either: that screen measured 6.8 ppm slow, and Case Zero's 75 Hz one 120 ppm |
| **Change** | The period is kept in nanoseconds. On macOS the cap follows the refresh measured from the frames that were shown (`RefreshMeter`: two 10 s windows in a row must agree). Windows and Linux get the first part only |
| **Files** | `runtime/gpu/vd.cpp`, `runtime/host/refresh_caps.{h,cpp}`, `runtime/host/frame_start.cpp`, `runtime/gpu/vk_renderer.cpp` |
| **Control** | `CW_CAP_FOLLOW=0` keeps the reported rate |
| **In the log** | `[vd] frame cap follows the screen: ... Hz measured` |

**Measured** in play, 72 fps on 144 Hz, M4 Pro. Before, the time from a present to its target grew 0.7 ms every 10 s. After,
it stayed within 0.2 ms for two minutes.

**Owed:** a 75 Hz screen, and a run on a real Windows or Linux PC. The Linux container and Windows cross builds pass `refresh_caps_test`.

## §72: Two frames in flight under a frame cap on macOS (Case Zero #74: `9502879`), 2026-12-30

The third frame buys throughput, which a cap leaves unused, and in a crowd it is one more frame waiting for the GPU. macOS
now uses two while a cap from the settings is on and three without one, and follows the cap during the run. A count given
in `CW_VK_FRAMES_IN_FLIGHT` or on the live panel stays as given.

| 72 fps, 2560x1440, play, M4 Pro | three | two |
|---|---|---|
| press to display, median of 400 | 84.8 ms | 52.4 ms |
| present to display in busy scenes, medians of 10 s | 23 to 44 ms | 25 to 32 ms |

One session each, and not the same scenes. Without a window, no difference in late frames was found.

## §73: The game opens on the launcher's screen, and the title bar can be clicked on a Mac (Case Zero #7: `d607cec`, `c346615`), and a scan before each release (#76: `27c5747`), 2026-12-30

| | |
|---|---|
| **Screen** | Every window opened on display 0. The launcher now opens on the display under the mouse pointer, and the progress window and the game on the display the launcher was on when it closed. Without the launcher the game opens on display 0, as before |
| **Title bar** | macOS only. A click on it gives the window focus, which captured the mouse at once and moved the pointer to the centre of the window, and the window drag followed. Capture now waits until no button is held |
| **Here** | The small windows are also sized for the display they open on (`SmallWindowScale`), which Case Zero does not do |
| **Release** | `docs/releasing.md` (new) has the steps for this project, with the VirusTotal scan before Publish. `release_publish.sh` names it when the draft is made |
| **Files** | `runtime/host/window.cpp`, `docs/releasing.md`, `tools/release_publish.sh` |

**Owed:** a person with two screens, and a click on the title bar in the game.

## §74: RecompLauncher support (Case Zero #66 `97e085a`, #70 `af1f786`, #107 `599c6df`), 2026-12-30

[RecompLauncher](https://github.com/elripalda/RecompLauncher), another project's launcher, can install this port, set it up, change
its settings, start it and be told which achievements were earned. `docs/recomplauncher.md` is how it works and how to check it.

| | |
|---|---|
| **Change** | `recomplauncher.json` in every download, `--prepare`, `--play`, one folder for everything (`RECOMPLAUNCHER_DATA`), its own default settings, and the achievements through a vendored library |
| **Files** | `recomplauncher.json`, `runtime/host/prepare.*`, `runtime/host/recomp_achievements.*`, `runtime/thirdparty/rl_achievements/`, `tools/check_recomplauncher.py`, `tools/recomp_achievements_test.cpp` (all new); `host_paths.*`, `settings.*`, `main.cpp`, the packagers, `release_check.sh` |
| **Method** | The usual three-way merge, from Case Zero's `origin/master`. `vk_renderer.cpp` and `CLAUDE.md` stayed as they were here |
| **Addresses** | Two, in a comment only. Case Zero's `825C3EB8` and `825C3F80` are `825956C8` and `82595790` here: one match each, at 1.000. The disassembly shows the second called only after a finished write |
| **Different here** | The World Detail, Brightness and Skip Intro rows are gone, because the settings do not exist here. Title ID `58410B00`, achievements 1 to 12. The list of debug switches is this port's. The checker also reads the Windows cross packager, and every packager that is added later |
| **Not taken** | The README badge and the catalogue id: no Case West entry was found there. Case Zero's test results |

**Checked** on an M4 Pro, without a window, in a temporary folder:

| | |
|---|---|
| `--prepare` with the real package, given as a file and as its folder | ready in 6.9 to 7.8 s; 1,429 shaders, 0 failed; `default.xex` as in the game folder used for development |
| Run again without `--game` | `Already built`, 0.3 s |
| Killed during the unpack, then run again | asks for the package without `--game`; sets up with it |
| Another file, Case Zero's package, an empty folder | `wrong-input game`, each with its reason |
| A package cut short | refused, and no `default.xex` left |
| `SteamDeck=1` | 1280x800 borderless in the settings file. A changed frame cap is kept by the next run |
| `--play` with a copy of a real save | loads into play at 60 fps, 0 guest faults. The load is reported to the achievements library |
| The real settings, saves, caches and game folder | the same before and after all runs |
| `recomp_achievements_test` | passes, and fails with the "earned before" rule taken out |
| `check_recomplauncher.py` | passes, also against their schema, and fails on a wrong key, title ID, flag and packager |
| Linux and Windows | the changed files compile in the two release containers; the achievements and settings menu tests pass in the Linux one |

**Owed:** a run in RecompLauncher itself, an achievement earned in play, the packaged downloads, and Windows, Linux and the
Steam Deck. It installs only full releases, and 1.6.1 is a pre-release.

## §75: An icon of our own on every system (after Case Zero #108), 2026-12-31

The icon was a plain tile with "CW" on Windows and Linux. On a Mac it was the picture of the installed game,
stored in the app at run time (§55). Case Zero had done the same and removed it (its #15): after an update the Dock kept a
blank tile, and the strict signature check refused the app.

Now all three show one drawing, `tools/release/icon/cw_runtime.svg`: two people on a cliff at dusk, after the mood of the
title screen, with the letters of Case Zero's icon. It is our own art. `make_icons.sh` draws the `.png`, `.ico` and `.icns`,
which are committed, and replaces `make_icon.py`. The Mac app carries its icon in `Contents/Resources`, and
`runtime/host/app_icon*` is gone. While the game runs, its window and the Dock still show the game's own picture.

**Owed:** the Dock after an update, Explorer on Windows, and a Linux desktop.

## §76: The pre-warm list, made again for the culled pipelines (as Case Zero #109), 2026-12-31

`prewarm.keys` names the pipelines the game builds in the background at start. Ours was made before culling (`6e9f816`), so
many of the pipelines the game now asks for were not in it. It goes from 898 to 2,046 keys: the old ones, 991 from a
player's saved list, and 157 from unattended play at all 21 DebugJump destinations, two of them also with MSAA.
It holds shader hashes and render state only.

Those runs need 1,148 keys. The old list held 520, the new one holds all of them. The game loads it and builds all 2,046.

**Append to it, do not sort it.** In Case Zero, with the needed keys moved to the front, twice as many draws were skipped on a cold start.

**Owed:** the first start on a slow PC, which now has over twice the background work. The story cases were mostly seen in
cutscenes, and one stopped at a save message, so later play may still find some.

## §77: A mouse click no longer keeps X down on Mac (as Case Zero `HeldMouseButtons`), 2026-12-31

On macOS SDL can miss the release of the click on the launcher's PLAY, or of the click that brings the window back.
The left mouse button is the pad's X, so X stayed down, and every press of it on any controller was lost until the next
click. In a Case Zero session it lasted 12 s and hid 14 presses. All later ones arrived.

A mouse button now counts only if SDL and macOS both say it is held (`HeldMouseButtons` in `runtime/host/window.cpp`).
In Case Zero, played with a Switch Pro Controller, a release was missed again and X did not stay down.

**Owed:** the same check in this game. Windows and Linux are unchanged, and the fault has not been seen there.

## §78: Short stalls are not heard, and the log says how the sound is doing (Case Zero #116: `04aeb2a`), 2027-01-01

| | |
|---|---|
| **Reserve** | The game keeps 100 ms of sound ready and refills it after a stall, so sound plays about 100 ms later. `CW_AUDIO_RESERVE_MS` sets it, 0 is the old behaviour |
| **Long sessions** | The pump's clock is slightly fast, so the queue could fill to its 200 ms limit, where frames are thrown away. It now slows down before that |
| **Declined sounds** | A context whose layout did not hold stayed silent for the rest of the session. Now only that one sound is |
| **Log** | A line when sound drops out, a summary once a minute, and only the first uses of each XMA context and of `MmMapIoSpace` |
| **Files** | `runtime/audio/{audio_out,audio_ring,audio_reserve}.*`, `runtime/kernel/{audio,imports}.cpp`, `tools/audio_reserve_test.cpp`, `docs/audio-reserve.md` |
| **Different here** | Nothing in the change itself. Case Zero's iPad output and `CZ_AUDIO_DUMP` do not exist here and were not brought |
| **Guest addresses** | none |

`docs/audio-reserve.md` is how it works, its switches, and what was checked.

**Owed:** play with sound, lip sync in cutscenes, Windows and Linux.

## §79: F6 can show only the frame rate, or it and its graph (Case Zero #117: `49abf35`), 2027-01-01

| | |
|---|---|
| **Change** | F6 steps through the frame rate, the frame rate with its graph, the full panel, and off. The settings menu, the live panel (F5) and RecompLauncher offer the same choice |
| **Saved file** | `perf_panel`: 0 off, 2 the frame rate, 3 with the graph, 1 the full panel. 1 was the only panel until v1.7.0, so a file saved then keeps what it had |
| **Frame rate** | The two smaller sizes show the mean of the last second. The full panel's is over its graph's 300 frames |
| **Readings** | CPU, GPU and memory are measured only while the full panel is shown. PANEL LAYOUT, which places them, is grey in the other sizes |
| **Different here** | The panel still starts bottom left and side by side (§43). `tools/perf_panel_test.cpp`, which Case Zero does not have, now steps through the sizes |
| **Files** | `runtime/host/{pacing_graph,perf_panel,settings,settings_menu,ui_strings,live_panel,window}.*`, `runtime/gpu/vk_renderer.cpp`, `recomplauncher.json`, `tools/{settings_menu,perf_panel}_test.cpp` |
| **Guest addresses** | none |

**Checked** on an M4 Pro: `settings_menu_test`, `perf_panel_test`, `perf_stats_test`, `check_recomplauncher.py` and `--smoke` pass.
All three sizes were looked at in frame dumps, in runs without a window.

**Owed:** the F6 key itself in a window, Windows and Linux.

## §80: An option to compile the game code for newer x86 processors (Case Zero #111: `d87328a`), 2027-01-01

`-DCW_PPC_X64_V3=ON` compiles the recompiled code with `-march=x86-64-v3` instead of `-msse4.1 -mavx`. **Off by default, and
no frame time has been measured in either game.** For Windows, Linux and the Steam Deck; arm64 already has a fused multiply-add.

Without FMA every guest `vmaddfp` widens to double and back to round once (XenonRecomp patch 0017). With it, it is one
instruction, and MOVBE does the guest's byte-swapped loads and stores in one too.

- `-ffp-contract=off` goes with it. Clang fuses `a * b + c` by default where the target has FMA, which would also change the
  title's scalar arithmetic. `clang-cl` ignores that spelling with a warning and needs `/clang:-ffp-contract=off`.
- Intel before Haswell (2013) and AMD before Excavator (2015) cannot run such a build. `cpu/cpu_features.cpp` asks before any
  recompiled code runs and says what is missing. `CW_CPU_PRETEND_OLD=1` shows that message on a newer processor.
- The log says which build it is: `[cpu] game code compiled for x86-64-v3`.

**Measured in Case Zero** (Intel N150, Linux): the multiply-add itself 2.23 to 0.27 ns; 5 to 8% fewer instructions in three
recompiled files. Both forms equal the C library's `fmaf` in 40 million cases (`tools/vmaddfp_test.cpp`; denormals and NaNs
not covered). A headless run to a crowd and a short session ended normally.

**Checked here** on an M4 Pro, through Rosetta, so nothing below says anything about speed:

- All 229 generated files compile with the option. Together they have 7.5% fewer instructions (7.28 against 7.87 million).
- A Linux build with it, in the release container: `--smoke` passes, and a 50 s start without a window or a renderer had no
  fault. With `CW_CPU_PRETEND_OLD=1` it refuses and names what is missing.
- `tools/vmaddfp_test.cpp` passes in both forms. The default macOS build passes `--smoke`, and arm64 refuses the option.

**Owed:** a Windows and a Steam Deck build with it, a play session, and the crowd with and without the option, alternated,
three runs a side, on a Windows laptop in both power modes. Prediction: the Main Thread's busy time falls by at least 3%. Drop
the option if it is under 1%. If it wins, decide whether to leave the older processors out or ship a second download.
For the Windows cross build: `CW_CMAKE_ARGS=-DCW_PPC_X64_V3=ON tools/release_build_windows_cross.sh`.

## §81: No user name in a Windows download (Case Zero #114: `66a7156`), 2027-01-01

Four self-test messages in `runtime/kernel/xlive_*.cpp` print `__FILE__`, a full path in a Windows build. `runtime/CMakeLists.txt`
now shortens it to a path inside the repository, and `tools/release_package_windows.ps1` refuses an exe or DLL with a
`C:\Users\...` path. It only warned before. The macOS, Linux and Windows cross builds already had their own way to do this.

**Owed:** a native Windows build with it.

## §82: The title screen is framed like a cutscene on ultrawide and 16:10 (this port's own), 2027-01-01

A player at 2560x1080 reported that the title screen looked zoomed in on Chuck and Frank. §65 left it cropped on purpose: its
backdrop is an exclusive cinematic in state FrontEnd, and only the in-game states were framed. Its camera is authored for 16:9
all the same, so at 21:9 it lost a quarter of its height, and at 16:10 a tenth of its width.

`Cinematic_FrontEndExclusive` (`runtime/cpu/cinematic_state.cpp`) now gives it a cutscene's framing. The bars
(`CW_VK_CINE_BARS=1`, the live panel's "Ultrawide cutscenes" off) stay for cutscenes only, so a menu always fills the screen.
`CW_VK_NO_CINE_FRAMING=1` is still the control for both.

Checked on Windows (RTX 4050), headless, 30 fps cap, against v1.7.1. Each frame is scored by its best correlation with any frame
of the 1280x720 run, on the 16:9 part that both share:

| run | v1.7.1, median | with this, median |
|---|---|---|
| 2560x1080 | 0.830 | 0.990 |
| 1280x800 | 0.909 | 0.998 |
| 1280x720 | 0.999 | the reference |

- At 21:9 the sides hold real scenery: the cliff goes on to the left and the mountains to the right. No gap was seen.
- `CW_VK_CINE_BARS=1`: the menu stays 2560 wide, and a cutscene reached through DebugJump is 1920 wide, as in v1.7.1.
- Leaving the menu, the last frame that draws the scene is still framed, so the old zoom does not flash.
- `audio_reserve_test`, `present_pacing_test`, `refresh_caps_test`, `shown_frames_test` and `--smoke` pass. None covers this code.

## §83: A detector for objects that pop in (ours), 2027-01-01

**Reported:** a helicopter in the opening cutscene, a water jug in the facility, and a box in a cutscene appear suddenly.

`CW_VK_POPIN=<dir>` follows every mesh of the scene and writes `popin.csv` and a picture for each one that starts being
drawn in the middle of a shot. `runtime/gpu/popin.h` says how it names a cause and what it cannot tell. Off by default.
It reads the picture back every frame, so no frame time from such a run counts.

**Measured**, headless, 30 fps cap, the same cutscene at both shapes. Reports with a position on screen:

| Cutscene | 21:9 | 16:9 |
|---|---|---|
| `809_waiting` (DebugJump, Case 2-1) | 37 | 1 |
| `807_the_mission` (DebugJump, Case 1-1) | 20 | 10 |

In `809_waiting` at 21:9, 33 of the 37 start at or beyond the edge of the title's own 16:9 view. Cutscene cameras are not
widened as the roaming one is (`cpu/camera_fov.cpp`), so the title leaves out what is beyond that edge. Two cases seen in
the pictures, both at 21:9:

* `801_ending_b`: the watch on the zombie's wrist is missing in one frame and there in the next. Not reported at 16:9.
* `809_waiting`: a monitor at the right loses its front panel, which shows the circuit board inside, and then the rest.

**The boxes are right:** 98% to 100% of the placed ones are on screen, as they must be for a title that culls.

**Limits.** About a third of the draws have no position. A report is a candidate: most are hidden behind something, or are
an actor moving. It does not report an object that disappears, and the pictures do not say how big the visible change is.
The outlines are drawn on the fourth picture only. A first version drew them on the third, and a script that compared the
pictures then found a change in every small box: its own outline.

**DebugJump has four destinations**, and `806_the_outpost` and `808_somethings_missing` are not among them. §84 says how
they were reached. The jug is in `806_the_outpost`.

`tools/popin_test.cpp`: 13 checks on made-up scenes.

## §84: Cutscenes are culled to what the screen shows (this port's own), 2027-01-01

Off 16:9 a cutscene shows its 16:9 frame whole and the scene goes on past it (§65, §82), but the title left out what is past
it. §65 named that as not checked. So at 21:9 a jug on a water cooler, a guard's head and a watch appeared as they crossed the
16:9 edge.

`runtime/cpu/cine_cull.cpp` widens the planes of every view volume the title builds during a cutscene, and of the title
screen's backdrop. The camera and the picture are not touched. It does nothing at 16:9 or in play, where
`cpu/camera_fov.cpp` already widens the camera. `CW_NO_CINE_CULL=1` is the control.

**Found from the outside in.** §83's detector knows the camera of a frame, so its planes are known too. They were searched for in
guest memory (28 hits, seven copies of the same four planes), and hardware write watchpoints on the copies named
`sub_82196DE0`, the copy operator of a 272-byte object. Its constructor is `sub_82749628`, with 12 callers. The file's header has
the layout.

**Measured**, headless, 30 fps cap. Reports with a position that start at the edge the screen shows past 16:9:

| Cutscene | Shape | Before | After |
|---|---|---|---|
| `806_the_outpost` | 21:9 | 90 (the same build with the control) | 0 |
| `808_somethings_missing` | 21:9 | 73 | 0 |
| `809_waiting` | 21:9 | 33 | 0 |
| `802_going_in` | 21:9 | 29 | 0 |
| `807_the_mission` | 21:9 | 10 | 0 |
| `801_ending_b` | 21:9 | 15 | 14 |
| `806_the_outpost` | 16:10 | 20 (the control), at the top and bottom | 0 |

* The 14 left in `801_ending_b`: the watch is not among them. The two largest were looked at, and are a leg and an arm that
  move into the picture.
* In `806_the_outpost` at 21:9 the middle of two matched frames correlates at 1.000 with the control, and a wall that was missing at the left
  is there.
* It draws about 5% more in that cutscene (548,654 against 523,091 scene draws over 2,400 frames). Frame time was not measured.
* `popin_test`, `audio_reserve_test`, `present_pacing_test`, `refresh_caps_test`, `shown_frames_test` and `--smoke` pass. Only the
  first has to do with this, and it tests the detector.

**Reaching any cutscene.** `missions.txt` in `data/datafile.big` names the one that Case 1-1 opens with (`CinematicName`).
A copy of the archive in `assets/game_mods/` with another name there makes DebugJump's first entry play it. Only the 32 KB chunk
with the name was compressed again, with `tools/gen_pc_options.py`'s encoder. A cutscene whose level is not the safehouse plays
without its surroundings: `802_going_in` has its actors on black.

**Not checked:** the helicopters of `802_going_in`, for that reason. The other cutscenes, 32:9, a real ultrawide screen, macOS,
Linux and the Steam Deck itself, and a person watching.
