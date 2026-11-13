#!/usr/bin/env python3
"""Capture the Direct3D 9 call stream of one view from the original exe and from ours, with apitrace's wrapper.

    python tools/render_oracle/capture.py original <view> [--seed N] [--frames N] [--timeout S]
    python tools/render_oracle/capture.py ours <view> [--seed N] [--frames N] [--timeout S] [--dxvk] [--exe-dir DIR]
    python tools/render_oracle/capture.py views

Output: build/render_oracle/traces/<view>/<side>.trace (+ <side>.json: what happened in the run). The trace ends
with the frame `--frames` RenderFrame calls after the view was entered; diff.py takes the last complete frames.

The original (32-bit GOG exe) runs from build/render_oracle/RenderOracleOriginal: a copy of the exe, the repo root's
DLLs, junctions to the repo's Assets / miles / custom, and apitrace's 32-bit d3d9.dll (the game loads D3D9.DLL by bare
name, so the copy in its folder is taken; the wrapper loads the system one). It is launched by tools/oracle/dump.py's
Run (off-screen, never activated, no display mode change, no Num Lock, single-instance check answered, killed in a
finally), and driven past the main menu by the debugger: the main menu's action byte table is patched so that choice
0 is the view's developer action, and execution jumps from after LoadGameModels to the menu's switch. The random
state is pinned as in the logic oracle (dump.py: holdrand := seed at the first rand after InitializeWorld's entry,
the k-th srand gets seed + k + 1). The capture ends with the game thread sent into ExitProcess, so apitrace's
DLL_PROCESS_DETACH flushes the trace.

Ours (pirates64.exe) runs from build/render_oracle/RenderOracleOurs (copy of the dev build: never build\\msbuild, never
release\\) under cdb with /headlesstest /mode=<action> /script=<menu Enter>; apitrace's 64-bit d3d9.dll is put there
as d3d9x64.dll (the name our exe imports Direct3D 9 from), so it forwards to the system d3d9 (a DXVK-free run).
--dxvk puts DXVK's d3d9.dll in a sub folder and points the wrapper at it (APITRACE_FORCE_MODULE_PATH). The same pins:
srand(seed) at InitializeWorld's entry, the k-th srand after it gets seed + k + 1 (cdb breakpoints).

Both sides read the same Config.ini (the user's detail settings, 1024 x 768 windowed, no sound, no intro, and on our
side every gameplay fix off). Nothing launches while a Pirates!.exe or pirates64.exe this script did not start is
running (the user may be playing): it waits.
"""
import argparse
import ctypes
import json
import os
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
TOOLS = os.path.dirname(HERE)
sys.path.insert(0, os.path.join(TOOLS, 'oracle'))
sys.path.insert(0, TOOLS)
import dbg  # noqa: E402
import dump  # noqa: E402
from pirlib import paths  # noqa: E402

ROOT = paths.ROOT
OUT = os.path.join(paths.BUILD, 'render_oracle')
TRACES = os.path.join(OUT, 'traces')
ORIG_DIR = os.path.join(OUT, 'RenderOracleOriginal')
OURS_DIR = os.path.join(OUT, 'RenderOracleOurs')
APITRACE_TAG = '14.0'
APITRACE = os.path.join(ROOT, 'artifacts', 'apitrace', APITRACE_TAG)
DXVK_D3D9 = os.path.join(ROOT, 'artifacts', 'dxvk', 'd3d9x64.dll')
DEV_BUILD = os.path.join(paths.BUILD, 'devbuild', 'x64')
CDB = r'D:\Windows Kits\10\Debuggers\x64\cdb.exe'
BASE = 0x400000

# A view: the main menu's action (menu/MainMenu.h eMainMenuAction, the same values as the original's byte table),
# our /mode= name for it, the function whose entry starts the frame count (gog rva; our symbol), and how many
# RenderFrame calls after that entry the capture ends.
VIEWS = {
    'sailing_town': dict(action=6, mode='quickstart', gate=(0x71e00, 'PlayCareer'), frames=100,
                         about='quick start: at sea just outside the start town (islands, trees, town, water, HUD)'),
    'landbattle': dict(action=5, mode='landbattle', gate=(0x38e30, 'RunLandBattle'), frames=200,
                       about='the developer land battle (RunLandBattle(26)): troop placement screen'),
    'shipbattle': dict(action=3, mode='shipbattle', gate=(0x7a040, 'DoShipBattleCore'), frames=200,
                       about='the developer ship battle (DoShipBattleCore(0))'),
    'duel': dict(action=1, mode='duel', gate=(0x19370, 'DuelTestMenu'), frames=200,
                 about='the developer duel test (DuelTestMenu)'),
}
RVA_RENDER_FRAME = 0xd0cd0
RVA_MENU_SWITCH = 0x2bbb1          # RunMainMenu: MOVSX EAX, byte [EBP + table]; EBP = the choice
RVA_MENU_ACTIONS = 0x3253c0        # the menu's action byte table (choice -> case)

