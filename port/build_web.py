"""Build the browser version of the SDL3 port of STRONG.EXE (AD&D Stronghold) with Emscripten, as
JavaScript (asm.js-style, through wasm2js: no .wasm file), for itch.io.

    python port/build_web.py               # compile what is stale, link -> build/web/, build/StrongholdWeb.zip
    python port/build_web.py --force       # recompile everything
    python port/build_web.py --game DIR    # take the game's files from DIR (default ./game)
    python port/build_web.py --serve       # then serve build/web at http://localhost:8000/

The sources are the Windows build's (port/build.py): src/*.c unchanged, port/src and Nuked OPL3.
What differs:
  - port/web/include: the MSVC library headers the platform layer includes (io.h, direct.h, and
    conio.h for the game), as the POSIX calls;
  - port/web/port_web.c in place of port/src/port_harness.c (the state harness is Windows only);
  - the DOS memory image as LLVM wasm assembly (scripts/port_genimage.py --wasm);
  - one thread: the game runs on the page's and gives the page a turn at its poll points
    (port_sdl.c, ASYNCIFY), and port_pre.h routes reads of the BIOS clock through one of them.
The game's files (STRONG.DAT, STRONG.FLI) are packed into index.data and played from an IndexedDB
volume (port/web/pre.js), so its saves stay in the browser.  The .zip has index.html at its top:
upload it to itch.io as an HTML game ("This file will be played in the browser"), viewport 960x720.

Emscripten is the emsdk in $EMSDK, else ../emsdk beside this repository.
"""
import argparse, concurrent.futures, glob, os, shutil, subprocess, sys, zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PORT = os.path.join(ROOT, 'port')
WEB = os.path.join(PORT, 'web')
GAME = os.path.join(ROOT, 'src')
# the ports' own versions of game routines, compiled as game code (port/game/port_setup.c), and the
# game's originals renamed out of their way: the state harness still runs the originals
PGAME = os.path.join(PORT, 'game')
RENAME = {'config.c': ['init_base=game_init_base']}
OUT = os.path.join(ROOT, 'tmp', 'web')
DIST = os.path.join(ROOT, 'build', 'web')
ZIP = os.path.join(ROOT, 'build', 'StrongholdWeb.zip')
EMSDK = os.environ.get('EMSDK', os.path.join(os.path.dirname(ROOT), 'emsdk'))
SKIP = {'noovl.c', 'ovr_stubs.c'}          # overlay-manager glue: the port has no overlays
SKIP_PREFIX = 'st_globals'                 # the globals are in the memory image
SKIP_PORT = {'port_harness.c'}             # Windows only: port/web/port_web.c stands in
GAME_FILES = ['STRONG.DAT', 'STRONG.FLI']  # what the game reads; it makes STRONG.SAV\ itself
# the decompiled C's implicit conversions, as the Windows build lets them pass (port/build.py NOWARN)
NOWARN = ['-Wno-incompatible-pointer-types', '-Wno-int-conversion', '-Wno-pointer-sign',
          '-Wno-implicit-function-declaration', '-Wno-int-to-pointer-cast', '-Wno-pointer-to-int-cast',
          '-Wno-parentheses', '-Wno-dangling-else', '-Wno-unused-value', '-Wno-format',
          '-Wno-constant-conversion', '-Wno-tautological-constant-out-of-range-compare',
          '-Wno-shift-negative-value', '-Wno-switch', '-Wno-empty-body', '-Wno-return-type',
          '-Wno-macro-redefined', '-Wno-deprecated-non-prototype', '-Wno-unused-command-line-argument',
          '-Wno-tautological-pointer-compare', '-Wno-single-bit-bitfield-constant-conversion',
          '-Wno-parentheses-equality', '-Wno-incompatible-library-redeclaration', '-Wno-shift-count-overflow',
          '-Wno-array-bounds', '-Wno-implicit-int', '-Wno-non-literal-null-conversion',
          '-Wno-absolute-value', '-Wno-unsequenced']


def em_env():
    env = dict(os.environ)
    env['EMSDK'] = EMSDK
    env['EM_CONFIG'] = os.path.join(EMSDK, '.emscripten')
    py = glob.glob(os.path.join(EMSDK, 'python', '*', 'python.exe'))
    if py:
        env['EMSDK_PYTHON'] = py[0]
    node = glob.glob(os.path.join(EMSDK, 'node', '*', 'bin'))
    env['PATH'] = os.pathsep.join(node + [os.path.join(EMSDK, 'upstream', 'emscripten'), env.get('PATH', '')])
    return env


