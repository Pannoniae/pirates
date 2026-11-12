"""Write what a worker needs for each unit (tools/plan/units.py), in one pass over the Ghidra project.

For every unit in build/plan/functions.tsv, build/prep/<unit>/ gets:

    functions.tsv   rva, size, name, prototype, callers, callees of each function, in address order
    decomp.c        the decompiler's C for every function, each under a header comment with its rva,
                    size, IDA's comment, callers and callees
    asm.txt         the disassembly of every function, with the names of what each instruction refers to
    callees.h       declarations (as the project knows them) of every function the unit calls that is
                    not in the unit, and of every named global it touches: what exists outside it

Workers never open Ghidra (one process at a time can); this is their view of the original.

Usage: python tools/plan/prep.py [unit ...]        default: every unit
"""
import collections, os, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'pirlib'))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'ghidra'))
import paths
from gproj import open_pirates


def main():
    want = set(a for a in sys.argv[1:] if not a.startswith('--'))
    plan = os.path.join(paths.BUILD, 'plan', 'functions.tsv')
    units = collections.OrderedDict()
    for line in open(plan, encoding='utf-8'):
        if not line.startswith('#'):
            rva, size, unit, name = line.rstrip('\n').split('\t')
            if not want or unit in want:
                units.setdefault(unit, []).append(int(rva, 16))
    unit_of = {}
    for line in open(plan, encoding='utf-8'):
        if not line.startswith('#'):
            r = line.rstrip('\n').split('\t')
            unit_of[int(r[0], 16)] = r[2]
    out = os.path.join(paths.BUILD, 'prep')
    t0 = time.time()
    with open_pirates() as (project, prog):
        from ghidra.app.decompiler import DecompInterface, DecompileOptions
        from ghidra.util.task import ConsoleTaskMonitor

        base = int(prog.getImageBase().getOffset())
        space = prog.getAddressFactory().getDefaultAddressSpace()
        fm = prog.getFunctionManager()
        listing = prog.getListing()
        refmgr = prog.getReferenceManager()
        symtab = prog.getSymbolTable()
        mon = ConsoleTaskMonitor()
        di = DecompInterface()
        di.setOptions(DecompileOptions())
        di.openProgram(prog)

        def rva_of(a):
            return int(a.getOffset()) - base

        def label(fn):
            r = rva_of(fn.getEntryPoint())
            u = unit_of.get(r)
            return '%s@%x%s' % (fn.getName(True), r, ('[%s]' % u) if u else '')

        n_fail = 0
        for unit, rvas in units.items():
            d = os.path.join(out, unit)
            os.makedirs(d, exist_ok=True)
            inside = set(rvas)
            ext_fns, ext_data = {}, {}
            with open(os.path.join(d, 'functions.tsv'), 'w', encoding='utf-8', newline='\n') as ft, \
                    open(os.path.join(d, 'decomp.c'), 'w', encoding='utf-8', newline='\n') as fc, \
                    open(os.path.join(d, 'asm.txt'), 'w', encoding='utf-8', newline='\n') as fa:
                ft.write('#rva\tsize\tname\tprototype\tcallers\tcallees\n')
                for rva in rvas:
                    fn = fm.getFunctionAt(space.getAddress(base + rva))
                    if fn is None:
                        ft.write('%x\t0\t(no function in the project)\t\t\t\n' % rva)
                        n_fail += 1
                        continue
                    callers = sorted({label(c) for c in fn.getCallingFunctions(mon)})
                    called = list(fn.getCalledFunctions(mon))
                    callees = sorted({label(c) for c in called})
                    for c in called:
                        r = rva_of(c.getEntryPoint())
                        if r not in inside:
                            ext_fns[r] = c
                    proto = str(fn.getPrototypeString(True, True))
                    size = int(fn.getBody().getNumAddresses())
                    ft.write('%x\t%d\t%s\t%s\t%s\t%s\n' % (rva, size, fn.getName(True), proto,
                                                           ' '.join(callers), ' '.join(callees)))
                    head = ['// ===== %s  rva %x  size %d' % (fn.getName(True), rva, size)]
                    if fn.getComment():
                        head += ['// ' + l for l in str(fn.getComment()).split('\n')]
                    head.append('// callers (%d): %s' % (len(callers), ', '.join(callers[:30])))
                    head.append('// callees (%d): %s' % (len(callees), ', '.join(callees[:80])))
                    fc.write('\n'.join(head) + '\n')
                    res = di.decompileFunction(fn, 180, mon)
                    if res is not None and res.decompileCompleted():
                        fc.write(str(res.getDecompiledFunction().getC()) + '\n')
                    else:
                        fc.write('// decompile failed: %s\n\n' % (res.getErrorMessage() if res else 'no result'))
                        n_fail += 1
                    fa.write('; ===== %s  rva %x  size %d\n' % (fn.getName(True), rva, size))
                    it = listing.getInstructions(fn.getBody(), True)
                    while it.hasNext():
                        ins = it.next()
                        notes = []
                        for ref in refmgr.getReferencesFrom(ins.getAddress()):
                            to = ref.getToAddress()
                            if not to.isMemoryAddress():
                                continue
                            sym = symtab.getPrimarySymbol(to)
                            if sym is None:
                                dat = listing.getDataContaining(to)
                                if dat is not None and dat.getPrimarySymbol() is not None:
                                    nm = '%s+%x' % (dat.getPrimarySymbol().getName(), to.subtract(dat.getAddress()))
                                else:
                                    continue
                            else:
                                nm = str(sym.getName(True))
                            if nm.startswith(('LAB_', 'switchD')):
                                continue
                            notes.append(nm)
                            if not ref.getReferenceType().isFlow() and not nm.startswith(('DAT_', 'PTR_', 's_', 'FLOAT_', 'DOUBLE_', 'u_')):
                                dat = listing.getDataContaining(to)
                                if dat is not None and dat.getPrimarySymbol() is not None:
                                    ext_data[rva_of(dat.getAddress())] = dat
                        c = listing.getComment(0, ins.getAddress())   # EOL comment (IDA's)
                        fa.write('%06x  %-44s%s%s\n' % (rva_of(ins.getAddress()), ins,
                                                        ('  ; ' + ', '.join(notes)) if notes else '',
                                                        ('  // ' + str(c).replace('\n', ' ')) if c else ''))
                    fa.write('\n')
            with open(os.path.join(d, 'callees.h'), 'w', encoding='utf-8', newline='\n') as fh:
                fh.write('// What unit %s uses from outside itself, as the Ghidra project knows it. Generated: a guide,\n'
                         '// not a header to include. [uNNN] is the unit that owns a function.\n\n' % unit)
                for r in sorted(ext_fns):
                    c = ext_fns[r]
                    fh.write('%s;  // %x %s\n' % (c.getPrototypeString(True, True), r, ('[%s]' % unit_of[r]) if r in unit_of else '(library / import)'))
                fh.write('\n')
                for r in sorted(ext_data):
                    dat = ext_data[r]
                    fh.write('extern %s %s;  // %x, %d bytes\n' % (dat.getDataType().getName(), dat.getPrimarySymbol().getName(),
                                                                 r, dat.getLength()))
        di.dispose()
    print('%d units -> %s in %.1f min; %d functions failed' % (len(units), out, (time.time() - t0) / 60.0, n_fail))


if __name__ == '__main__':
    main()