CONFIG_SETTINGS = [
    ('WindowWidth', 1024), ('WindowHeight', 768), ('FullScreen', 0), ('AudioSystem', 0), ('SkipIntro', 1),
    ('SkipMovie', 1), ('Gamma', '1.000000'), ('KeypadStatus', 1),
    # The user's detail settings.
    ('DisplayShadows', 1), ('TrilinearFiltering', 1), ('DisableShaders', 0), ('AdvancedLighting', 1),
    ('WaterDetail', 3), ('WorldDetail', 5), ('ObjectDetail', 2),
]
OUR_FIXES = ['LandBattleSighting', 'LandBattleRockStep', 'DefenderPathCost', 'MerchantEscort', 'FleeingTraderHeading',
             'ShipUpgradeRoll', 'CrewOverflow', 'FleetSpeedCapacity', 'ClosestVillainQuest', 'SurfDistance',
             'LandingPartyBackUp', 'TreasureTemples', 'AxisDistance', 'ArtifactVillages']


def config_text(ours):
    lines = ['[User Settings]'] + ['%s=%s' % kv for kv in CONFIG_SETTINGS]
    if ours:
        lines += ['', '[Modern]', 'WindowMode=0', 'ClipCursor=0', 'RegisterSaveFiles=0', 'CreateShortcuts=0',
                  'ControlScheme=0', 'Monitor=0', '', '[Fixes]'] + ['%s=0' % k for k in OUR_FIXES]
    return '\r\n'.join(lines) + '\r\n'


def documents():
    return subprocess.run(['powershell', '-NoProfile', '-Command', "[Environment]::GetFolderPath('MyDocuments')"],
                          capture_output=True, text=True).stdout.strip()


def write_config(run_dir, ours):
    udir = os.path.join(documents(), 'My Games', os.path.basename(run_dir))
    os.makedirs(udir, exist_ok=True)
    text = config_text(ours)
    for d in (udir, run_dir) if ours else (udir,):
        with open(os.path.join(d, 'Config.ini'), 'w', newline='') as f:
            f.write(text)
    # A KeyMap.ini an earlier build wrote can lack bindings (checks/lanes/build.md): always start fresh.
    km = os.path.join(udir, 'KeyMap.ini')
    if os.path.exists(km):
        os.remove(km)
    return udir


def junction(link, target):
    if not os.path.exists(link):
        subprocess.run(['cmd', '/c', 'mklink', '/J', link, target], check=True, capture_output=True)


def foreign_games():
    """Pirates! processes not started from this repo's build folder (the user's own game)."""
    ps = ("Get-Process -Name 'Pirates!','pirates64' -ErrorAction SilentlyContinue | "
          "ForEach-Object { \"$($_.Id)`t$($_.Path)\" }")
    out = subprocess.run(['powershell', '-NoProfile', '-Command', ps], capture_output=True, text=True).stdout
    build = os.path.normcase(paths.BUILD)
    rows = []
    for line in out.splitlines():
        pid, _, path = line.partition('\t')
        if not os.path.normcase(path).startswith(build):
            rows.append((pid, path))
    return rows


def wait_for_user(max_wait):
    waited = 0
    while True:
        rows = foreign_games()
        if not rows:
            return
        if waited >= max_wait:
            sys.exit('a Pirates! this script did not start is running (%s): not launching' % rows)
        if waited == 0:
            print('waiting: %s' % rows, flush=True)
        time.sleep(10)
        waited += 10


def trace_path(view, side):
    d = os.path.join(TRACES, view)
    os.makedirs(d, exist_ok=True)
    return os.path.join(d, side + '.trace')


# ---- the original

