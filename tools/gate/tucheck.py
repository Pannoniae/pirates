"""The per-function gate: compile one translation unit with the original compiler and compare
each function in it with the original function it claims to be.

    python tools/gate/tucheck.py <file.cpp> [--claims FILE] [--diff SYMBOLPART] [-I dir ...]

The game was built /GL, and a /GL object holds no machine code until the whole program is
linked, so a single file cannot be compiled the way the original was. It is compiled here with
the same compiler and optimisation but without /GL (cl 13.10 /O2 /Gy /MD /GR-): the code is
what the compiler makes of the source alone, before whole-program inlining and private calling
conventions. Against the original function this is a structural comparison, not a byte one.

Per function (a claim: decorated symbol -> rva in the target, in the claims file):

    sim      similarity of the two instruction streams with every address field masked
             (tools/map/fnmap.py's signature); 1.000 means the same instructions
    ins      instruction counts, ours / original
    calls    callees only the original has (-) and only ours has (+), by name
    consts   immediate constants only one side has
    globals  named globals only one side refers to

    verdict  identical   sim == 1
             match       no difference in calls, constants or globals
             open        anything else

Output: the table on stdout and results/gate/<file stem>.tsv. --diff prints both instruction
streams of one function side by side.
"""
import collections, difflib, os, re, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'pirlib'))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'toolchain'))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'map'))
import paths, vc71, fnmap
import capstone
from capstone import x86 as cx

CFLAGS = ['/nologo', '/c', '/O2', '/Gy', '/MD', '/GR-', '/W3', '/DWIN32', '/DNDEBUG', '/D_WINDOWS', '/D_DX9']


def short(name):
    """A decorated or namespaced name -> the part two tools can agree on."""
    n = name
    if n.startswith('__imp_'):
        n = n[6:]
    if n.startswith('?'):
        m = re.match(r'\?+([^@?]+)@(?:([^@]+)@)?', n)
        if m:
            return m.group(1)
    n = n.split('::')[-1]
    n = re.split(r'[.\[]', n)[0]                      # g_player.crew, g_ships[3] -> the global
    n = n.lstrip('_')
    return n.split('@')[0]


class Names(dict):
    """rva -> name, plus the defined data items for addresses inside one."""

    def __init__(self):
        dict.__init__(self)
        self.items = []

    def inside(self, rva):
        import bisect
        i = bisect.bisect_right(self.items, (rva, 1 << 40, '')) - 1
        if i >= 0:
            a, n, nm = self.items[i]
            if a <= rva < a + n and not nm.startswith(('DAT_', 'PTR_', 's_')):
                return nm
        return None

    def offset(self, rva):
        """How far rva is into the named data item that holds it (0 when it is a symbol of its own)."""
        import bisect
        i = bisect.bisect_right(self.items, (rva, 1 << 40, '')) - 1
        if i >= 0:
            a, n, nm = self.items[i]
            if a <= rva < a + n:
                return rva - a
        return 0


def gkey(name, off):
    """A global and the fixed offset into it: which field, not only which variable."""
    return '%s+%x' % (name, off) if off else name


class Obj:
    """The code of an i386 COFF object: per function, bytes and relocations with symbol names."""

    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        mach, nsec, _ts, symptr, nsym, _optsz, _ch = struct.unpack_from('<HHIIIHH', d, 0)
        assert mach == 0x14c, 'not an i386 object (a /GL object has no code)'
        strtab = symptr + 18 * nsym
        self.syms = []
        i = 0
        while i < nsym:
            e = symptr + 18 * i
            raw = d[e:e + 8]
            value, sec, typ, cls, naux = struct.unpack_from('<IhHBB', d, e + 8)
            if raw[:4] == b'\0\0\0\0':
                so = strtab + struct.unpack_from('<I', raw, 4)[0]
                nm = d[so:d.index(b'\0', so)]
            else:
                nm = raw.rstrip(b'\0')
            self.syms.append((nm.decode('latin1'), value, sec, typ, cls))
            for _ in range(naux):
                self.syms.append(None)
            i += 1 + naux
        self.funcs = {}
        self.static = set()                           # file-local functions: helpers, no claim expected
        for s in range(nsec):
            h = 20 + 40 * s
            _vsz, _va, rawsz, rawptr, relptr, _ln, nrel, _nln, chars = struct.unpack_from('<IIIIIIHHI', d, h + 8)
            if not chars & 0x20 or rawsz == 0:
                continue
            data = d[rawptr:rawptr + rawsz]
            rel = {}
            for r in range(nrel):
                off, si, typ = struct.unpack_from('<IIH', d, relptr + 10 * r)
                rel[off] = (self.syms[si][0], typ)
            here = sorted((v, n) for (n, v, sec, typ, cls) in (x for x in self.syms if x)
                          if sec == s + 1 and typ == 0x20)
            self.static.update(n for (n, v, sec, typ, cls) in (x for x in self.syms if x)
                               if sec == s + 1 and typ == 0x20 and cls == 3)
            for k, (v, n) in enumerate(here):
                end = here[k + 1][0] if k + 1 < len(here) else rawsz
                self.funcs[n] = (data[v:end], {o - v: x for o, x in rel.items() if v <= o < end})


