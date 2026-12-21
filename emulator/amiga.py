#!/usr/bin/env python3
"""Build a clean Workbench 3.1 hard-disk image and run tests on it in FS-UAE.

  amiga.py build --rom KICK31_A1200.rom --adf DIR      makes local/base.hdf from your own ROM and floppy images
  amiga.py run NAME IMAGE SCRIPT [options]             clones local/IMAGE.hdf to local/NAME.hdf, boots it, runs SCRIPT
      --type FILE     background script for tests/typed (types into a real Shell)
      --file PATH     extra file or folder to put on Test: (repeatable)
      --chip 2 --fast 128 --fast2 0 --cpu 68040|68020 --timeout 120 --config "key = value" (repeatable)
  amiga.py config IMAGE                                prints an FS-UAE config to use an image by hand

Test: is local/runs/NAME (results), Inst: is a copy of install/. A run ends when Test:done appears.
Everything AmigaOS stays in local/, which git ignores. FS-UAE is found on the PATH or through $FSUAE."""
import argparse, os, shutil, signal, subprocess, sys, time
from pathlib import Path
E = Path(__file__).resolve().parent; L = E / 'local'; INST = E.parent / 'install'
FSUAE = os.environ.get('FSUAE', 'fs-uae')
DISKS = ('wbench', 'extras', 'fonts', 'locale', 'install')
HOOK = '''; --- test hook, not part of the installer ---
Assign >NIL: Test: EXISTS
IF NOT WARN
  IF EXISTS Test:run
    NewShell "CON:0/11/640/189/New Shell" FROM Test:run
  EndIF
EndIF
'''
MKWB = '''FailAt 1000000
Echo >T:cr ""
SYS:System/Format <T:cr >Test:format.txt DRIVE HD0: NAME System FFS QUICK NOICONS
C:AddBuffers >NIL: HD0: 500
MakeDir HD0:Fonts HD0:Locale HD0:Storage
Copy Workbench3.1: HD0: ALL CLONE QUIET
Echo "workbench $RC" >Test:rc.txt
Copy Extras3.1: HD0: ALL CLONE QUIET
Echo "extras $RC" >>Test:rc.txt
Copy Fonts: HD0:Fonts ALL CLONE QUIET
Echo "fonts $RC" >>Test:rc.txt
Copy Locale: HD0:Locale ALL CLONE QUIET
Echo "locale $RC" >>Test:rc.txt
Copy Test:68040.library HD0:Libs/
Copy Test:Startup-Sequence HD0:S/Startup-Sequence
Echo "startup $RC" >>Test:rc.txt
Echo done >Test:done
'''

def clone(a, b):
    """copy, sharing disk blocks where the Mac's file system can"""
    if sys.platform == 'darwin': subprocess.run(['cp', '-cR', str(a), str(b)], check=True)
    elif Path(a).is_dir(): shutil.copytree(a, b)
    else: shutil.copy(a, b)

def config(name, drives, chip=2, fast=128, fast2=0, cpu='68040', extra=()):
    c = f'''[fs-uae]
base_dir = {L}/base/{name}
logs_dir = {L}/logs/{name}
amiga_model = A1200
kickstart_file = {L}/kick.rom
uae_cpu_model = {cpu}
uae_fpu_model = {cpu if cpu == '68040' else 0}
uae_cpu_24bit_addressing = false
uae_cpu_speed = max
uae_cpu_compatible = false
uae_cpu_cycle_exact = false
chip_memory = {chip * 1024}
zorro_iii_memory = {fast * 1024}
'''
    if fast2: c += f'uae_z3mem2_size = {fast2}\n'
    c += 'fullscreen = 0\nvolume = 0\nautomatic_input_grab = 0\ninitial_input_grab = 0\n'
    for i, (path, label, pri) in enumerate(drives):
        c += f'hard_drive_{i} = {path}\nhard_drive_{i}_priority = {pri}\n' + (f'hard_drive_{i}_label = {label}\n' if label else '')
    return c + ''.join(x + '\n' for x in extra)

def boot(name, text, timeout):
    for d in ('base', 'logs'): (L / d / name).mkdir(parents=True, exist_ok=True)
    (L / 'configs').mkdir(exist_ok=True); cfg = L / 'configs' / f'{name}.fs-uae'; cfg.write_text(text)
    t = time.time(); done = L / 'runs' / name / 'done'; res = 'TIMEOUT'
    with open(L / 'logs' / name / 'stdout.txt', 'w') as o: p = subprocess.Popen([FSUAE, str(cfg)], stdout=o, stderr=subprocess.STDOUT)
    try:
        while time.time() - t < timeout:
            if done.exists(): res = 'done'; time.sleep(3); break  # let the disk image finish writing
            if p.poll() is not None: res = f'emulator exited {p.returncode}'; break
            time.sleep(.3)
    finally:
        if p.poll() is None:
            p.send_signal(signal.SIGTERM)
            try: p.wait(10)
            except subprocess.TimeoutExpired: p.kill(); p.wait()
    print(f'{name}: {res} after {time.time() - t:.0f}s'); return res == 'done'

