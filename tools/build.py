#!/usr/bin/env python3
"""Build the RotW-patched Diablo Edit2 directly with an installed MSVC toolchain.

No MSBuild / .sln is required. Override auto-detection with:
  VC=<path to MSVC .../VC/Tools/MSVC/<ver>>
  WindowsSdkDir=<path to Windows Kits/10>
  WindowsSDKVersion=<e.g. 10.0.26100.0>
  D2E_OUT=<output directory>
"""
import glob
import os
import shutil
import subprocess


def find_first(patterns, what):
    for pattern in patterns:
        for hit in sorted(glob.glob(os.path.expandvars(pattern)), reverse=True):
            if os.path.isdir(hit):
                return hit
    raise SystemExit('Cannot find ' + what + '. Set the matching environment variable.')


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'Diablo Edit2')
HARNESS = os.path.join(ROOT, 'tools', 'harness')
OUT = os.environ.get('D2E_OUT', os.path.join(ROOT, 'build'))
OBJ = os.path.join(OUT, 'obj')
os.makedirs(OBJ, exist_ok=True)

VC = os.environ.get('VC') or find_first([
    'C:/Program Files (x86)/Microsoft Visual Studio/2022/*/VC/Tools/MSVC/*',
    'C:/Program Files/Microsoft Visual Studio/2022/*/VC/Tools/MSVC/*',
    'C:/Program Files (x86)/Microsoft Visual Studio/2019/*/VC/Tools/MSVC/*',
    'C:/Program Files/Microsoft Visual Studio/2019/*/VC/Tools/MSVC/*',
], 'Visual Studio C++ toolchain (VC)')

SDK = os.environ.get('WindowsSdkDir') or find_first([
    'C:/Program Files (x86)/Windows Kits/10',
    'C:/Program Files/Windows Kits/10',
], 'Windows 10 SDK')

SV = os.environ.get('WindowsSDKVersion', '').rstrip('\\/')
if not SV:
    versions = [os.path.basename(p) for p in glob.glob(os.path.join(SDK, 'Include', '10.*'))]
    if not versions:
        raise SystemExit('No Windows SDK include version found under ' + SDK)
    SV = sorted(versions)[-1]

INC = [
    os.path.join(VC, 'include'),
    os.path.join(VC, 'atlmfc', 'include'),
    os.path.join(SDK, 'Include', SV, 'ucrt'),
    os.path.join(SDK, 'Include', SV, 'um'),
    os.path.join(SDK, 'Include', SV, 'shared'),
    os.path.join(SDK, 'Include', SV, 'winrt'),
    SRC,
]
LIB = [
    os.path.join(VC, 'lib', 'x64'),
    os.path.join(VC, 'atlmfc', 'lib', 'x64'),
    os.path.join(SDK, 'Lib', SV, 'ucrt', 'x64'),
    os.path.join(SDK, 'Lib', SV, 'um', 'x64'),
]
env = os.environ.copy()
env['INCLUDE'] = ';'.join(INC)
env['LIB'] = ';'.join(LIB)
env['PATH'] = os.path.join(VC, 'bin', 'Hostx64', 'x64') + ';' + env.get('PATH', '')

CL = os.path.join(VC, 'bin', 'Hostx64', 'x64', 'cl.exe')
RC = os.path.join(SDK, 'bin', SV, 'x64', 'rc.exe')
LINK = os.path.join(VC, 'bin', 'Hostx64', 'x64', 'link.exe')

FLAGS = ['-nologo', '-c', '-EHsc', '-std:c++17', '-W3', '-MD', '-DUNICODE',
         '-D_UNICODE', '-D_WINDOWS', '-DNDEBUG', '-D_AFXDLL', '-DWIN32', '-I' + SRC]
LIBS = ['mfc140u.lib', 'kernel32.lib', 'user32.lib', 'gdi32.lib', 'winspool.lib',
        'comdlg32.lib', 'advapi32.lib', 'shell32.lib', 'ole32.lib', 'oleaut32.lib',
        'uuid.lib', 'odbc32.lib', 'odbccp32.lib']


def run(argv, label, **kw):
    r = subprocess.run(argv, env=env, cwd=SRC, capture_output=True, text=True,
                       errors='replace', **kw)
    print(('OK   ' if r.returncode == 0 else 'FAIL ') + label)
    if r.returncode:
        print((r.stdout or '')[-3000:])
        print((r.stderr or '')[-3000:])
        raise SystemExit(1)
    return r


def compile(src, obj, label=None):
    run([CL] + FLAGS + ['-Fo' + obj, src], label or os.path.basename(src))


base_objs = []
for cpp in sorted(glob.glob(os.path.join(SRC, '*.cpp'))):
    obj = os.path.join(OBJ, os.path.splitext(os.path.basename(cpp))[0] + '.obj')
    compile(cpp, obj)
    base_objs.append(obj)

res = os.path.join(OBJ, 'DiabloEdit2.res')
run([RC, '-nologo', '-DUNICODE', '-D_UNICODE', '-I' + SRC,
     '-Fo' + res, os.path.join(SRC, 'DiabloEdit2.rc')], 'resources')

exe = os.path.join(OUT, 'Diablo.Edit2.rotw.exe')
run([LINK, '-nologo', '-subsystem:windows', '-machine:x64',
     '-entry:wWinMainCRTStartup', '-out:' + exe] + base_objs + [res] + LIBS,
    'link -> ' + exe)
print('size', os.path.getsize(exe))

for dat in glob.glob(os.path.join(SRC, '*.dat')):
    shutil.copy(dat, OUT)

for cpp in sorted(glob.glob(os.path.join(HARNESS, '*.cpp'))):
    name = os.path.splitext(os.path.basename(cpp))[0]
    obj = os.path.join(OBJ, 'harness_' + name + '.obj')
    # force rebuild so stale objects never mask a source change
    if os.path.exists(obj):
        os.remove(obj)
    compile(cpp, obj, 'harness ' + name)
    run([LINK, '-nologo', '-subsystem:console', '-machine:x64',
         '-out:' + os.path.join(OUT, name + '.exe')] + base_objs + [obj, res] + LIBS,
        'harness link ' + name)

print('Done. Output:', OUT)