def stream(code, rel, md):
    """-> [(masked bytes, text)], callee names, constants, global names for our function."""
    toks, calls, consts, globs = [], collections.Counter(), collections.Counter(), collections.Counter()
    p = 0
    for ins in md.disasm(code, 0):
        raw = bytearray(ins.bytes)
        text = '%s %s' % (ins.mnemonic, ins.op_str)
        hit = False
        for o in range(len(raw)):
            r = rel.get(ins.address + o)
            if r:
                addend = struct.unpack_from('<i', bytes(raw[o:o + 4]).ljust(4, b'\0'))[0]
                raw[o:o + 4] = b'\0\0\0\0'
                hit = True
                name, typ = r
                if typ == 0x14 and ins.mnemonic in ('call', 'jmp'):
                    calls[short(name)] += 1
                    text = '%s %s' % (ins.mnemonic, short(name))
                elif ins.mnemonic == 'call':
                    calls[short(name)] += 1
                    text = 'call [%s]' % short(name)
                elif not name.startswith(('$', '__real', '??_C')):
                    globs[gkey(short(name), addend)] += 1
                    text += ' ; ' + gkey(short(name), addend)
        if not hit:
            for op in ins.operands:
                if op.type == cx.X86_OP_IMM and ins.mnemonic not in ('call', 'jmp') and not ins.mnemonic.startswith('j') \
                        and not ins.op_str.startswith('esp'):      # stack clean-up after a call: the convention, not the code
                    consts[op.imm & 0xffffffff] += 1
        toks.append((bytes(raw), text))
    while toks and toks[-1][0] in fnmap.PAD:
        toks.pop()
    return toks, calls, consts, globs


def original(im, rva, names, md):
    f = im.fns.get(rva)
    if f is None:
        return None
    toks, calls, consts, globs = [], collections.Counter(), collections.Counter(), collections.Counter()
    p = rva
    for tok in f.toks:
        if tok[:1] in (b'T', b'R') and len(tok) == 5:
            toks.append((tok, 'table'))
            continue
        d = im.decode(p)
        ins = next(md.disasm(im.text[p - im.lo:p - im.lo + 16], im.base + p, 1))
        text = '%s %s' % (ins.mnemonic, ins.op_str)
        refs = d[2]
        ext = [(k, v) for k, v, _ in refs if not (f.s <= v < f.e)]
        for k, v in ext:
            nm = names.get(v)
            if nm is None or nm.startswith(('DAT_', 'PTR_')):
                nm = names.inside(v) or nm            # an address inside a named array or struct
            if k == 'c':
                calls[short(nm) if nm else '%x' % v] += 1
                text = '%s %s' % (ins.mnemonic, short(nm) if nm else '%x' % v)
            elif ins.mnemonic == 'call':
                calls[short(nm) if nm else '%x' % v] += 1
                text = 'call [%s]' % (short(nm) if nm else '%x' % v)
            elif nm and not nm.startswith(('DAT_', 'PTR_', 's_', 'FLOAT_', 'DOUBLE_', 'u_', 'LAB_', 'switchD')):
                globs[gkey(short(nm), names.offset(v))] += 1
                text += ' ; ' + gkey(short(nm), names.offset(v))
        if not ext:
            for op in ins.operands:
                if op.type == cx.X86_OP_IMM and ins.mnemonic not in ('call', 'jmp') and not ins.mnemonic.startswith('j') \
                        and not ins.op_str.startswith('esp'):      # stack clean-up after a call: the convention, not the code
                    consts[op.imm & 0xffffffff] += 1
        toks.append((tok, text))
        p += d[0]
    return toks, calls, consts, globs


def delta(a, b):
    """ours a, original b -> '-x +y' text of what differs."""
    out = []
    for k in sorted((b - a), key=str):
        out.append('-%s' % (('%#x' % k) if isinstance(k, int) else k))
    for k in sorted((a - b), key=str):
        out.append('+%s' % (('%#x' % k) if isinstance(k, int) else k))
    return ' '.join(out)


