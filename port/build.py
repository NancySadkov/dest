"""Build the SDL3 port of STRONG.EXE (AD&D Stronghold) with Visual Studio 2022, 32-bit x86.

    python port/build.py               # compile what is stale, link -> tmp/port/StrongSDL.exe
    python port/build.py --force       # recompile everything
    python port/build.py --only a.c b.c  # compile only these (game or port sources), then link
    python port/build.py --release     # also build/StrongSDL.exe: windowed, plays from the folder it is in

The game sources are src/*.c, unchanged; the port compiles them as C with
port/include ahead of the system headers (the Turbo C headers MSVC lacks: dos.h, mem.h, alloc.h,
dir.h) and port/include/port_pre.h forced in, and links them with port/src (the platform layer:
DOS memory, VGA, keyboard, mouse, timer, DIGPAK/MIDPAK, the assembly routines, the harness) and
port/third_party (Nuked OPL3).  32-bit x86 on purpose: far pointers stay 4 bytes and long 32 bits,
so every record keeps its DOS layout (structs are packed in st_types.h).

SDL3 is the static x86 library under tools/sdl3-x86 (include/, lib/SDL3-static.lib), copied from
re-mm's build; $SDL3_DIR overrides.  Visual Studio is found through $VCVARSALL.
"""
import argparse, concurrent.futures, glob, json, os, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = os.path.join(ROOT, 'port')
GAME = os.path.join(ROOT, 'src')
# the ports' own versions of game routines, compiled as game code (port/game/port_setup.c), and the
# game's originals renamed out of their way: the state harness still runs the originals
PGAME = os.path.join(PORT, 'game')
RENAME = {'config.c': ['init_base=game_init_base']}
OUT = os.path.join(ROOT, 'tmp', 'port')
SDL = os.environ.get('SDL3_DIR', os.path.join(ROOT, 'tools', 'sdl3-x86'))
VCVARS = os.environ.get('VCVARSALL', r'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat')
SKIP = {'noovl.c', 'ovr_stubs.c'}          # overlay-manager glue: the port has no overlays
# the game's globals: the port takes them, at their DOS addresses, from the rebuild's data image
# (scripts/port_genimage.py -> tmp/port/gen/port_image.asm)
SKIP_PREFIX = 'st_globals'
SYSLIBS = ['kernel32.lib', 'user32.lib', 'gdi32.lib', 'winmm.lib', 'imm32.lib', 'ole32.lib', 'oleaut32.lib',
           'version.lib', 'uuid.lib', 'advapi32.lib', 'setupapi.lib', 'shell32.lib', 'cfgmgr32.lib']
# warnings the decompiled C raises by design (implicit int conversions, unreferenced labels...)
NOWARN = ['/wd4244', '/wd4245', '/wd4018', '/wd4146', '/wd4102', '/wd4101', '/wd4996', '/wd4047', '/wd4024',
          '/wd4113', '/wd4133', '/wd4142', '/wd4554', '/wd4267', '/wd4305', '/wd4309', '/wd4057', '/wd4127',
          '/wd4100', '/wd4189', '/wd4706', '/wd4701', '/wd4703', '/wd4214', '/wd4115', '/wd4131', '/wd4204']


def msvc_env():
    cache = os.path.join(OUT, 'msvc_env.json')
    if os.path.exists(cache):
        return json.load(open(cache))
    r = subprocess.run('"%s" x86 >nul && set' % VCVARS, shell=True, capture_output=True, text=True)
    env = dict(l.split('=', 1) for l in r.stdout.splitlines() if '=' in l)
    if 'INCLUDE' not in env:
        sys.exit('vcvarsall failed: %s' % VCVARS)
    json.dump(env, open(cache, 'w'))
    return env


def tool(env, name):
    import shutil
    path = env.get('Path') or env.get('PATH')
    exe = shutil.which(name, path=path)
    if not exe:
        sys.exit('%s not found in the Visual Studio environment' % name)
    return exe


def sources():
    game = [p for p in sorted(glob.glob(os.path.join(GAME, '*.c')))
            if os.path.basename(p) not in SKIP and not os.path.basename(p).startswith(SKIP_PREFIX)]
    game += sorted(glob.glob(os.path.join(PGAME, '*.c')))
    port = sorted(glob.glob(os.path.join(PORT, 'src', '*.c')))
    third = sorted(glob.glob(os.path.join(PORT, 'third_party', '*.cpp')))
    return game, port, third


def obj_of(src):
    tag = 'g_' if os.path.dirname(src) in (GAME, PGAME) else 'p_'
    return os.path.join(OUT, 'obj', tag + os.path.splitext(os.path.basename(src))[0] + '.obj')


def stale(src, obj, deps):
    if not os.path.exists(obj):
        return True
    t = os.path.getmtime(obj)
    return any(os.path.getmtime(d) > t for d in [src] + deps)


def compile_one(env, src, debug):
    obj = obj_of(src)
    game = os.path.dirname(src) in (GAME, PGAME)
    flags = [tool(env, 'cl'), '/nologo', '/c', '/MT', '/Zi', '/FS', '/Fd' + os.path.join(OUT, 'obj', 'vc.pdb'),
             '/W3', '/utf-8', '/Gy']
    # the game unoptimized: it waits on memory the clock and the drivers change behind its back
    # (BIOS ticks, DigIsPlaying), which the optimizer would read once
    flags += ['/Od'] if game or debug else ['/O2']
    flags += NOWARN
    flags += ['/I' + os.path.join(PORT, 'include'), '/I' + GAME, '/I' + os.path.join(SDL, 'include'),
              '/I' + os.path.join(PORT, 'third_party')]
    if game:
        # /Zp1: Turbo C packs every struct (byte alignment), records the game reads from files too
        flags += ['/TC', '/FI' + os.path.join(PORT, 'include', 'port_pre.h'), '/Gh', '/Zp1', '/DPORT_GAME=1']
    elif src.endswith('.cpp'):
        flags += ['/TP', '/EHsc']
    else:
        flags += ['/TC']
    flags += ['/D' + d for d in RENAME.get(os.path.basename(src), [])]
    flags += ['/DPORT=1', '/D_CRT_SECURE_NO_WARNINGS', '/Fo' + obj, src]
    r = subprocess.run(flags, env=env, capture_output=True, text=True)
    out = '\n'.join(l for l in r.stdout.splitlines() if l.strip() and l.strip() != os.path.basename(src))
    return src, r.returncode, out


