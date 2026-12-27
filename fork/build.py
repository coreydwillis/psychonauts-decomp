#!/usr/bin/env python3
"""Combine DrDecki's lists with ours and write what GitHub shows for this fork.

DrDecki's files stay as they are. What this fork adds is in files of its own:

    fork/matches.csv   functions that match because of src/game_extra
    fork/names.csv     function names that engine/names.csv doesn't have
    fork/readme.md     what our README says on top of DrDecki's

usage: python3 fork/build.py           writes .github/README.md and fork/progress.svg
       python3 fork/build.py --check   only says whether they are up to date
       python3 fork/build.py --list functions.csv
                                       also writes the combined function list
"""
import argparse
import csv
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FIELDS = ["address", "size", "origin", "name", "status", "object"]
OUTPUTS = [".github/README.md", "fork/progress.svg"]


def read_csv(path):
    with open(path, newline="", encoding="utf-8") as f:
        return list(csv.DictReader(f))


def real_name(name):
    """the same as in tools/objmatch.py, which can't be imported without pefile"""
    name = re.sub(r"_[0-9a-f]{8}$", "", name) if not name.startswith("Func_") else ""
    return re.sub(r"(\w+)::(Con|De)struct$",
                  lambda m: "%s::%s%s" % (m.group(1), "~" if m.group(2) == "De" else "", m.group(1)), name)


def is_first_pass(row):
    return row["object"].startswith("firstpass/")


class Lists:
    """DrDecki's function list, ours and both together"""

    def __init__(self, root):
        self.upstream = read_csv(root / "engine/functions.csv")
        self.matches = {r["address"]: r for r in read_csv(root / "fork/matches.csv")}
        upstream_names = {r["address"]: r["name"] for r in read_csv(root / "engine/names.csv")}
        own_names = {r["address"]: r["name"] for r in read_csv(root / "fork/names.csv")}
        self.names = {**own_names, **upstream_names}
        # names that DrDecki has as well now
        self.known_names = sorted(set(own_names) & set(upstream_names))
        self.combined = []
        for r in self.upstream:
            r = dict(r)
            mine = self.matches.get(r["address"])
            if mine and (r["status"] != "matching" or is_first_pass(r)):
                r.update(name=mine["name"], status="matching", object=mine["object"])
            elif r["address"] in own_names and r["address"] not in upstream_names and (not r["status"] or is_first_pass(r)):
                r["name"] = real_name(own_names[r["address"]])
            self.combined.append(r)
        # functions that DrDecki's own readable code matches as well now
        self.covered = [r for r in self.upstream
                        if r["address"] in self.matches and r["status"] == "matching" and not is_first_pass(r)]


def stats(rows, names):
    """the numbers in the README"""
    size = lambda some: 100.0 * sum(int(r["size"]) for r in some) / sum(int(r["size"]) for r in rows)
    matching = [r for r in rows if r["status"] == "matching"]
    first = [r for r in matching if is_first_pass(r)]
    named = [r for r in rows if r["address"] in names]
    script = [r for r in matching if r["name"].endswith("_impl")]
    # 16 script functions have no wrapper, so they are called by their plain name and are left out
    return {
        "total": len(rows),
        "matching": len(matching),
        "matching_pct": "%.2f" % (100.0 * len(matching) / len(rows)),
        "code_pct": "%.2f" % size(matching),
        "first": len(first),
        "first_pct": "%.2f" % size(first),
        "first_named": sum(1 for r in first if r["address"] in names),
        "readable_pct": "%.2f" % size([r for r in matching if not is_first_pass(r)]),
        "named": len(named),
        "named_pct": "%.2f" % size(named),
        "named_open": sum(1 for r in named if not r["status"]),
        "script": sum(1 for r in script if not is_first_pass(r)),
        "script_first": sum(1 for r in script if is_first_pass(r)),
    }


# Where DrDecki's README has numbers, and what they are with our functions
NUMBERS = [
    ("the engine badge",
     r"badge/Engine-[\d.]+%25%20\(\d+%2F\d+\)", "badge/Engine-{matching_pct}%25%20({matching}%2F{total})"),
    ("the engine code badge",
     r"badge/Engine%20code-[\d.]+%25", "badge/Engine%20code-{code_pct}%25"),
    ("the engine row",
     r"\| Engine \| \d+ / \d+ functions \([\d.]+ %\), [\d.]+ % of the code \|",
     "| Engine | {matching} / {total} functions ({matching_pct} %), {code_pct} % of the code |"),
    ("the first pass row",
     r"\| of these: first pass \| \d+ functions, [\d.]+ % of the code \| `src/firstpass`, \d+ of them with their real name,",
     "| of these: first pass | {first} functions, {first_pct} % of the code | `src/firstpass`, without the {replaced} that "
     "`src/game_extra` has its own version of. {first_named} have their real name,"),
    ("the names row",
     r"\| Known by name \| \d+ functions, [\d.]+ % of the code \| `engine/names.csv`, \d+ of these don't match yet",
     "| Known by name | {named} functions, {named_pct} % of the code | `engine/names.csv` and `fork/names.csv`, "
     "{named_open} of these don't match yet"),
    ("the sentence about the first pass",
     r"and \d+ are first pass code\. Without the first pass [\d.]+ % of the code matches",
     "and {first} are first pass code. Without the first pass {readable_pct} % of the code matches"),
    ("the number of script functions",
     r"\d+ of the 1134 real functions match so far", "{script} of the 1134 real functions match so far"),
    ("the script functions in the first pass",
     r"but (?:more than )?\d+ of those have a first pass version", "but {script_first} of those have a first pass version"),
]