def main():
    args = sys.argv[1:]
    incs, claims_path, diff = [], None, None
    files = []
    i = 0
    while i < len(args):
        a = args[i]
        if a == '-I':
            incs.append(args[i + 1]); i += 2
        elif a == '--claims':
            claims_path = args[i + 1]; i += 2
        elif a == '--diff':
            diff = args[i + 1]; i += 2
        else:
            files.append(a); i += 1
    if len(files) != 1:
        sys.exit(__doc__)
    src = os.path.abspath(files[0])
    stem = os.path.splitext(os.path.basename(src))[0]
    if claims_path is None:                           # a table beside the source (tests/pilot), else the tree's
        claims_path = os.path.join(os.path.dirname(src), 'claims.tsv')
        if not os.path.exists(claims_path):
            claims_path = os.path.join(paths.ROOT, 'checks', 'claims', stem + '.tsv')   # one table per source file
    claims = {}
    if os.path.exists(claims_path):
        for line in open(claims_path, encoding='utf-8'):
            if not line.startswith('#') and line.strip():
                r = line.rstrip('\n').split('\t')
                claims[r[0]] = int(r[1], 16)

    out = os.path.join(paths.BUILD, 'gate')
    os.makedirs(out, exist_ok=True)
    obj = os.path.join(out, stem + '.obj')
    inc = ['/I' + os.path.abspath(p) for p in incs] + ['/I' + os.path.join(paths.BUILD, 'idb'), '/I' + paths.SRC]
    r = vc71.run(['cl'] + CFLAGS + inc + ['/Fo' + obj, src], cwd=out, check=False, capture=True)
    msgs = [l for l in r.stdout.splitlines() if ': error' in l or ': warning' in l]
    for l in msgs:
        print(l)
    if r.returncode:
        sys.exit('cl failed')

    o = Obj(obj)
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    im = fnmap.Image(paths.TARGET)
    im.build()
    names = Names()
    for line in open(os.path.join(paths.FACTS, 'symbols.tsv'), encoding='utf-8', errors='replace'):
        r = line.rstrip('\n').split('\t')
        if not line.startswith('#') and len(r) >= 3:
            rva = int(r[0], 16)
            if rva not in names or names[rva].startswith(('FUN_', 'DAT_', 'LAB_', '?')):
                names[rva] = r[2]
    for line in open(os.path.join(paths.FACTS, 'data.tsv'), encoding='utf-8', errors='replace'):
        r = line.rstrip('\n').split('\t')
        if not line.startswith('#') and len(r) >= 4 and r[3] and int(r[1], 16) > 1:
            names.items.append((int(r[0], 16), int(r[1], 16), r[3]))
    names.items.sort()

    rows = []
    for sym in sorted(o.funcs):
        code, rel = o.funcs[sym]
        if sym not in claims:
            if sym not in o.static:
                rows.append((sym, None, 'unclaimed', '', '', '', '', ''))
            continue
        rva = claims[sym]
        ours = stream(code, rel, md)
        orig = original(im, rva, names, md)
        if orig is None:
            rows.append((sym, rva, 'no function at rva', '', '', '', '', ''))
            continue
        ta, tb = [t for t, _ in ours[0]], [t for t, _ in orig[0]]
        sim = 1.0 if ta == tb else difflib.SequenceMatcher(None, ta, tb, autojunk=False).ratio()
        dc, dk, dg = delta(ours[1], orig[1]), delta(ours[2], orig[2]), delta(ours[3], orig[3])
        verdict = 'identical' if sim == 1.0 else ('match' if not (dc or dk or dg) else 'open')
        rows.append((sym, rva, verdict, '%.3f' % sim, '%d/%d' % (len(ta), len(tb)), dc, dk, dg))
        if diff and diff in sym:
            xa, xb = [x for _, x in ours[0]], [x for _, x in orig[0]]
            m = difflib.SequenceMatcher(None, ta, tb, autojunk=False)
            print('--- %s: ours | original %x' % (sym, rva))
            for tag, i1, i2, j1, j2 in m.get_opcodes():
                n = max(i2 - i1, j2 - j1)
                for k in range(n):
                    l = xa[i1 + k] if i1 + k < i2 else ''
                    rgt = xb[j1 + k] if j1 + k < j2 else ''
                    print('  %s %-44s | %s' % (' ' if tag == 'equal' else '!', l[:44], rgt))

    res = os.path.join(paths.RESULTS, 'gate')
    os.makedirs(res, exist_ok=True)
    with open(os.path.join(res, stem + '.tsv'), 'w', encoding='utf-8', newline='\n') as f:
        f.write('#symbol\trva\tverdict\tsim\tins\tcalls\tconsts\tglobals\n')
        for r in rows:
            f.write('\t'.join('%x' % x if isinstance(x, int) else (x or '') for x in r) + '\n')
    print('%-44s %-7s %-9s %-6s %-8s %s' % ('symbol', 'rva', 'verdict', 'sim', 'ins', 'calls / consts / globals'))
    for sym, rva, verdict, sim, ins, dc, dk, dg in rows:
        print('%-44s %-7s %-9s %-6s %-8s %s' % (sym[:44], ('%x' % rva) if rva is not None else '', verdict, sim, ins,
                                                 ' / '.join(x for x in (dc, dk, dg) if x)))
    c = collections.Counter(r[2] for r in rows)
    print(', '.join('%s %d' % kv for kv in c.most_common()))


if __name__ == '__main__':
    main()