def emcc():
    d = os.path.join(EMSDK, 'upstream', 'emscripten')
    exe = next((os.path.join(d, n) for n in ('emcc.exe', 'emcc.bat', 'emcc') if os.path.exists(os.path.join(d, n))),
               os.path.join(d, 'emcc'))
    if not os.path.exists(exe):
        sys.exit('Emscripten not found: %s (set $EMSDK)' % exe)
    return exe


def sources():
    game = [p for p in sorted(glob.glob(os.path.join(GAME, '*.c')))
            if os.path.basename(p) not in SKIP and not os.path.basename(p).startswith(SKIP_PREFIX)]
    game += sorted(glob.glob(os.path.join(PGAME, '*.c')))
    port = [p for p in sorted(glob.glob(os.path.join(PORT, 'src', '*.c'))) if os.path.basename(p) not in SKIP_PORT]
    port += sorted(glob.glob(os.path.join(WEB, '*.c')))
    third = sorted(glob.glob(os.path.join(PORT, 'third_party', '*.cpp')))
    return game, port, third


def obj_of(src):
    tag = 'g_' if os.path.dirname(src) in (GAME, PGAME) else 'p_'
    return os.path.join(OUT, 'obj', tag + os.path.splitext(os.path.basename(src))[0] + '.o')


def stale(src, obj, deps):
    if not os.path.exists(obj):
        return True
    t = os.path.getmtime(obj)
    return any(os.path.getmtime(d) > t for d in [src] + deps)


def compile_one(env, src, gameopt='-O2'):
    obj = obj_of(src)
    game = os.path.dirname(src) in (GAME, PGAME)
    flags = [emcc(), '-c', '-sUSE_SDL=3', gameopt if game else '-O2', '-fno-strict-aliasing', '-fwrapv',
             '-fno-delete-null-pointer-checks']
    flags += ['-include', os.path.join(WEB, 'include', 'port_web.h')]
    flags += ['-I' + os.path.join(WEB, 'include'), '-I' + os.path.join(PORT, 'include'), '-I' + GAME,
              '-I' + os.path.join(PORT, 'src'), '-I' + os.path.join(PORT, 'third_party')]
    if game:
        # Turbo C packs every struct (byte alignment), records the game reads from files too; the
        # game's waits all go through a call (a port routine, or the clock's, see port_pre.h), so
        # unlike the threaded Windows build it may be optimized
        flags += ['-include', os.path.join(PORT, 'include', 'port_pre.h'), '-fpack-struct=1', '-DPORT_GAME=1']
        flags += NOWARN
    flags += ['-D' + d for d in RENAME.get(os.path.basename(src), [])]
    flags += ['-DPORT=1', '-o', obj, src]
    r = subprocess.run(flags, env=env, capture_output=True, text=True)
    out = '\n'.join(l for l in (r.stdout + r.stderr).splitlines() if l.strip())
    return src, r.returncode, out


def build_image(env, force):
    """the DOS memory image, generated from the Turbo C build"""
    rebuilt = os.path.join(ROOT, 'tmp', 'buildsrc', 'REBUILT.EXE')
    gen_dir = os.path.join(OUT, 'gen')
    asm = os.path.join(gen_dir, 'port_image.s')
    obj = os.path.join(OUT, 'obj', 'port_image.o')
    gen = os.path.join(ROOT, 'scripts', 'port_genimage.py')
    if not os.path.exists(rebuilt):
        print('FAIL image: %s missing (build the DOS executable first: scripts/build_standalone.py, '
              'WITH_OVERLAY=1 scripts/link_standalone.py)' % rebuilt)
        return None
    if force or not os.path.exists(asm) or os.path.getmtime(asm) < max(os.path.getmtime(rebuilt), os.path.getmtime(gen)):
        r = subprocess.run([sys.executable, gen, '--wasm', '--out', gen_dir], capture_output=True, text=True)
        print(r.stdout.strip() or r.stderr.strip())
        if r.returncode:
            return None
    if force or not os.path.exists(obj) or os.path.getmtime(obj) < os.path.getmtime(asm):
        r = subprocess.run([emcc(), '-c', '-o', obj, asm], env=env, capture_output=True, text=True)
        if r.returncode:
            print('FAIL port_image.s\n' + (r.stdout + r.stderr)[-2000:])
            return None
    return obj