def additions(text):
    """fork/readme.md: [(what to do, how a line in DrDecki's README starts, our text)]"""
    parts = re.split(r"^<!-- (after|before|replace): (.*) -->\n", text, flags=re.M)[1:]
    return [(parts[i], parts[i + 1], parts[i + 2].strip("\n")) for i in range(0, len(parts), 3)]


def readme(upstream, own, lists):
    """DrDecki's README with our numbers and text. Returns it and what no longer fits."""
    problems = []
    numbers = stats(lists.combined, lists.names)
    numbers["replaced"] = sum(1 for a, b in zip(lists.upstream, lists.combined) if is_first_pass(a) and not is_first_pass(b))
    text = upstream
    for where, pattern, new in NUMBERS:
        text, n = re.subn(pattern, lambda m: new.format(**numbers), text)
        if n != 1:
            problems.append("%s in DrDecki's README is gone or worded in another way, so its numbers are DrDecki's and not ours" % where)
    lines = text.split("\n")
    for what, anchor, new in additions(own):
        at = [i for i, line in enumerate(lines) if line.startswith(anchor)]
        if len(at) != 1:
            if what == "replace":
                problems.append("no single line of DrDecki's README starts like this any more, so ours was left out: `%s`" % anchor)
            else:
                problems.append("no single line of DrDecki's README starts like this any more, so our text went to the end: `%s`" % anchor)
                lines = "\n".join(lines).rstrip("\n").split("\n") + ["", new, ""]
        elif what == "replace":
            lines[at[0]:at[0] + 1] = new.split("\n")
        elif anchor.startswith("|"):
            i = at[0] + (what == "after")
            lines[i:i] = new.split("\n")
        elif what == "after":
            lines[at[0] + 1:at[0] + 1] = ["", new]
        else:
            lines[at[0]:at[0]] = [new, ""]
    text = "\n".join(lines).replace("](engine/progress.svg)", "](fork/progress.svg)")
    # it is one folder further down than DrDecki's
    text = re.sub(r"\]\((?!https?:|mailto:|#|/)", "](../", text)
    note = "<!-- Written by fork/build.py from README.md and fork/readme.md. Change fork/readme.md, not this file. -->\n"
    return note + text, problems


def write_list(rows, path):
    with open(path, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, FIELDS, lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


def generate(root):
    """{path: content} for OUTPUTS, the lists, and what needs a look"""
    lists = Lists(root)
    page, problems = readme((root / "README.md").read_text(encoding="utf-8"),
                            (root / "fork/readme.md").read_text(encoding="utf-8"), lists)
    with tempfile.TemporaryDirectory() as tmp:
        table, svg = Path(tmp) / "functions.csv", Path(tmp) / "progress.svg"
        write_list(lists.combined, table)
        # always the tool of this checkout, not one from an update that nobody has read yet,
        # and -I keeps it from importing other files in tools/
        subprocess.run([sys.executable, "-I", str(ROOT / "tools/progressmap.py"), str(table), str(svg)],
                       check=True, stdout=subprocess.DEVNULL)
        return {OUTPUTS[0]: page, OUTPUTS[1]: svg.read_text(encoding="utf-8")}, lists, problems


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true", help="write nothing, fail if a file is out of date")
    ap.add_argument("--list", metavar="FILE", help="write the combined function list to this file")
    args = ap.parse_args()
    out, lists, problems = generate(ROOT)
    for p in problems:
        print("look at this:", p)
    if args.list:
        write_list(lists.combined, args.list)
    stale = []
    for name, content in out.items():
        path = ROOT / name
        if path.exists() and path.read_text(encoding="utf-8") == content:
            continue
        stale.append(name)
        if not args.check:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content, encoding="utf-8", newline="\n")
    n = stats(lists.combined, lists.names)
    print("engine: %(matching)d of %(total)d functions (%(matching_pct)s %%), %(code_pct)s %% of the code" % n)
    if args.check and stale:
        sys.exit("out of date: %s. Run python3 fork/build.py and commit them." % ", ".join(stale))
    print("written: " + ", ".join(stale) if stale else "up to date")


if __name__ == "__main__":
    main()
