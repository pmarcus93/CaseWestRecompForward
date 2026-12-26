#!/usr/bin/env python3
"""What does the SECOND tile replay do that the first did not?

The title renders its scene into two 640-wide EDRAM tiles by recording one command buffer
and running it once per tile under a different bin select. Our renderer keeps both tiles
at their true screen position, so one pass could cover the whole width -- but only if the
second replay carries nothing except the repeated draws. This tool answers that from whole
frames dumped by CW_PM4_STREAM_DUMP (runtime/gpu/pm4.cpp), instead of from a trace that
prints a chosen subset of opcodes.

For every dumped frame it prints:
  * the ring-level skeleton: bin selects, indirect buffers, and what each one executed;
  * for every buffer run more than once, the packets whose EXECUTION differs between the
    runs (predicated differently, or a body that changed), and the side effects (stores,
    events, waits, interrupts, swaps) each run performs;
  * the registers that differ between the end of the first run and the end of the second --
    the state a skipped second run would leave wrong for whatever follows.

--check gives a verdict instead of a listing: every rule CW_PM4_TILE_ONCE relies on
(runtime/gpu/pm4.cpp, TileOnce*), applied to the frame as it was drawn PER TILE. It is
written from the rules and not from that code, so the two can disagree. Dump with
CW_PM4_TILE_ONCE off: a scene drawn once has no second run to compare.
Exit code: 0 = every tiled scene passes, 1 = one failed, 2 = no tiled scene in the dump (a
movie or menu frame that is not tiled is untouched by the change, but proves nothing).

Usage: pm4_tile_replay_diff.py <stream dump> [--frames N] [--verbose] [--check]
"""
import argparse
import collections
import struct
import sys

OP = {0x10: "NOP", 0x21: "REG_RMW", 0x22: "DRAW_INDX", 0x23: "VIZ_QUERY", 0x26: "WAIT_IDLE",
      0x27: "IM_LOAD", 0x2B: "IM_LOAD_IMM", 0x2D: "SET_CONSTANT", 0x2F: "LOAD_ALU",
      0x36: "DRAW_INDX_2", 0x37: "IB_PFD", 0x3B: "INVALIDATE", 0x3C: "WAIT_REG_MEM",
      0x3D: "MEM_WRITE", 0x3E: "REG_TO_MEM", 0x3F: "IB", 0x45: "COND_WRITE",
      0x46: "EVENT_WRITE", 0x48: "ME_INIT", 0x50: "SET_BIN_MASK", 0x51: "SET_BIN_SELECT",
      0x54: "INTERRUPT", 0x55: "SET_CONST2", 0x56: "SET_SHADER_CONST", 0x58: "EVENT_WRITE_SHD",
      0x59: "EVENT_WRITE_CFL", 0x5A: "EVENT_WRITE_EXT", 0x5E: "CONTEXT_UPDATE",
      0x60: "BIN_MASK_LO", 0x61: "BIN_MASK_HI", 0x62: "BIN_SELECT_LO", 0x63: "BIN_SELECT_HI",
      0x64: "XE_SWAP"}
DRAWS = (0x22, 0x36)
# Anything the guest or a later packet can OBSERVE outside the register file.
SIDE = {0x21, 0x3C, 0x3D, 0x3E, 0x45, 0x46, 0x54, 0x58, 0x59, 0x5A, 0x64}
REG = {0x2000: "RB_SURFACE_INFO", 0x2001: "RB_COLOR_INFO", 0x2002: "RB_DEPTH_INFO",
       0x200E: "SCREEN_SCISSOR_TL", 0x200F: "SCREEN_SCISSOR_BR", 0x2080: "WINDOW_OFFSET",
       0x2081: "WINDOW_SCISSOR_TL", 0x2082: "WINDOW_SCISSOR_BR", 0x2208: "RB_MODECONTROL",
       0x2318: "RB_COPY_CONTROL", 0x2319: "RB_COPY_DEST_BASE", 0x231A: "RB_COPY_DEST_PITCH",
       0x231B: "RB_COPY_DEST_INFO", 0x231D: "RB_DEPTH_CLEAR", 0x231E: "RB_COLOR_CLEAR",
       0x21F9: "VGT_EVENT_INITIATOR"}


