"""Compare the sailing scenario frame by frame: the plain-data globals after each frame's logic (MoveShip(0),
UpdateWorldShips) in the original (dump.py's REC_POST_LOGIC records) and in ours (tests/logic/sailing.cpp's
post_logic.bin), and the random state after it.

    python tools/oracle/compare_sailing.py <seed> [--script calm|left|right|sails] [--max 20] [--frames N]

Prints the first frame that differs and its differences by global and field (and the same for a few frames after
it with --frames). Exit 0 when every frame matches.
"""
import argparse
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.dirname(HERE))
import layouts  # noqa: E402
import state_globals  # noqa: E402
from pirlib import paths  # noqa: E402

REC_POST_LOGIC = -3


def read_original(path):
    """{frame: (rng, runs)} of the REC_POST_LOGIC records (runs: differences from the start image)."""
    out = {}
    data = open(path, 'rb').read()
    at = 0
    while at < len(data):
        kind, frame, _eax, _st0, rng, count = struct.unpack_from('<iiIdIi', data, at)
        at += 28
        runs = []
        for _ in range(count):
            rva, length = struct.unpack_from('<Ii', data, at)
            runs.append((rva, data[at + 8:at + 8 + length]))
            at += 8 + length
        if kind == REC_POST_LOGIC:
            out[frame] = (rng, runs)
    return out


def read_ours(path):
    out = {}
    data = open(path, 'rb').read()
    at = 0
    while at < len(data):
        frame, count, rng = struct.unpack_from('<iiI', data, at)
        at += 12
        runs = []
        for _ in range(count):
            rva, length = struct.unpack_from('<Ii', data, at)
            runs.append((rva, data[at + 8:at + 8 + length]))
            at += 8 + length
        out[frame] = (rng, runs)
    return out


def global_types():
    """name -> the type of its extern."""
    types = {}
    import glob
    for h in [os.path.join(paths.SRC, 'game', 'GameGlobals.h')] + sorted(glob.glob(os.path.join(paths.SRC, '*', '*.h'))):
        for line in open(h, encoding='utf-8', errors='replace'):
            m = state_globals.DECL.match(line)
            if m and m.group(2) not in types:
                types[m.group(2)] = re.sub(r'^(enum|struct) ', '', m.group(1).strip())
    return types


def fields_of(typ):
    """[(name, offset, format)] of one element, and the element's size."""
    if typ in layouts.SCALARS or typ in ('unsigned int', 'unsigned short', 'unsigned char', 'signed char'):
        f = layouts.SCALARS.get(typ, {'unsigned int': 'I', 'unsigned short': 'H', 'unsigned char': 'B',
                                      'signed char': 'b'}.get(typ))
        return [('', 0, f)], struct.calcsize('<' + f)
    try:
        lay = layouts.layout(typ)
    except Exception:
        return [('', 0, 'i')], 4
    out, offset = [], 0
    for name, f, n in lay:
        size = layouts._size(f) if f != 'x' else 1
        if f == 'x':
            offset += n
            continue
        for k in range(n):
            out.append((name if n == 1 else '%s[%d]' % (name, k), offset, f))
            offset += size
    return out, offset


def apply(image, base, runs):
    img = bytearray(image)
    for rva, data in runs:
        img[rva - base:rva - base + len(data)] = data
    return img


def describe(name, typ, off, raw_a, raw_b, cache):
    if typ not in cache:
        cache[typ] = fields_of(typ)
    fields, es = cache[typ]
    index, inner = divmod(off, es) if es else (0, off)
    for fname, fo, f in fields:
        sz = struct.calcsize('<' + f)
        if fo <= inner < fo + sz:
            start = index * es + fo
            va = struct.unpack_from('<' + f, raw_a, start)[0]
            vb = struct.unpack_from('<' + f, raw_b, start)[0]
            label = name + ('[%d]' % index if len(raw_a) > es else '') + ('.' + fname if fname else '')
            return label, start + sz, va, vb
    return '%s+%#x' % (name, off), off + 1, raw_a[off], raw_b[off]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('seed', type=int)
    ap.add_argument('--script', default='calm')
    ap.add_argument('--max', type=int, default=20)
    ap.add_argument('--frames', type=int, default=1, help='differing frames to print')
    a = ap.parse_args()
    scenario = 'sailing' + ('' if a.script == 'calm' else '.' + a.script)
    root = os.path.join(paths.BUILD, 'oracle', scenario, str(a.seed))
    raw = open(os.path.join(root, 'original', 'start', '_data.bin'), 'rb').read()
    base = struct.unpack_from('<I', raw)[0]
    image0 = raw[4:]
    orig = read_original(os.path.join(root, 'original', 'sailing_calls.bin'))
    ours = read_ours(os.path.join(root, 'ours', 'post_logic.bin'))
    globs = []
    for line in open(os.path.join(root, 'ours', 'globals.tsv')):
        n, rva, size = line.split('\t')
        globs.append((n, int(rva, 16), int(size)))
    types = global_types()
    cache = {}
    shown = 0
    first = None
    frames = sorted(set(orig) | set(ours))
    for frame in frames:
        if frame not in orig or frame not in ours:
            print('frame %d: logic ran on one side only (%s)' % (frame, 'original' if frame in orig else 'ours'))
            first = first or frame
            shown += 1
            if shown >= a.frames:
                break
            continue
        ia = apply(image0, base, orig[frame][1])
        ib = apply(image0, base, ours[frame][1])
        lines = []
        for n, rva, size in globs:
            lo = rva - base
            if lo < 0 or lo + size > len(ia):
                continue
            ra, rb = bytes(ia[lo:lo + size]), bytes(ib[lo:lo + size])
            if ra == rb:
                continue
            off = 0
            while off < size:
                if ra[off] == rb[off]:
                    off += 1
                    continue
                label, end, va, vb = describe(n, types.get(n, 'int'), off, ra, rb, cache)
                lines.append('  %-48s original %-14r ours %r' % (label, va, vb))
                off = max(end, off + 1)
        rng_differs = orig[frame][0] != ours[frame][0]
        if lines or rng_differs:
            first = first or frame
            print('frame %d: %d fields differ%s' % (frame, len(lines),
                                                   ', random state %08x vs %08x' % (orig[frame][0], ours[frame][0])
                                                   if rng_differs else ''))
            for l in lines[:a.max]:
                print(l)
            shown += 1
            if shown >= a.frames:
                break
    if first is None:
        print('%s seed %d: %d frames, identical' % (scenario, a.seed, len(frames)))
        sys.exit(0)
    sys.exit(1)


if __name__ == '__main__':
    main()