def prepare_original():
    os.makedirs(ORIG_DIR, exist_ok=True)
    exe = os.path.join(ORIG_DIR, 'Pirates!.exe')
    if not os.path.exists(exe) or os.path.getsize(exe) != os.path.getsize(paths.EXE):
        shutil.copyfile(paths.EXE, exe)
    for dll in ('Mss32.dll', 'binkw32.dll', 'msvcr71.dll', 'msvcp71.dll'):
        dst = os.path.join(ORIG_DIR, dll)
        if not os.path.exists(dst):
            shutil.copyfile(os.path.join(ROOT, dll), dst)
    shutil.copyfile(os.path.join(APITRACE, 'win32', 'lib', 'wrappers', 'd3d9.dll'), os.path.join(ORIG_DIR, 'd3d9.dll'))
    for name in ('Assets', 'miles', 'custom'):
        junction(os.path.join(ORIG_DIR, name), os.path.join(ROOT, name))
    write_config(ORIG_DIR, ours=False)
    return exe


class OriginalRun(dump.Run):
    """dump.Run with this oracle's run folder: the same desktop-safety breakpoints, its own driving."""

    def __init__(self, view, seed, timeout, log):
        dump.RUN_DIR = ORIG_DIR            # arm_pins reads msvcr71.dll from RUN_DIR
        self.scenario, self.seed, self.timeout, self.log_fn = 'render.' + view, seed, timeout, log
        self.spec = []
        self.out = os.path.join(TRACES, view)
        self.d = dbg.Debugger(prepare_original(), '', ORIG_DIR, log=log, desktop=None)
        self.game_tid = None
        self.ptd = None
        self.crt = None
        self.pin_seed = seed
        self.srand_base = seed
        self.srand_calls = []
        self.forced = {}
        self.t0 = time.time()
        self.events = []
        self.manifests = {}
        self.meta = {}


def capture_original(view, seed, frames, timeout, answer_boxes=False):
    v = VIEWS[view]
    trace = trace_path(view, 'original')
    if os.path.exists(trace):
        os.remove(trace)
    os.environ['TRACE_FILE'] = trace
    r = OriginalRun(view, seed, timeout, lambda s: print(s, flush=True))
    st = {'frames': 0, 'gate': False, 'exit': None}

    def menu(d, tid, ctx):
        d.clear(BASE + dump.RVA_MENU_AFTER_MODELS)
        d.write(BASE + RVA_MENU_ACTIONS, bytes([v['action']]), code=True)  # .rdata
        r.note('main menu reached: choice 0 -> action %d, jump to the switch' % v['action'])
        ctx.Ebx = 0
        ctx.Ebp = 0
        ctx.Eip = BASE + RVA_MENU_SWITCH

    def gate(d, tid, ctx):
        d.clear(BASE + v['gate'][0])
        st['gate'] = True
        r.game_tid = r.game_tid or tid
        r.note('view entered (%x), thread %d' % (v['gate'][0], tid))

    def render_frame(d, tid, ctx):
        if not st['gate']:
            return
        st['frames'] += 1
        if st['frames'] < frames:
            return
        r.note('RenderFrame #%d after the view: ExitProcess (the wrapper flushes the trace)' % st['frames'])
        d.clear(BASE + RVA_RENDER_FRAME)
        k32 = d.modules.get('kernel32.dll')
        exit_process = d.export_address(k32, 'ExitProcess')
        d.call(ctx, exit_process, [0], BASE + dump.RVA_RETURN_PAD)
        st['exit'] = True

    def message_box(d, tid, ctx):
        caller = d.read_u32(ctx.Esp) - BASE
        r.note('ShowMessageBox from %s at view frame %d' % (dump.label_of(caller), st['frames']))
        st.setdefault('boxes', []).append([dump.label_of(caller), st['frames']])
        if answer_boxes:
            r.forced['ShowMessageBox'] = r.forced.get('ShowMessageBox', 0) + 1
            d.force_return(ctx, 0)

    def on_create(d):
        d.bp(BASE + dump.RVA_SHOW_MESSAGE_BOX, message_box)
        d.bp(BASE + dump.RVA_MENU_AFTER_MODELS, menu)
        if v['gate'][0]:
            d.bp(BASE + v['gate'][0], gate)
        d.bp(BASE + RVA_RENDER_FRAME, render_frame)

    meta = r.start(on_create)
    meta.update({'view': view, 'frames': st['frames'], 'exited_by_us': st['exit'], 'exit_code': r.d.exit_code,
                 'trace': trace, 'trace_bytes': os.path.getsize(trace) if os.path.exists(trace) else None})
    with open(os.path.join(TRACES, view, 'original.json'), 'w') as f:
        json.dump(meta, f, indent=1)
    return meta