class Packet:
    __slots__ = ("frame", "depth", "skipped", "va", "header", "body", "mem")

    def __init__(self, frame, depth, skipped, va, header, body):
        self.frame, self.depth, self.skipped = frame, depth, skipped
        self.va, self.header, self.body, self.mem = va, header, body, None

    @property
    def op(self):
        return (self.header >> 8) & 0x7F if (self.header >> 30) == 3 else None

    @property
    def name(self):
        t = self.header >> 30
        return OP.get(self.op, "OP%02X" % self.op) if t == 3 else "TYPE%d" % t


def read(path):
    """Yield (kind, payload) in stream order; a torn tail record ends the stream."""
    data = open(path, "rb").read()
    pos, end = 0, len(data)
    while pos + 4 <= end:
        tag = data[pos:pos + 4]
        if tag == b"PKT0":
            if pos + 24 > end:
                return
            frame, dep, va, header, n = struct.unpack_from("<5I", data, pos + 4)
            if pos + 24 + n * 4 > end:
                return
            yield "pkt", Packet(frame, dep & 0xFF, bool(dep & 0x100), va, header,
                                data[pos + 24:pos + 24 + n * 4])
            pos += 24 + n * 4
        elif tag == b"MEM0":
            _, n = struct.unpack_from("<2I", data, pos + 4)
            yield "mem", data[pos + 12:pos + 12 + n * 4]
            pos += 12 + n * 4
        elif tag == b"REG0":
            addr, after, n = struct.unpack_from("<3I", data, pos + 4)
            if pos + 16 + n * 4 > end:
                return
            yield "reg", (addr, after, data[pos + 16:pos + 16 + n * 4])
            pos += 16 + n * 4
        else:
            raise SystemExit("bad record tag %r at byte %d" % (tag, pos))


