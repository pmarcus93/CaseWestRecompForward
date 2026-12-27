#!/usr/bin/env python3
"""pm4_tile_replay_diff.py --check on made-up frames: one it must pass, and one per rule it
must fail. A verdict tool that cannot fail would turn "every dumped frame passes" into
nothing, and the real dumps are far too large to keep.

  python3 tools/pm4_tile_replay_diff_test.py
"""
import os
import struct
import subprocess
import sys
import tempfile

TOOL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pm4_tile_replay_diff.py")
N = 0x5000
T0, T1, ALL = 0x80000003, 0xC, 0xFFFFFFFF
COLUMNS = (0x00040080, 0, 0, 0x02D00280)          # window offset, scissor TL and BR
RIGHT = (0x00040080, 0x7D80, 0, 0x02D00280)


def hdr(op, n, predicated=False):
    return 3 << 30 | (n - 1) << 16 | op << 8 | int(predicated)


class Frame:
    """Writes the records CW_PM4_STREAM_DUMP would, running a register file as it goes."""

    def __init__(self):
        self.out, self.regs = [], [0] * N

    def packet(self, depth, va, op, body, skipped=False, predicated=False):
        self.out.append(b"PKT0" + struct.pack("<%dI" % (5 + len(body)), 7,
                                              depth | (0x100 if skipped else 0), va,
                                              hdr(op, len(body), predicated), len(body), *body))
        if op == 0x2D and not skipped:
            at = 0x2000 + (body[0] & 0x7FF)
            self.regs[at:at + len(body) - 1] = body[1:]

    def snapshot(self, addr, after):
        self.out.append(b"REG0" + struct.pack("<3I", addr, after, N) +
                        struct.pack("<%dI" % N, *self.regs))

    def buffer(self, addr, select, packets):
        self.snapshot(addr, 0)
        for i, (tiles, op, body) in enumerate(packets):
            self.packet(1, addr + i * 64, op, body, not (tiles & select & 0xF), tiles != 0xF)
        self.snapshot(addr, 1)


def reg(index, value):
    return (0x2D, (0x00040000 | (index - 0x2000), value))


def scene(first=COLUMNS, extra=(), selects=(T0, T1, ALL), second=None, last=(), split=0):
    """One frame. `extra` packets go in before the resolves and `last` ones after them;
    (tiles, op, body), tiles as bins. `split` = the packets in the first of two buffers."""
    draw = (0x22, (0, 0x00030004))
    packets = [(3, 0x2D, first), (0xC, 0x2D, RIGHT),
               (0xF, *reg(0x2206, 0x43F)), (0xF, *reg(0x2208, 4)), (0xF, *draw), (0xF, *draw),
               *extra,
               (3, 0x2D, first), (0xC, 0x2D, RIGHT),
               (0xF, *reg(0x2208, 6)), (3, *reg(0x2319, 0x1000)), (0xC, *reg(0x2319, 0x1080)),
               (3, *draw), (0xC, *draw), (0xF, *reg(0x2208, 4)), *last]
    f = Frame()
    for i, select in enumerate(selects):
        f.packet(0, 0x100 + i * 8, 0x62, (select,))
        if select != ALL:
            run = packets if i == 0 or second is None else second(packets)
            if split:
                f.buffer(0xA0000, select, run[:split])
                f.buffer(0xB0000, select, run[split:])
            else:
                f.buffer(0xA0000, select, run)
    f.packet(0, 0x200, 0x64, (0,))
    return b"".join(f.out)


def verdict(data):
    with tempfile.NamedTemporaryFile(suffix=".bin") as t:
        t.write(data)
        t.flush()
        p = subprocess.run([sys.executable, TOOL, t.name, "--check"], capture_output=True, text=True)
        return p.returncode, p.stdout + p.stderr


DRAW = (0x22, (0, 0x00030004))
CASES = [
    ("a plain two-column scene", scene(), 0, "PASS"),
    ("a frame with no tiling", scene(selects=(ALL,)), 2, "not tiled"),
    ("a full-width tile rect", scene(extra=[(0xF, *reg(0x2206, 0x300)),
                                            (0xF, *reg(0x2082, 0x20002000)), (0xF, *DRAW),
                                            (0xF, *reg(0x2206, 0x43F))]), 0, "1 tile rects"),
    ("three bands", scene(first=(0x00040080, 0, 0, 0x00F00500)), 1, "never set its scissor"),
    ("a third tile", scene(selects=(T0, T1, 0x30, ALL)), 1, "a third tile"),
    ("no second run", scene(selects=(T0, ALL)), 1, "no second run"),
    ("a draw cut at column 640", scene(extra=[(3, *reg(0x2082, 0x02580280)), (0xF, *DRAW)]), 1,
     "clipped at the tile's edge"),
    ("a tile rect that stops at 1280", scene(extra=[(0xF, *reg(0x2206, 0x300)), (0xF, *DRAW)]), 1,
     "tile rect clipped"),
    ("geometry of the right tile alone", scene(extra=[(0xC, *DRAW)]), 1, "only the second tile"),
    ("a state change of the right tile alone", scene(extra=[(0xC, *reg(0x2200, 7))]), 1,
     "only the second tile"),
    ("a store in both runs", scene(extra=[(0xF, 0x58, (0, 0x5000, 1))]), 1, "side effect"),
    ("a wait on memory in both runs", scene(extra=[(0xF, 0x3C, (0x13, 0x5000, 1, 1))]), 1,
     "wait on memory"),
    ("a body that changed", scene(second=lambda p: p[:4] + [(0xF, 0x22, (0, 0x00090004))] + p[5:]),
     1, "body changed"),
    ("a scene split over two buffers", scene(split=5), 0, "2 buffers"),
    # Set after the first draws, so the second run starts with the value and the first did not.
    ("a value the first draws did not see", scene(extra=[(0xF, *reg(0x2200, 7))]), 1,
     "a draw sees another value"),
    ("the same, set in the second of two buffers", scene(extra=[(0xF, *reg(0x2200, 7))], split=5),
     1, "a draw sees another value"),
    # Both runs reset the window at the end; applying the held-back one afterwards undoes it.
    ("a held-back constant that is overwritten", scene(last=[(0xF, *reg(0x2080, 0))], split=5), 1,
     "left wrong after the scene"),
]


def main():
    failed = 0
    for name, data, code, text in CASES:
        got, out = verdict(data)
        ok = got == code and text in out
        failed += not ok
        print("%s  %s" % ("ok  " if ok else "FAIL", name))
        if not ok:
            print("     wanted exit %d and %r, got %d:\n%s" % (code, text, got, out))
    print("%d of %d passed" % (len(CASES) - failed, len(CASES)))
    sys.exit(bool(failed))


if __name__ == "__main__":
    main()
