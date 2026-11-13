#!/usr/bin/env python3
"""Release packager for the modern build: builds pirates64.exe, stages it with its runtime DLLs and packs release/Pirates64.7z.

    python build.py [-b] [-d] [--no-pdb]
    python build.py --dev [-p x64|Win32] [--debug] [--compile] [-v]
    python build.py --matching [--compile] [-v]
      -b, --build     build Release|x64 first
      -d, --dir       stage release/Pirates64/ only, no archive
      --no-pdb        leave pirates64.pdb out (it ships by default)
      --dev           only build the game, for iterating and tests: build/msbuild/<platform>/<configuration>/ with its
                      DLLs and junctions to the assets (run it from there); nothing is packaged
      -p, --platform  with --dev: x64 (default) or Win32
      --debug         with --dev: the Debug configuration
      --matching      Release|Win32 with the original toolchain (cl 13.10 /GL, link 7.10 /LTCG): the gate's oracle,
                      not a game
      --compile       with --dev or --matching: compile only, no link
      -v              MSBuild's normal verbosity instead of minimal

The package (release/Pirates64.7z) is self-contained and unpacks straight into a Sid Meier's Pirates! install:
pirates64.exe next to the original exe, its DLLs, miles9/, the readme and the changelog (tools/package/package.py,
manifest.toml; 7-Zip in C:/Program Files/7-Zip). Nothing of the game's own files is replaced.
"""
import argparse
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent


def msbuild():
    vswhere = Path(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)')) / \
        'Microsoft Visual Studio' / 'Installer' / 'vswhere.exe'
    if vswhere.exists():
        # -products *: without it vswhere skips the Build Tools edition
        out = subprocess.run([str(vswhere), '-latest', '-prerelease', '-products', '*', '-requires',
                              'Microsoft.Component.MSBuild',
                              '-find', r'MSBuild\**\Bin\amd64\MSBuild.exe'], capture_output=True, text=True).stdout
        for line in out.splitlines():
            if Path(line.strip()).exists():
                return line.strip()
    sys.exit('MSBuild not found (vswhere)')


def build(configuration, platform, matching=False, compile_only=False, verbose=False):
    props = ['Configuration=' + configuration, 'Platform=' + platform]
    if matching:
        props.append('PiratesMatching=true')
    cmd = [msbuild(), str(ROOT / 'pirates.vcxproj'), '/nologo', '/m', '/v:' + ('n' if verbose else 'm'),
           '/p:' + ';'.join(props)]
    if compile_only:
        cmd.append('/t:ClCompile')
    return subprocess.run(cmd, cwd=ROOT).returncode


def main():
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('-b', '--build', action='store_true')
    p.add_argument('-d', '--dir', action='store_true')
    p.add_argument('--no-pdb', action='store_true')
    p.add_argument('--dev', action='store_true')
    p.add_argument('-p', '--platform', choices=('x64', 'Win32'), default='x64')
    p.add_argument('--debug', action='store_true')
    p.add_argument('--matching', action='store_true')
    p.add_argument('--compile', action='store_true')
    p.add_argument('-v', '--verbose', action='store_true')
    a = p.parse_args()

    if a.matching:
        if a.dev or a.build or a.dir or a.no_pdb or a.debug or a.platform != 'x64':
            sys.exit('--matching is Release|Win32; it takes only --compile and -v')
        sys.exit(build('Release', 'Win32', matching=True, compile_only=a.compile, verbose=a.verbose))

    if a.dev:
        if a.build or a.dir or a.no_pdb:
            sys.exit('--dev only builds; -b, -d and --no-pdb go with packaging')
        configuration = 'Debug' if a.debug else 'Release'
        r = build(configuration, a.platform, compile_only=a.compile, verbose=a.verbose)
        if r:
            sys.exit('%s %s failed' % (configuration, a.platform))
        if not a.compile:
            stem = 'pirates64' if a.platform == 'x64' else 'pirates32'
            print(ROOT / 'build' / 'msbuild' / a.platform / configuration / (stem + '.exe'))
        return

    if a.debug or a.compile or a.platform != 'x64':
        sys.exit('the package is Release|x64; -p, --debug and --compile go with --dev')
    if a.build and build('Release', 'x64', verbose=a.verbose):
        sys.exit('Release x64 failed')
    exe = ROOT / 'build' / 'msbuild' / 'x64' / 'Release' / 'pirates64.exe'
    if not exe.exists():
        sys.exit('%s not built (python build.py -b)' % exe)
    cmd = [sys.executable, str(ROOT / 'tools' / 'package' / 'package.py')]
    cmd += ['--no-pdb'] if a.no_pdb else []
    cmd += ['--dir'] if a.dir else []
    sys.exit(subprocess.run(cmd, cwd=ROOT).returncode)


if __name__ == '__main__':
    main()
