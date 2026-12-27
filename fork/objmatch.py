#!/usr/bin/env python3
"""tools/objmatch.py for this fork: finds the functions of src/game_extra as well.

src/game_extra has classes and functions that src/game and src/firstpass have too, so the
two are compared one after the other and don't share the addresses they find.

usage: python3 fork/objmatch.py Psychonauts.exe build/*/*.obj [--write]

--write stores the matches of src/game_extra in fork/matches.csv, without those that
DrDecki's own readable code has too. DrDecki's list, engine/functions.csv, is only read:
DrDecki's own tool writes that one."""
import argparse
import csv
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
import objmatch  # noqa: E402  (tools/objmatch.py)

MATCHES = ROOT / "fork/matches.csv"


class Image(bytes):
    """The program in memory. Literals are looked up at whatever address a candidate has,
    which can be before the start, where Python would count from the end."""

    def __getitem__(self, i):
        if isinstance(i, slice) and i.start is not None and i.start < 0:
            return b""
        return bytes.__getitem__(self, i)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("exe")
    ap.add_argument("objs", nargs="+")
    ap.add_argument("--write", action="store_true", help="store the matches of src/game_extra in fork/matches.csv")
    ap.add_argument("-v", action="store_true", help="list the functions of src/game_extra that don't match")
    args = ap.parse_args()
    exe = objmatch.Exe(args.exe)
    exe.image = Image(exe.image)
    functions = str(ROOT / "engine/functions.csv")
    starts = objmatch.load_starts(functions)
    names = objmatch.load_names(str(ROOT / "engine/names.csv"))
    objs = [objmatch.ObjFile(p) for p in args.objs]
    extra = [o for o in objs if Path(o.path.replace("\\", "/")).parent.name == "game_extra"]
    library = [o for o in objs if objmatch.is_library(o)]
    rest = [o for o in objs if o not in extra and o not in library]

    theirs, _, known = objmatch.run(exe, rest, None, objmatch.load_init_starts(str(ROOT / "engine/initializers.csv")), starts, names)
    theirs.update(objmatch.run_library(exe, library, known)[0])
    ours, candidates, _ = objmatch.run(exe, extra, None, None, starts, None)

    rows = {int(r["address"], 16): r for r in csv.DictReader(open(functions))}
    stubs = objmatch.import_stubs(exe, rows.values())
    found = {}
    for (path, name), va in ours.items():
        if va in rows and va not in found:
            found[va] = (objmatch.demangle(name), "game_extra/" + os.path.basename(path)[:-4] + ".cpp")
    if args.v:
        for path, name in candidates:
            if (path, name) not in ours:
                print("no match: %-24s %s" % (os.path.basename(path), name))
    first = {va for (path, _), va in theirs.items() if objmatch.object_name(path).startswith("firstpass/")}
    readable = (set(theirs.values()) - first) | set(stubs)
    if args.write:
        with open(MATCHES, "w", newline="") as f:
            w = csv.writer(f, lineterminator="\n")
            w.writerow(["address", "name", "object"])
            for va in sorted(set(found) - readable):
                w.writerow([rows[va]["address"], *found[va]])
    listed = {va for va, r in rows.items() if r["status"] == "matching"}
    everything = (set(theirs.values()) | set(stubs) | set(found)) & set(rows)
    print("DrDecki's code:   %d functions, %d in the list" % (len((readable | first) & set(rows)), len(listed)))
    print("src/game_extra:   %d functions, %d of them not in DrDecki's readable code, %d not in the list at all"
          % (len(found), len(set(found) - readable), len(set(found) - listed)))
    print("engine:           %d of %d functions (%.2f %%)" % (len(everything), len(rows), 100.0 * len(everything) / len(rows)))
    if listed - set(theirs.values()) - set(stubs):
        print("in DrDecki's list but not found: %d" % len(listed - set(theirs.values()) - set(stubs)))


if __name__ == "__main__":
    main()
