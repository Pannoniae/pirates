#!/usr/bin/env python3
"""Build pirates.sln.

    python build.py --matching          # Release|Win32 with the original toolchain (cl 13.10 /GL, link 7.10 /LTCG)
    python build.py [-p x64|Win32] [--debug]   # the modern build, x64 by default
      --compile     compile only, no link (the modern build cannot link until its libraries exist: LEDGER.md)
      -v            MSBuild's normal verbosity instead of minimal

Output: build/msbuild/<platform>/<configuration>[Matching]/.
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


def main():
    p = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    p.add_argument('--matching', action='store_true')
    p.add_argument('-p', '--platform', choices=('x64', 'Win32'), default='x64')
    p.add_argument('--debug', action='store_true')
    p.add_argument('--compile', action='store_true')
    p.add_argument('-v', '--verbose', action='store_true')
    a = p.parse_args()

    if a.matching and (a.debug or a.platform != 'x64'):
        sys.exit('--matching is Release|Win32; it takes no -p or --debug')
    props = ['Configuration=' + ('Debug' if a.debug else 'Release'),
             'Platform=' + ('Win32' if a.matching else a.platform)]
    if a.matching:
        props.append('PiratesMatching=true')
    cmd = [msbuild(), str(ROOT / 'pirates.vcxproj'), '/nologo', '/m', '/v:' + ('n' if a.verbose else 'm'),
           '/p:' + ';'.join(props)]
    if a.compile:
        cmd.append('/t:ClCompile')
    sys.exit(subprocess.run(cmd, cwd=ROOT).returncode)


if __name__ == '__main__':
    main()