# ---- ours

def prepare_ours(exe_dir, dxvk):
    os.makedirs(OURS_DIR, exist_ok=True)
    names = ['pirates64.exe', 'pirates64.pdb'] + [n for n in os.listdir(exe_dir) if n.lower().endswith('.dll')]
    for n in names:
        if n.lower() == 'd3d9x64.dll':
            continue
        shutil.copyfile(os.path.join(exe_dir, n), os.path.join(OURS_DIR, n))
    if os.path.isdir(os.path.join(exe_dir, 'miles9')):
        shutil.copytree(os.path.join(exe_dir, 'miles9'), os.path.join(OURS_DIR, 'miles9'), dirs_exist_ok=True)
    shutil.copyfile(os.path.join(APITRACE, 'win64', 'lib', 'wrappers', 'd3d9.dll'),
                    os.path.join(OURS_DIR, 'd3d9x64.dll'))
    env = {}
    if dxvk:
        dx = os.path.join(OURS_DIR, 'dxvk')
        os.makedirs(dx, exist_ok=True)
        shutil.copyfile(DXVK_D3D9, os.path.join(dx, 'd3d9.dll'))
        env['APITRACE_FORCE_MODULE_PATH'] = dx
    for name in ('Assets', 'custom'):
        junction(os.path.join(OURS_DIR, name), os.path.join(ROOT, name))
    write_config(OURS_DIR, ours=True)
    with open(os.path.join(OURS_DIR, 'menu.txt'), 'w') as f:
        f.write('# The main menu: Down, Enter (the /mode= action replaces the choice).\n8000 key down\n+400 key enter\n')
    return env


def cdb_script(view, seed, frames):
    v = VIEWS[view]
    # $t1 the seed, $t0 the srand count, $t2: 0 not armed, 2 seed the next rand, 1 armed; $t3 view entered;
    # $t4 RenderFrame count after it. As dump.py: the state is written at the first rand after InitializeWorld's
    # entry, after rand's __acrt_getptd (rand+9: RAX = the thread's ptd, the state at +0x28, the same LCG as
    # msvcr71's), and the k-th srand after that gets seed + k + 1.
    lines = [
        'sxe -c "r; kpn 40; q" av',
        'sxe -c "r; kpn 40; q" c000001d',
        'sxe -c "r; kpn 40; q" c0000409',
        'sxi ld',
        'sxi out',
        'r $t0 = 0', 'r $t1 = 0n%d' % seed, 'r $t2 = 0', 'r $t3 = 0', 'r $t4 = 0',
        'bp /1 pirates64!InitializeWorld ".echo InitializeWorld entered; r $t2 = 2; gc"',
        'bp pirates64!rand+9 ".if (@$t2 == 2) { ed @rax+28 @$t1; r $t2 = 1; bd 1; .echo rand state seeded }; gc"',
        'bp pirates64!srand ".if (@$t2 == 1) { r rcx = @$t1 + @$t0 + 1; r $t0 = @$t0 + 1; .echo srand pinned }; gc"',
    ]
    if v['gate'][1]:
        lines.append('bp /1 pirates64!%s "r $t3 = 1; .echo view entered; gc"' % v['gate'][1])
    lines.append('bp pirates64!RenderFrame ".if (@$t3) { r $t4 = @$t4 + 1; .if (@$t4 >= 0n%d) { .echo exiting; '
                 'r rcx = 0; r rip = kernel32!ExitProcess } }; gc"' % frames)
    lines += ['g', 'kpn 40', 'q']
    return lines


def foreground():
    """The foreground window, its process id and title (to tell a change by the run from the user's own)."""
    u32 = ctypes.WinDLL('user32')
    u32.GetForegroundWindow.restype = ctypes.c_void_p
    hwnd = u32.GetForegroundWindow()
    pid = ctypes.c_ulong()
    u32.GetWindowThreadProcessId(ctypes.c_void_p(hwnd), ctypes.byref(pid))
    title = ctypes.create_unicode_buffer(256)
    u32.GetWindowTextW(ctypes.c_void_p(hwnd), title, 256)
    return (hwnd, pid.value, title.value)