def stage_game(game_dir):
    """the game's files, upper case as DOS names them, to preload at /assets/game"""
    stage = os.path.join(OUT, 'stage', 'game')
    shutil.rmtree(stage, ignore_errors=True)
    os.makedirs(stage)
    have = {n.upper(): n for n in os.listdir(game_dir)}
    for name in GAME_FILES:
        if name not in have:
            sys.exit('%s not in %s' % (name, game_dir))
        shutil.copyfile(os.path.join(game_dir, have[name]), os.path.join(stage, name))
    return stage


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--force', action='store_true')
    ap.add_argument('--jobs', type=int, default=os.cpu_count())
    ap.add_argument('--game', default=os.path.join(ROOT, 'game'))
    ap.add_argument('--serve', action='store_true')
    ap.add_argument('--gameopt', default='-O2', help='the game sources\' optimization (default -O2)')
    ap.add_argument('--debug', action='store_true',
                    help='keep function names; Module.portTrace = 1 in the console records Module.portLastStack')
    a = ap.parse_args()
    os.makedirs(os.path.join(OUT, 'obj'), exist_ok=True)
    env = em_env()
    game, port, third = sources()
    allsrc = game + port + third
    gdeps = glob.glob(os.path.join(PORT, 'include', '*.h')) + glob.glob(os.path.join(GAME, '*.h')) + \
        glob.glob(os.path.join(WEB, 'include', '*.h'))
    pdeps = glob.glob(os.path.join(PORT, 'include', '*.h')) + glob.glob(os.path.join(PORT, 'src', '*.h')) + \
        glob.glob(os.path.join(WEB, 'include', '*.h'))
    stamp = os.path.join(OUT, 'obj', 'gameopt.txt')     # the game objects' optimization
    regame = not os.path.exists(stamp) or open(stamp).read() != a.gameopt
    todo = [s for s in allsrc if a.force or (regame and s in game) or stale(s, obj_of(s), gdeps if s in game else pdeps)]
    fails = 0
    image_obj = build_image(env, a.force)
    if image_obj is None:
        fails += 1
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for src, rc, out in ex.map(lambda s: compile_one(env, s, a.gameopt), todo):
            if rc or out:
                print(('FAIL ' if rc else 'warn ') + os.path.basename(src))
                print('\n'.join('    ' + l for l in out.splitlines()[:40]))
            fails += rc != 0
    print('compiled %d, failed %d' % (len(todo), fails))
    if fails:
        sys.exit(1)
    open(stamp, 'w').write(a.gameopt)
    stage = stage_game(a.game)
    os.makedirs(DIST, exist_ok=True)
    for f in glob.glob(os.path.join(DIST, '*')):
        os.remove(f)
    html = os.path.join(DIST, 'index.html')
    cmd = [emcc(), '-O2', '-sUSE_SDL=3', '-sWASM=0', '-sASYNCIFY=1', '-sASYNCIFY_STACK_SIZE=262144',
           '-sALLOW_MEMORY_GROWTH=1', '-sINITIAL_MEMORY=67108864', '-sSTACK_SIZE=1048576',
           '-sFORCE_FILESYSTEM=1', '-sEXPORTED_RUNTIME_METHODS=FS', '-lidbfs.js',
           # wasm2js trusts the alignment the compiler assumed (a uint32_t global: HEAP32[addr >> 2]),
           # but the game's globals and records sit at their DOS addresses, odd ones too: every load
           # and store is made byte-aligned, and wasm2js splits the ones it cannot prove aligned
           '-sBINARYEN_EXTRA_PASSES=--dealign',
           '-Wno-deprecated'] + (['--profiling-funcs', '-sASSERTIONS=1'] if a.debug else []) + [
           '--pre-js', os.path.join(WEB, 'pre.js'), '--shell-file', os.path.join(WEB, 'shell.html'),
           '--preload-file', stage.replace('\\', '/') + '@/assets/game',
           '-o', html] + [obj_of(s) for s in allsrc] + [image_obj]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    out = '\n'.join(l for l in (r.stdout + r.stderr).splitlines() if l.strip())
    if out:
        print(out[-6000:])
    print('link %s -> %s' % ('ok' if r.returncode == 0 else 'FAILED', html))
    if r.returncode:
        sys.exit(r.returncode)
    with zipfile.ZipFile(ZIP, 'w', zipfile.ZIP_DEFLATED) as z:
        for f in sorted(os.listdir(DIST)):
            z.write(os.path.join(DIST, f), f)
    for f in sorted(os.listdir(DIST)):
        print('  %-12s %9d' % (f, os.path.getsize(os.path.join(DIST, f))))
    print('itch.io upload: %s (%d bytes)' % (ZIP, os.path.getsize(ZIP)))
    if a.serve:
        subprocess.run([sys.executable, '-m', 'http.server', '8000', '--directory', DIST])


if __name__ == '__main__':
    main()
