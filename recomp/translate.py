#!/usr/bin/env python3
"""Translate your own Psychonauts.exe into C.

The output is a copy of the game's program in another form. Keep it private:
write it under build/ or .local/, which Git ignores.
"""
import argparse
import os
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from emit import Emitter  # noqa: E402
from image import Image, Program, map_starts  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]

# Replaced by hand in runtime/native.c.
NATIVE = (0x00406930,)
# Where a script thread moves to its own stack.
SWITCHES = (0x005CE9B8,)
# Conditions that a plugin can turn into always true: address -> bit, as in runtime/plugin.h.
# The first five are where the game asks whether the debug menu is open. It keeps running behind that menu.
# The last skips the box that says the game was paused while you were away.
CHOICES = {0x004FBEA3: 1, 0x004FD1B2: 1, 0x005035B2: 1, 0x00653901: 1, 0x0066D9F7: 1, 0x00506FC0: 2}
# Functions that a plugin can answer in the game's place, see answer() in runtime/plugin.c.
# ELoadSaveGame::CanSaveGameInSlot, which the game asks before every save.
# The rest draw something that a plugin can leave out or change first: ESpriteManager::PreprocessAll, and GameApp's
# renderGlareToScreen, renderPsychedelicToScreen and ApplyDistortionToScreen.
QUESTIONS = (0x00553C40, 0x0047D010, 0x00511E40, 0x0050F930, 0x00517420)
# Instructions that a plugin can turn off: address -> bit, as in runtime/plugin.h.
# In ECamera::UpdateChaseCamera, `and cl, 0xFB` forgets the height you gave the camera whenever Raz moves.
SKIPS = {0x004DCCAF: 4}
# The game's sound engine and its driver. Taken from the game folder.
SOUND = ('isactwin.dll', 'AudioDrv.dll')


def sound_files(folder):
    """The sound DLLs, whatever the case of their names, or none if one is missing."""
    found = {p.name.lower(): p for p in folder.iterdir()}
    return [found[n.lower()] for n in SOUND] if all(n.lower() in found for n in SOUND) else []


def private_directory(path):
    path = Path(path).resolve()
    inside = path.is_relative_to(ROOT)
    if inside and path.relative_to(ROOT).parts[:1] not in (('build',), ('.local',)):
        raise SystemExit('write the translated program under build/ or .local/')
    return path


def write_if_changed(path, text):
    if not path.exists() or path.read_text() != text:
        path.write_text(text)


def translate(program, out, files=64, overrides=(), progress=lambda done: None):
    """Write the C files. Functions in `overrides` are declared but not translated."""
    out.mkdir(parents=True, exist_ok=True)
    slots = sorted(program.image.imports)
    program.import_index = {slot: i for i, slot in enumerate(slots)}
    emitter = Emitter(program)
    total = sum(len(f.insns) for s, f in program.functions.items() if s not in overrides) or 1
    names, chunk, count = [], [], 0

    def flush():
        nonlocal chunk
        if chunk:
            name = 'guest_%02d.c' % len(names)
            write_if_changed(out / name, '#include "guest.h"\n\n' + '\n'.join(chunk))
            names.append(name)
            chunk = []
            progress(count / total)

    for start in sorted(program.functions):
        if start in overrides:
            continue
        fn = program.functions[start]
        chunk.append(emitter.function(fn))
        count += len(fn.insns)
        if count >= total * (len(names) + 1) / files:
            flush()
    flush()
    # rc_call takes a second argument, so this can't be a guaranteed tail call.
    tail = '#define RC_TAIL_CALL(va) do { rc_call(c, va); return; } while (0)\n'
    write_if_changed(out / 'guest.h', '#include "cpu.h"\n' + tail + ''.join(
        'void sub_%08x(Cpu *restrict c);\n' % s for s in sorted(program.functions)))
    rows = ['    {0x%08xu, sub_%08x},' % (s, s) for s in sorted(program.functions)]
    thunks = ['    {0x%08xu, %du},' % (va, program.import_index[slot])
              for va, slot in sorted(program.thunks.items())]
    imports = ['    {0x%08xu, "%s", "%s"},' % (s, *program.image.imports[s]) for s in slots]
    write_if_changed(out / 'guest_tables.c', '\n'.join([
        '#include "guest.h"', '#include "runtime.h"', '',
        'const u32 rc_entry = 0x%08xu;' % program.image.entry,
        'const u32 rc_exe_crc = 0x%08xu;' % program.image.crc,
        'const RcFunction rc_functions[] = {', *rows, '    {0, 0}', '};',
        'const RcThunk rc_thunks[] = {', *thunks, '    {0, 0}', '};',
        'const RcModule rc_modules[] = {', *('    {"%s", 0x%08xu, 0x%08xu, 0x%08xu},' % m for m in program.image.modules),
        '    {0, 0, 0, 0}', '};',
        'const RcImport rc_imports[] = {', *imports, '    {0, 0, 0}', '};', '']))
    names.append('guest_tables.c')
    for old in out.glob('guest_[0-9]*.c'):
        if old.name not in names:
            old.unlink()
    write_if_changed(out / 'guest.cmake', 'set(GUEST_SOURCES\n%s)\n' % ''.join(
        '    "${CMAKE_CURRENT_LIST_DIR}/%s"\n' % n for n in names))
    return emitter


def report_progress():
    """Print a line per percent. Brain Tumbler reads them for its progress bar."""
    last = 0

    def report(done, start, end):
        nonlocal last
        percent = int(start + (end - start) * done)
        if percent > last:
            last = percent
            print('Translated %d%%' % percent, flush=True)
    return report


def main():
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('exe', help='your Steam or GOG Psychonauts.exe')
    ap.add_argument('--out', default=str(ROOT / 'build' / 'recomp' / 'guest'))
    ap.add_argument('--map', default=str(ROOT / 'engine' / 'functions.csv'))
    ap.add_argument('--files', type=int, default=64, help='number of C files to split into')
    ap.add_argument('--override', action='append', default=[], type=lambda s: int(s, 16),
                    metavar='ADDRESS', help='leave this function to a native replacement')
    args = ap.parse_args()
    out = private_directory(args.out)
    image = Image.from_pe(args.exe)
    dlls = sound_files(Path(args.exe).resolve().parent)
    if not dlls:
        print('The game folder has not all of %s: no sound.' % ', '.join(SOUND))
    for path in dlls:
        image.add_dll(path)
    program = Program(image, map_starts(args.map), SWITCHES, CHOICES, QUESTIONS, SKIPS)
    report = report_progress()
    program.discover(lambda done: report(done, 0, 80))     # takes most of the time
    missing = [a for a in args.override if a not in program.functions]
    if missing:
        ap.error('no function at ' + ', '.join('0x%08x' % a for a in missing))
    emitter = translate(program, out, args.files, {*NATIVE, *args.override},
                        lambda done: report(done, 80, 100))
    insns = sum(len(f.insns) for f in program.functions.values())
    print('%d functions, %d instructions, %d import thunks -> %s'
          % (len(program.functions), insns, len(program.thunks), os.path.relpath(out)))
    for va, m, ops, why in emitter.unsupported:
        print('  not translated: 0x%08x %s %s (%s)' % (va, m, ops, why))


if __name__ == '__main__':
    main()