def capture_ours(view, seed, frames, timeout, exe_dir, dxvk):
    v = VIEWS[view]
    side = 'ours_dxvk' if dxvk else 'ours'
    env = dict(os.environ)
    env.update(prepare_ours(exe_dir, dxvk))
    trace = trace_path(view, side)
    if os.path.exists(trace):
        os.remove(trace)
    env['TRACE_FILE'] = trace
    script = os.path.join(OURS_DIR, 'cdb_%s.txt' % view)
    with open(script, 'w') as f:
        f.write('\n'.join(cdb_script(view, seed, frames)) + '\n')
    log = os.path.join(OURS_DIR, 'cdb_%s.log' % view)
    if os.path.exists(log):
        os.remove(log)
    exe = os.path.join(OURS_DIR, 'pirates64.exe')
    args = [CDB, '-logo', log, '-G', '-y', OURS_DIR, '-cf', script, exe, '/headlesstest',
            '/mode=' + v['mode'], '/script=menu.txt']
    fg = foreground()
    t0 = time.time()
    p = subprocess.Popen(args, cwd=OURS_DIR, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                         stdin=subprocess.DEVNULL, creationflags=0x08000000)  # CREATE_NO_WINDOW
    killed = False
    try:
        p.wait(timeout)
    except subprocess.TimeoutExpired:
        killed = True
    finally:
        if p.poll() is None:
            p.kill()
        for _ in range(50):
            ps = ("Get-Process pirates64 -ErrorAction SilentlyContinue | Where-Object { $_.Path -like '%s*' } | "
                  "ForEach-Object { $_.Kill(); $_.Id }" % OURS_DIR)
            if not subprocess.run(['powershell', '-NoProfile', '-Command', ps], capture_output=True,
                                  text=True).stdout.strip():
                break
            time.sleep(0.2)
    meta = {'view': view, 'side': side, 'seed': seed, 'frames': frames, 'seconds': round(time.time() - t0, 1),
            'killed_after_timeout': killed, 'exe_dir': exe_dir,
            'trace': trace, 'trace_bytes': os.path.getsize(trace) if os.path.exists(trace) else None,
            'cdb_log': log}
    note_foreground(meta, fg)
    with open(os.path.join(TRACES, view, side + '.json'), 'w') as f:
        json.dump(meta, f, indent=1)
    return meta


def note_foreground(meta, before):
    after = foreground()
    meta['foreground'] = {'before': before, 'after': after}
    if after[0] != before[0]:
        print('*** the foreground window changed during the run: %r -> %r' % (before, after))


def main():
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('side', choices=['original', 'ours', 'views'])
    p.add_argument('view', nargs='?')
    p.add_argument('--seed', type=int, default=1)
    p.add_argument('--frames', type=int)
    p.add_argument('--timeout', type=float, default=240)
    p.add_argument('--dxvk', action='store_true', help='ours: chain the wrapper to DXVK instead of the system d3d9')
    p.add_argument('--exe-dir', default=DEV_BUILD, help='ours: where pirates64.exe and its DLLs are copied from')
    p.add_argument('--wait', type=int, default=1800, help='seconds to wait for a foreign Pirates! to end')
    a = p.parse_args()
    if a.side == 'views':
        for k, v in VIEWS.items():
            print('%-14s %s' % (k, v['about']))
        return
    if a.view not in VIEWS:
        sys.exit('views: ' + ', '.join(VIEWS))
    frames = a.frames or VIEWS[a.view]['frames']
    wait_for_user(a.wait)
    if a.side == 'original':
        fg = foreground()
        meta = capture_original(a.view, a.seed, frames, a.timeout)
        note_foreground(meta, fg)
    else:
        meta = capture_ours(a.view, a.seed, frames, a.timeout, a.exe_dir, a.dxvk)
    print(json.dumps({k: meta.get(k) for k in ('view', 'side', 'frames', 'result', 'fault', 'exit_code', 'trace',
                                               'trace_bytes', 'killed_after_timeout', 'seconds')}, indent=1))


if __name__ == '__main__':
    main()