def words(b):
    return struct.unpack("<%dI" % (len(b) // 4), b)


class Run:
    """One ring-level execution of one indirect buffer."""

    def __init__(self, addr, select, before):
        self.addr, self.select, self.before = addr, select, before
        self.after, self.packets = None, []

    def executed(self):
        return [p for p in self.packets if not p.skipped]


def reg_name(r):
    return "%04X %s" % (r, REG.get(r, ""))


def describe(p):
    w = words(p.body)
    return "%-15s va=%08X %s%s" % (p.name, p.va, " ".join("%08X" % x for x in w[:6]),
                                   " ..." if len(w) > 6 else "")


def report(frame, skeleton, verbose):
    print("\n==== frame %d" % frame)
    runs = [x for k, x in skeleton if k == "run"]
    by_addr = collections.defaultdict(list)
    for kind, x in skeleton:
        if kind == "run":
            ex = x.executed()
            ops = collections.Counter(p.name for p in ex)
            side = {k: v for k, v in ops.items() if any(OP.get(s) == k for s in SIDE)}
            print("  IB %08X select=%016X packets %6d (skipped %d) draws %5d side %s%s" % (
                x.addr, x.select, len(x.packets), len(x.packets) - len(ex),
                sum(p.op in DRAWS for p in ex), side or "-",
                "   <- replay" if by_addr[x.addr] else ""))
            by_addr[x.addr].append(x)
        elif verbose or x.op in (0x51, 0x62, 0x63, 0x54, 0x64, 0x3C):
            print("  ring %s%s" % (describe(x), "  SKIPPED" if x.skipped else ""))
    total = sum(p.op in DRAWS for r in runs for p in r.executed())
    repeated = sum(p.op in DRAWS for rs in by_addr.values() for r in rs[1:] for p in r.executed())
    print("  -- %d draws, %d in repeated buffers (%.1f%%)" %
          (total, repeated, 100.0 * repeated / max(total, 1)))
    for addr, rs in by_addr.items():
        if len(rs) < 2:
            continue
        a, b = rs[0], rs[1]
        diffs = []
        if len(a.packets) != len(b.packets):
            print("  !! %08X: %d packets then %d" % (addr, len(a.packets), len(b.packets)))
        for p, q in zip(a.packets, b.packets):
            if p.va != q.va or p.header != q.header:
                print("  !! %08X: the runs walk different packets from %08X / %08X" %
                      (addr, p.va, q.va))
                break
            if p.skipped != q.skipped or p.body != q.body or p.mem != q.mem:
                diffs.append((p, q))
        print("  IB %08X: %d of %d packets differ between the replays" %
              (addr, len(diffs), len(a.packets)))
        for p, q in diffs[:400 if verbose else 40]:
            why = "first only" if q.skipped and not p.skipped else \
                  "second only" if p.skipped and not q.skipped else \
                  "body changed" if p.body != q.body else "memory changed"
            print("     %-12s %s" % (why, describe(q if p.skipped else p)))
        for tag, r in (("first", a), ("second", b)):
            for p in [p for p in r.executed() if p.op in SIDE][:60 if verbose else 12]:
                print("     side/%-6s %s" % (tag, describe(p)))
        if a.after and b.after:
            wa, wb = words(a.after), words(b.after)
            out = [i for i in range(len(wa)) if wa[i] != wb[i]]
            print("     registers different after the second run: %d" % len(out))
            for i in out[:40]:
                print("        %-26s first %08X  second %08X" % (reg_name(i), wa[i], wb[i]))
        if a.before and b.before:
            wa, wb = words(a.before), words(b.before)
            print("     registers different at entry: %d" %
                  sum(1 for i in range(len(wa)) if wa[i] != wb[i]))


TILE0, TILE1, TILE2 = 0x80000003, 0xC, 0x30
TILE0_BR, BOTH_BR = 0x02D00280, 0x02D00500
MODE, VTE, OFFSET, TL, BR = 0x2208, 0x2206, 0x2080, 0x2081, 0x2082
COPY_CONTROL, COPY_BASE = 0x2318, 0x2319


def reg_writes(p):
    """(first register, values) of a packet that writes context registers, else None."""
    w = words(p.body)
    if p.header >> 30 == 0:
        return p.header & 0x7FFF, w
    if p.op == 0x2D and w and (w[0] >> 16) & 0xFF == 4:
        return 0x2000 + (w[0] & 0x7FF), w[1:]
    if p.op in (0x55, 0x56) and w:
        return w[0] & 0xFFFF, w[1:]
    return None


# The registers the second run may hold differently while it draws: its own window, its
# resolve destination, and the last event written, which no draw reads.
OWN = {OFFSET, TL, BR, COPY_BASE, 0x21F9}
CONST_BANK = {0: 0x4000, 1: 0x4800, 2: 0x4900, 3: 0x4908, 4: 0x2000}


def touched(p):
    """The registers a packet writes, as a range (constants of every bank included)."""
    w = words(p.body)
    if p.header >> 30 == 0:
        first, count = p.header & 0x7FFF, 1 if p.header & 0x8000 else len(w)
    elif p.op == 0x2D and w:
        first, count = CONST_BANK.get((w[0] >> 16) & 0xFF, 0x2000) + (w[0] & 0x7FF), len(w) - 1
    elif p.op == 0x2F and len(w) >= 3:
        first, count = CONST_BANK.get((w[1] >> 16) & 0xFF, 0x4000) + (w[1] & 0x7FF), w[2] & 0xFFF
    elif p.op in (0x55, 0x56) and w:
        first, count = w[0] & 0xFFFF, len(w) - 1
    elif p.op in (0x46, 0x58, 0x59, 0x5A):
        first, count = 0x21F9, 1
    else:
        return range(0)
    return range(first, first + count)


def scenes(skeleton):
    """Split a frame at its ring-level selects: (first runs, second runs, stray, next)."""
    out, scene = [], None
    for kind, x in skeleton:
        lo = words(x.body)[0] if kind == "pkt" and x.op == 0x62 and not x.skipped else None
        if lo == TILE0:
            scene = [[], [], [], None, 0]
            out.append(scene)
        elif scene is None:
            continue
        elif lo == TILE1 and scene[4] == 0:
            scene[4] = 1
        elif lo is not None:
            scene[3], scene = lo, None
        elif kind == "run":
            scene[scene[4]].append(x)
        elif x.op != 0x63 and not x.skipped and (x.op in SIDE or x.op in DRAWS or reg_writes(x)):
            scene[2].append(x)
    return out


def check_scene(scene):
    """The list of rules this scene breaks, and what it held."""
    first, second, stray, after, phase = scene
    bad, held = [], collections.Counter({"buffers": len(first)})
    if phase == 0:
        return ["no second run"], held
    if after == TILE2:
        bad.append("a third tile")
    if [r.addr for r in first] != [r.addr for r in second]:
        bad.append("the two runs execute different buffers")
    bad += ["ring-level %s inside the scene" % describe(p) for p in stray]
    columns = False
    # The driver splits a busy scene over several buffers, and the held-back constants are
    # applied once, after the last of them. So the registers are compared at the end of the
    # scene, and a difference in the middle of it counts when a draw both runs make sees it.
    deferred, end, want, differ = [], None, None, None
    for a, b in zip(first, second):
        if not (a.before and a.after and b.after):
            bad.append("%08X: no register file around the buffer" % a.addr)
            continue
        if [(p.va, p.header) for p in a.packets] != [(p.va, p.header) for p in b.packets]:
            bad.append("%08X: the runs walk different packets" % a.addr)
            continue
        regs = list(words(a.before))
        if differ is None:
            differ = {i for i, (x, y) in enumerate(zip(regs, words(b.before))) if x != y}
        for p, q in zip(a.packets, b.packets):
            if p.body != q.body and p.op != 0x60:
                bad.append("body changed: " + describe(p))
            if p.mem != q.mem and p.mem is not None and q.mem is not None:
                bad.append("constants in memory changed: " + describe(p))
            both = not p.skipped and not q.skipped
            if both and p.op in DRAWS:
                for i in sorted(differ - OWN):
                    bad.append("a draw sees another value in the second run: " + reg_name(i))
            if both and p.body == q.body:
                differ.difference_update(touched(p))
            elif not (p.skipped and q.skipped):
                differ.update(touched(p))
            # A register wait completes at once and may repeat; these may not.
            stores = p.op in (0x21, 0x3D, 0x3E, 0x45, 0x54, 0x5A, 0x64) or \
                (p.op in (0x46, 0x58, 0x59) and len(p.body) >= 12)
            if both and stores:
                bad.append("side effect in both runs: " + describe(p))
            if both and p.op == 0x3C and words(p.body)[0] & 0x10:
                bad.append("wait on memory in both runs: " + describe(p))
            if not p.skipped:
                w = reg_writes(p)
                if w:
                    regs[w[0]:w[0] + len(w[1])] = w[1]
                    columns |= w[0] <= BR < w[0] + len(w[1]) and regs[BR] == TILE0_BR
                if p.op in DRAWS:
                    br = BOTH_BR if regs[BR] == TILE0_BR else regs[BR]
                    x0, x1 = regs[TL] & 0x7FFF, br & 0x7FFF
                    if regs[MODE] & 7 == 6:
                        held["resolves"] += 1
                        if br != BOTH_BR:
                            bad.append("resolve outside the tile's scissor (%08X)" % br)
                    elif not regs[VTE] & 1:
                        held["tile rects"] += 1
                        if x1 <= 1280:
                            bad.append("tile rect clipped (%08X)" % br)
                    else:
                        held["draws"] += 1
                        if x1 == 640 or x1 <= x0:
                            bad.append("scene draw clipped at the tile's edge (%08X)" % br)
            elif not q.skipped:
                w = reg_writes(p)
                if p.op == 0x2D and w and w[1] and (
                        (w[0] >= OFFSET and w[0] + len(w[1]) - 1 <= BR) or
                        (w[0] == COPY_BASE and len(w[1]) == 1)):
                    held["deferred constants"] += 1
                    deferred.append(w)
                elif p.op in DRAWS and (regs[MODE] & 7 == 6 or not regs[VTE] & 1):
                    held["second tile's own resolves and rects"] += 1
                else:
                    bad.append("only the second tile runs: " + describe(p))
            if not (p.skipped and q.skipped) and p.op == 0x2B:
                held["inline shaders"] += 1
        end, want = list(words(a.after)), words(b.after)
    if end:
        # Skipping the second run leaves the first one's registers plus those constants.
        for at, values in deferred:
            end[at:at + len(values)] = values
        wrong = [i for i in range(len(end)) if end[i] != want[i]]
        if wrong:
            bad.append("%d registers left wrong after the scene, first %s" %
                       (len(wrong), reg_name(wrong[0])))
    if not columns:
        bad.append("the first tile never set its scissor to 0..640")
    return bad, held


def check(frame, skeleton):
    """Print one frame's verdict; return (tiled scenes, failed scenes)."""
    found = scenes(skeleton)
    if not found:
        print("frame %d: not tiled" % frame)
        return 0, 0
    failed = 0
    for n, scene in enumerate(found):
        bad, held = check_scene(scene)
        failed += bool(bad)
        print("frame %d scene %d: %s  %s" % (frame, n, "FAIL" if bad else "PASS",
                                             ", ".join("%d %s" % (v, k) for k, v in held.items())))
        for line, count in list(collections.Counter(bad).items())[:20]:
            print("    %s%s" % (line, "  (x%d)" % count if count > 1 else ""))
    return len(found), failed


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dump")
    ap.add_argument("--frames", type=int, default=0, help="stop after N frames")
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("--check", action="store_true", help="verdict only; see above")
    args = ap.parse_args()
    select, skeleton, current, last, seen = ~0 & (2**64 - 1), [], None, None, 0
    tiled = failed = 0
    for kind, x in read(args.dump):
        if kind == "reg":
            addr, after, regs = x
            if after:
                if current:
                    current.after = regs
                current = None
            else:
                # A walk held at a WAIT re-enters the same buffer on the next tick: that is
                # a resume, not a replay, and it carries on filling the same run.
                resumed = (skeleton and skeleton[-1][0] == "run" and
                           skeleton[-1][1].addr == addr and skeleton[-1][1].stalled)
                if resumed:
                    current = skeleton[-1][1]
                    current.stalled = False
                else:
                    current = Run(addr, select, regs)
                    current.stalled = False
                    skeleton.append(("run", current))
            continue
        if kind == "mem":
            if last is not None:
                last.mem = x
            continue
        p = last = x
        if not p.skipped and p.op in (0x62, 0x63) and p.body:
            v = words(p.body)[0]
            select = (select & 0xFFFFFFFF00000000) | v if p.op == 0x62 else \
                     (select & 0xFFFFFFFF) | (v << 32)
        if p.depth and current is not None:
            # The walk records a held WAIT once per tick; keep the last attempt only.
            if current.packets and current.packets[-1].va == p.va and p.op == 0x3C:
                current.packets.pop()
            current.packets.append(p)
            current.stalled = p.op == 0x3C
        elif p.depth == 0:
            if p.op in (0x37, 0x3F):
                pass
            else:
                skeleton.append(("pkt", p))
        if p.op == 0x64:
            if args.check:
                t, f = check(p.frame, skeleton)
                tiled, failed = tiled + t, failed + f
            else:
                report(p.frame, skeleton, args.verbose)
            skeleton, current = [], None
            seen += 1
            if args.frames and seen >= args.frames:
                break
    if args.check:
        print("%d frames, %d tiled scenes, %d failed" % (seen, tiled, failed))
        sys.exit(1 if failed else 0 if tiled else 2)


if __name__ == "__main__":
    main()
