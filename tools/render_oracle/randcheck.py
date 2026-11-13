#!/usr/bin/env python3
"""Per view, both clocks pinned and the entry state equalised: does the CRT rand stream stay the same on both sides?

    python tools/render_oracle/randcheck.py <view>[:frames] [...] [--exe-dir DIR]

For each view: captures the original and ours (DXVK), compares the rand state logged at every RenderFrame after the
gate (<side>_state.tsv), and when it parts at frame F, captures both again with --trace-rand F-1 and counts rand()'s
callers between RenderFrame F-1 and F on each side (original: labels from the image's symbols; ours: cdb `ln`).
Also prints the duel crew counters when they differ. Results appended to build/render_oracle/randcheck.txt.
"""
import argparse
import collections
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TRACES = os.path.join(ROOT, 'build', 'render_oracle', 'traces')
OURS_LOG = os.path.join(ROOT, 'build', 'render_oracle', 'RenderOracleOurs', 'cdb_%s.log')
OUT = os.path.join(ROOT, 'build', 'render_oracle', 'randcheck.txt')


def capture(side, view, frames, exe_dir, extra=()):
    args = [sys.executable, os.path.join(HERE, 'capture.py'), side, view, '--timeout', '300']
    if frames:
        args += ['--frames', str(frames)]
    if side == 'ours':
        args += ['--dxvk', '--exe-dir', exe_dir]
    args += list(extra)
    subprocess.run(args, cwd=ROOT, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def rows(path):
    return [line.rstrip('\n').split('\t') for line in open(path)][1:]


def steps(a, b, limit=500000):
    s = a
    for n in range(limit):
        if s == b:
            return n
        s = (s * 214013 + 2531011) & 0xffffffff
    return None


def callers_ours(view):
    text = open(OURS_LOG % view, encoding='utf-8', errors='replace').read()
    names = re.findall(r'RANDCALL \([0-9a-f`]+\)\s+(pirates64![\w:<>~]+)', text)
    return collections.Counter(n.replace('pirates64!', '') for n in names)


def callers_original(view):
    m = json.load(open(os.path.join(TRACES, view, 'original.json')))
    return collections.Counter(x.split('+')[0] for x in m.get('rand_calls', []))


def check(view, frames, exe_dir, log):
    capture('original', view, frames, exe_dir)
    capture('ours', view, frames, exe_dir)
    o = rows(os.path.join(TRACES, view, 'original_state.tsv'))
    u = rows(os.path.join(TRACES, view, 'ours_dxvk_state.tsv'))
    n = min(len(o), len(u))
    first = next((k for k in range(n) if o[k][1] != u[k][1]), None)
    if first is None:
        log('%-12s rand state identical for %d frames' % (view, n))
    else:
        f = int(o[first][0])
        prev = first - 1
        co = steps(int(o[prev][1]), int(o[first][1])) if prev >= 0 else None
        cu = steps(int(u[prev][1]), int(u[first][1])) if prev >= 0 else None
        log('%-12s rand state parts at frame %d of %d (rand calls from frame %d to %d: original %s, ours %s)'
            % (view, f, n, f - 1, f, co, cu))
    crews = [(o[k][0], o[k][-2], o[k][-1], u[k][-2], u[k][-1]) for k in range(n) if o[k][-2:] != u[k][-2:]]
    if crews:
        k0 = crews[0]
        log('             duel crews first differ at frame %s: original %s/%s, ours %s/%s; at the end original '
            '%s/%s, ours %s/%s' % (k0[0], k0[1], k0[2], k0[3], k0[4], o[n - 1][-2], o[n - 1][-1], u[n - 1][-2],
                                    u[n - 1][-1]))
    if first is not None and f > 1:
        capture('original', view, f + 1, exe_dir, ('--trace-rand', str(f - 1)))
        capture('ours', view, f + 1, exe_dir, ('--trace-rand', str(f - 1)))
        co, cu = callers_original(view), callers_ours(view)
        log('             callers between RenderFrame %d and %d: original %d calls: %s' % (
            f - 1, f, sum(co.values()), ', '.join('%s %d' % kv for kv in co.most_common(8))))
        log('             ours %d calls: %s' % (sum(cu.values()), ', '.join('%s %d' % kv
                                                                           for kv in cu.most_common(8))))


def main():
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('views', nargs='+')
    p.add_argument('--exe-dir', default=os.path.join(ROOT, 'build', 'msbuild', 'x64', 'Release'))
    a = p.parse_args()

    def log(s):
        print(s, flush=True)
        with open(OUT, 'a', encoding='utf-8') as f:
            f.write(s + '\n')
    log('== randcheck, ours from %s' % a.exe_dir)
    for spec in a.views:
        view, _, frames = spec.partition(':')
        check(view, int(frames) if frames else None, a.exe_dir, log)


if __name__ == '__main__':
    main()