def build(a):
    import hashlib
    if (L / 'base.hdf').exists(): sys.exit('local/base.hdf already exists')
    rom = Path(a.rom); md5 = hashlib.md5(rom.read_bytes()).hexdigest()
    if md5 != '646773759326fbac3b2311fd8c8793ee': print('note: this is not the A1200 Kickstart 3.1 (40.68) that was tested')
    (L / 'adf').mkdir(parents=True, exist_ok=True); shutil.copy(rom, L / 'kick.rom')
    for d in DISKS:
        m = [p for p in Path(a.adf).iterdir() if p.name.lower().endswith(f'{d}31.adf')]
        if len(m) != 1: sys.exit(f'need exactly one *{d}31.adf in {a.adf}')
        shutil.copy(m[0], L / 'adf' / f'{d}.adf'); subprocess.run([sys.executable, '-I', E / 'tools/adfx.py', L / f'adf/{d}.adf', L / f'adf/{d}'], check=True)
    setup = L / 'setup'; shutil.copytree(L / 'adf/wbench', setup); (setup / 'S/User-Startup').write_text('Execute Test:run\n')
    T = L / 'runs/build'; T.mkdir(parents=True); (T / 'run').write_text(MKWB)
    shutil.copy(L / 'adf/install/Libs/68040.library', T); shutil.copy(L / 'adf/install/Libs/68040.library', setup / 'Libs')
    s = (L / 'adf/install/Update/Startup-HardDrive').read_text('latin-1'); i = s.rindex('EndCLI')
    (T / 'Startup-Sequence').write_text(s[:i] + HOOK + s[i:], 'latin-1')
    subprocess.run([sys.executable, E / 'tools/mkrdb.py', L / 'base.hdf', '1024'], check=True)
    ok = boot('build', config('build', [(setup, 'Setup', 6), (L / 'base.hdf', '', 0), (T, 'Test', -20)],
        extra=[f'floppy_drive_{i} = {L}/adf/{d}.adf' for i, d in enumerate(DISKS[:4])] + ['floppy_drive_speed = 0']), 90)
    rc = (T / 'rc.txt').read_text() if (T / 'rc.txt').exists() else ''; print(rc, end='')
    if not ok or [l.split()[1] for l in rc.splitlines()] != ['0'] * 5: (L / 'base.hdf').unlink(); sys.exit('build failed')

def run(a):
    T = L / 'runs' / a.name; H = L / f'{a.name}.hdf'
    if T.exists() or H.exists(): sys.exit(f'{a.name} is already used')
    (T / 'tmp').mkdir(parents=True); clone(L / f'{a.image}.hdf', H); clone(INST, L / 'runs' / f'{a.name}-inst')
    shutil.copy(a.script, T / 'run')
    if a.type: shutil.copy(a.type, T / 'bg')
    for f in [E.parent / 'test.cpp', E / 'tools/hello.c', *(E / 'bin').iterdir(), *map(Path, a.file)]:
        if f.is_dir(): shutil.copytree(f, T / f.name)
        else: shutil.copy(f, T)
    ok = boot(a.name, config(a.name, [(H, '', 0), (T, 'Test', -20), (L / 'runs' / f'{a.name}-inst', 'Inst', -30)],
        a.chip, a.fast, a.fast2, a.cpu, a.config), a.timeout)
    if (T / 'screen.raw').exists(): subprocess.run([sys.executable, E / 'tools/grab2png.py', T / 'screen.raw', T / 'screen.png'])
    sys.exit(not ok)

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); q = p.add_subparsers(dest='cmd', required=True)
b = q.add_parser('build'); b.add_argument('--rom', required=True); b.add_argument('--adf', required=True)
r = q.add_parser('run'); [r.add_argument(x) for x in ('name', 'image', 'script')]
r.add_argument('--type'); r.add_argument('--file', action='append', default=[]); r.add_argument('--config', action='append', default=[])
for k, v in (('chip', 2), ('fast', 128), ('fast2', 0), ('timeout', 120)): r.add_argument('--' + k, type=int, default=v)
r.add_argument('--cpu', default='68040', choices=['68040', '68020'])
c = q.add_parser('config'); c.add_argument('image')
a = p.parse_args()
if a.cmd == 'build': build(a)
elif a.cmd == 'run': run(a)
else: (L / 'shared').mkdir(parents=True, exist_ok=True); print(config(a.image, [(L / f'{a.image}.hdf', '', 0), (L / 'shared', 'Shared', -20)]), end='')