def build_image(env, force):
    """the DOS memory image: generated from the Turbo C build, assembled with MASM"""
    rebuilt = os.path.join(ROOT, 'tmp', 'buildsrc', 'REBUILT.EXE')
    asm = os.path.join(OUT, 'gen', 'port_image.asm')
    obj = os.path.join(OUT, 'obj', 'port_image.obj')
    gen = os.path.join(ROOT, 'scripts', 'port_genimage.py')
    if not os.path.exists(rebuilt):
        print('FAIL image: %s missing (build the DOS executable first: scripts/build_standalone.py, '
              'WITH_OVERLAY=1 scripts/link_standalone.py)' % rebuilt)
        return None
    if force or not os.path.exists(asm) or os.path.getmtime(asm) < max(os.path.getmtime(rebuilt), os.path.getmtime(gen)):
        r = subprocess.run([sys.executable, gen], capture_output=True, text=True)
        print(r.stdout.strip() or r.stderr.strip())
        if r.returncode:
            return None
    if force or not os.path.exists(obj) or os.path.getmtime(obj) < os.path.getmtime(asm):
        r = subprocess.run([tool(env, 'ml'), '/nologo', '/c', '/coff', '/Fo' + obj, asm], env=env,
                           capture_output=True, text=True)
        if r.returncode:
            print('FAIL port_image.asm\n' + r.stdout[-2000:])
            return None
    return obj


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--force', action='store_true')
    ap.add_argument('--debug', action='store_true')
    ap.add_argument('--only', nargs='*')
    ap.add_argument('--jobs', type=int, default=os.cpu_count())
    ap.add_argument('--nolink', action='store_true')
    ap.add_argument('--release', action='store_true',
                    help='also link a windowed (no console) build/StrongSDL.exe to drop into the game folder')
    a = ap.parse_args()
    os.makedirs(os.path.join(OUT, 'obj'), exist_ok=True)
    env = msvc_env()
    game, port, third = sources()
    allsrc = game + port + third
    deps = glob.glob(os.path.join(PORT, 'include', '*.h')) + glob.glob(os.path.join(GAME, '*.h'))
    if a.only:
        todo = [s for s in allsrc if os.path.basename(s) in a.only]
    else:
        todo = [s for s in allsrc if a.force or stale(s, obj_of(s), deps if s in game else
                                                     glob.glob(os.path.join(PORT, 'include', '*.h')) +
                                                     glob.glob(os.path.join(PORT, 'src', '*.h')))]
    fails = 0
    image_obj = build_image(env, a.force)
    if image_obj is None:
        fails += 1
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for src, rc, out in ex.map(lambda s: compile_one(env, s, a.debug), todo):
            if rc or out:
                print(('FAIL ' if rc else 'warn ') + os.path.basename(src))
                print('\n'.join('    ' + l for l in out.splitlines()[:40]))
            fails += rc != 0
    print('compiled %d, failed %d' % (len(todo), fails))
    if fails or a.nolink:
        sys.exit(1 if fails else 0)
    exe = os.path.join(OUT, 'StrongSDL.exe')
    objs = [obj_of(s) for s in allsrc] + [image_obj]
    # /OPT:NOREF: the routines the game never calls stay in, for the harness's `invoke`
    cmd = [tool(env, 'link'), '/nologo', '/DEBUG', '/SUBSYSTEM:CONSOLE', '/OUT:' + exe, '/MAP:' + os.path.join(OUT, 'StrongSDL.map'),
           '/OPT:NOREF', '/INCREMENTAL:NO', '/BASE:0x5C000000', '/DYNAMICBASE:NO'] + objs + [os.path.join(SDL, 'lib', 'SDL3-static.lib')] + SYSLIBS
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    lines = [l for l in r.stdout.splitlines() if l.strip()]
    print("\n".join(lines[:4000]))
    print('link %s -> %s' % ('ok' if r.returncode == 0 else 'FAILED', exe))
    if r.returncode == 0 and a.release:
        # the same objects, linked as a Windows program: no console window, no debug info
        dist = os.path.join(ROOT, 'build')
        os.makedirs(dist, exist_ok=True)
        rel = os.path.join(dist, 'StrongSDL.exe')
        cmd = [tool(env, 'link'), '/nologo', '/SUBSYSTEM:WINDOWS', '/OUT:' + rel, '/OPT:NOREF', '/INCREMENTAL:NO',
               '/BASE:0x5C000000', '/DYNAMICBASE:NO'] + objs + [os.path.join(SDL, 'lib', 'SDL3-static.lib')] + SYSLIBS
        r = subprocess.run(cmd, env=env, capture_output=True, text=True)
        print("\n".join(l for l in r.stdout.splitlines() if l.strip()))
        print('link %s -> %s' % ('ok' if r.returncode == 0 else 'FAILED', rel))
    sys.exit(r.returncode)


if __name__ == '__main__':
    main()
