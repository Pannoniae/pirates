"""Evidence for translation-unit boundaries in the game band, and a partition built from it. No size rule.

What ties functions into one original source file (measured, NOTES 2026-11-12: strings follow code order at
rank correlation 0.98, so image order is source order; file statics sit in per-file blocks):

    statics   a run of neighbouring globals in .data / .bss whose users are all within SPAN functions of each
              other is one file's static data; the functions from its first user to its last are in that file
    classes   the functions only one vtable holds (its own virtuals, not inherited ones) and the functions that
              store that vtable (constructors, destructor) are one class, hence one file
    helpers   a function called from exactly one other function, close by, is a static helper of its caller

Each is a span of functions in address order that a file boundary cannot cut. A boundary is a gap that no span
covers. Units are the pieces between boundaries, whatever their size.

Output: build/plan/units.tsv, functions.tsv (the same tables tools/plan/units.py wrote, which this replaces) and
build/plan/spans.tsv (kind, first function, last function, what). With --report, only the numbers.

Usage: python tools/plan/partition.py [--report] [--span N]
"""
import collections, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'pirlib'))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'map'))
import paths, fnmap


def main():
    SPAN = int(sys.argv[sys.argv.index('--span') + 1]) if '--span' in sys.argv else 40
    im = fnmap.Image(paths.TARGET)
    im.build()
    pe, base = im.pe, im.pe.imagebase
    owners, names = {}, {}
    for line in open(os.path.join(paths.LIBMATCH, 'owners.tsv'), encoding='utf-8', errors='replace'):
        if not line.startswith('#'):
            r = line.rstrip('\n').split('\t')
            owners[int(r[0], 16)] = r[2]
            names[int(r[0], 16)] = r[3]
    lib = {e for e, o in owners.items() if o not in ('unclaimed', 'thunk')}
    allf = sorted(owners)
    band = next(allf[i] for i in range(len(allf) - 40)
                if allf[i] in lib and sum(1 for x in allf[i:i + 40] if x in lib) >= 36)
    fns = [s for s in im.order if s < band and owners.get(s, 'unclaimed') == 'unclaimed' and im.fns[s].toks]
    idx = {s: i for i, s in enumerate(fns)}
    size = {s: im.fns[s].size for s in fns}
    secs = {s.name: s for s in pe.secs}
    rd, da = secs['.rdata'], secs['.data']

    users = collections.defaultdict(set)
    callers = collections.defaultdict(set)
    for s in fns:
        for k, v in im.fns[s].refs:
            if k == 'a':
                users[v].add(idx[s])
            elif v in idx:
                callers[v].add(idx[s])

    spans = []                                        # (lo, hi, kind, what)
    # statics: neighbouring data whose users stay within SPAN of each other
    data = sorted(v for v in users if da.va <= v < da.va + da.vsize)
    run = []

    def flush():
        if len(run) >= 2:
            lo = min(min(users[v]) for v in run)
            hi = max(max(users[v]) for v in run)
            if hi > lo:
                spans.append((lo, hi, 'statics', '%x..%x (%d items)' % (run[0], run[-1], len(run))))
    for v in data:
        u = users[v]
        if max(u) - min(u) > SPAN:
            flush()
            run = []
            continue
        if run:
            lo = min(min(users[x]) for x in run)
            hi = max(max(users[x]) for x in run)
            if min(u) > hi + SPAN // 4 or max(u) < lo - SPAN // 4 or v - run[-1] > 0x400:
                flush()
                run = []
        run.append(v)
    flush()

    # classes: a vtable's own functions and what stores it
    starts = set(im.order)
    slot_of = collections.defaultdict(set)
    vts = []
    for a in sorted(v for v in users if rd.va <= v < rd.va + rd.vsize):
        slots, q = [], a
        while True:
            t = pe.u32(q) - base
            if t in starts and (q == a or q not in users):
                slots.append(t)
                q += 4
            else:
                break
        if len(slots) >= 2:
            vts.append((a, slots))
            for t in slots:
                slot_of[t].add(a)
    for a, slots in vts:
        own = [idx[t] for t in slots if t in idx and len(slot_of[t]) == 1]
        ctor = [i for i in users[a] if True]
        mem = sorted(set(own) | {i for i in ctor if own and min(own) - SPAN <= i <= max(own) + SPAN})
        if len(mem) >= 2 and mem[-1] - mem[0] <= 4 * SPAN:
            spans.append((mem[0], mem[-1], 'class', 'vtable %x (%d own slots)' % (a, len(own))))

    # helpers: one caller, nearby
    for t, cs in callers.items():
        if len(cs) == 1:
            c = next(iter(cs))
            i = idx[t]
            if c != i and abs(c - i) <= SPAN:
                spans.append((min(c, i), max(c, i), 'helper', '%s <- %s' % (names.get(t, ''), names.get(fns[c], ''))))

    cover = [0] * (len(fns) + 1)
    for lo, hi, _, _ in spans:
        cover[lo + 1] += 1
        cover[hi + 1] -= 1
    acc, cuts = 0, []
    for i in range(1, len(fns)):
        acc += cover[i]
        if acc == 0:
            cuts.append(i)
    bounds = [0] + cuts + [len(fns)]
    units = [fns[a:b] for a, b in zip(bounds, bounds[1:])]
    sz = sorted(sum(size[s] for s in u) for u in units)
    kinds = collections.Counter(k for _, _, k, _ in spans)
    print('game functions %d; spans: %s (window %d)' % (len(fns), ', '.join('%s %d' % kv for kv in kinds.items()), SPAN))
    print('boundaries %d -> units %d' % (len(cuts), len(units)))
    q = lambda p: sz[min(len(sz) - 1, int(len(sz) * p))]
    print('unit bytes: min %d, 25%% %d, median %d, 75%% %d, 90%% %d, max %d' % (sz[0], q(.25), q(.5), q(.75), q(.9), sz[-1]))
    print('single-function units %d; units over 20 KB %d, over 40 KB %d' % (sum(1 for u in units if len(u) == 1),
          sum(1 for x in sz if x > 20000), sum(1 for x in sz if x > 40000)))

    # the one file the image names
    def refs_str(s, needle):
        for k, v in im.fns[s].refs:
            if k == 'a' and rd.va <= v < rd.va + rd.vsize:
                f = pe.r2f(v)
                if f is not None and needle in pe.d[f:f + 60]:
                    return True
        return False
    unit_of = {s: n for n, u in enumerate(units) for s in u}
    for needle in (b'FLandscape', b'FxWidget', b'FFont', b'FAnimation', b'FEntity'):
        hit = sorted({unit_of[s] for s in fns if refs_str(s, needle)})
        print('  functions naming %-11s are in units %s' % (needle.decode(), hit))
    if '--report' in sys.argv:
        return
    out = os.path.join(paths.BUILD, 'plan')
    with open(os.path.join(out, 'spans.tsv'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('#kind\tfirst\tlast\twhat\n')
        for lo, hi, k, w in sorted(spans):
            f.write('%s\t%x\t%x\t%s\n' % (k, fns[lo], fns[hi], w))
    with open(os.path.join(out, 'functions.tsv'), 'w', encoding='utf-8', newline='\n') as f, \
            open(os.path.join(out, 'units.tsv'), 'w', encoding='utf-8', newline='\n') as g:
        f.write('#rva\tsize\tunit\tname\n')
        g.write('#unit\tstart\tend\tbytes\tfunctions\tnames\n')
        for n, u in enumerate(units):
            uid = 't%03d' % n
            for s in u:
                f.write('%x\t%d\t%s\t%s\n' % (s, size[s], uid, names.get(s, '')))
            nm = [names[s] for s in u if s in names and not names[s].startswith(('FUN_', 'thunk_', 'sub_'))]
            g.write('%s\t%x\t%x\t%d\t%d\t%s\n' % (uid, u[0], im.fns[u[-1]].e, sum(size[s] for s in u), len(u), ' '.join(nm[:25])))
    print('-> %s' % out)


if __name__ == '__main__':
    main()
