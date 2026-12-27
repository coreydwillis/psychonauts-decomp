#!/usr/bin/env python3
"""Bring DrDecki's new commits to this fork without touching our files.

.github/workflows/sync.yml runs this every day. It can be run by hand too, in a clone with
the whole history:

    python3 fork/sync.py merge UPSTREAM --out DIR
        builds a merge of UPSTREAM (a commit of DrDecki's) into HEAD as a commit of its own,
        without changing the checkout. DIR gets the text for the pull request and result.json.
    python3 fork/sync.py check
        fails if a file that belongs to DrDecki was changed here.
    python3 fork/sync.py overlap
        lists the functions that match in src/game_extra and in DrDecki's own code.

    python3 fork/sync.py publish --out DIR
        pushes the merge to the branch sync/drdecki and opens the pull request. When nothing
        needs a look it starts the checks, waits for them and merges the pull request, unless
        AUTO_MERGE is "off". What needs a look is flagged: a comment on the pull request that
        mentions the owner of the repository, and assigns it. Only the workflow needs this.
    python3 fork/sync.py problem / solved
        flags what stopped the workflow in an issue, and closes that issue when it works again.

fork/upstream.txt has the commit of DrDecki's that was brought in last.

Nothing from UPSTREAM is ever run or checked out, it is only copied from one place in Git to
another. The rules are the same for every file:

    only DrDecki changed it      DrDecki's version comes in
    it is in fork/ours.txt       ours stays, DrDecki's is left out and the pull request says so
    both changed it              merged if the changes don't touch each other, otherwise DrDecki's
                                 version comes in and the pull request shows our lines
"""
import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "fork"))
import build  # noqa: E402  (fork/build.py)

UPSTREAM_URL = "https://github.com/DrDecki/psychonauts-decomp"
OUR_REPO = os.environ.get("GITHUB_REPOSITORY", "coreydwillis/psychonauts-decomp")
OUR_BRANCH = "main"
RECORD = "fork/upstream.txt"
OWNER = OUR_REPO.split("/")[0]
SYNC_BRANCH = "sync/drdecki"
ISSUE = "The update from DrDecki is stuck"
BOT = "41898282+github-actions[bot]@users.noreply.github.com"
SHARED = {".gitignore"}     # DrDecki's files that have lines of ours, see .gitattributes
# Lines that we add to a file of DrDecki's, because everything that uses the file needs them there: DrDecki's line above
# them, and ours. Only add whole lines, so updates still fit. When DrDecki has them too, take the entry out and use
# DrDecki's version of the file.
ADDED = {
    # The game's table has a row for each of the four opcodes that Double Fine added to Lua. Without them those rows are all
    # zero, so the stack size comes out wrong, and scripts with many locals break.
    "src/lua/lcode.c": ("  {iAB, VD, 0}\t/* OP_CLOSURE */\n", """\
  /* Double Fine's own opcodes, added by this fork, see ADDED in fork/sync.py */
  ,{iU, 0, 0}\t/* OP_EXTARG */
  ,{iS, 0, 0}\t/* OP_EXTARGS */
  ,{iAB, 0, 0}\t/* OP_CALLX */
  ,{iU, VD, 0}\t/* OP_CLOSUREX */
"""),
}
REGULAR = ("100644", "100755")
CHECKS = "ci.yml"
RUNS_HERE = "tools/progressmap.py"      # DrDecki's only file that the workflow runs, so a person reads changes to it
WAIT = float(os.environ.get("SYNC_WAIT", "20"))
LIMIT = 60000               # GitHub cuts pull request texts at 65536 characters


def git(*args, data=None, env=None, check=True):
    r = subprocess.run(["git", *args], input=data, stdout=subprocess.PIPE,
                       stderr=subprocess.PIPE, env={**os.environ, **(env or {})})
    if check and r.returncode:
        raise SystemExit("git %s: %s" % (" ".join(args), r.stderr.decode(errors="replace").strip()))
    return r.stdout if check else r


def line(*args, **kw):
    return git(*args, **kw).decode().strip()


def tree(commit):
    """path -> (mode, blob)"""
    out = {}
    for entry in git("ls-tree", "-r", "-z", "--full-tree", commit).split(b"\0"):
        if entry:
            info, path = entry.split(b"\t", 1)
            mode, _, blob = info.decode().split()
            out[path.decode("utf-8", "surrogateescape")] = (mode, blob)
    return out


def load_ours():
    lines = (ROOT / "fork/ours.txt").read_text(encoding="utf-8").split("\n")
    return [l.strip() for l in lines if l.strip() and not l.startswith("#")]


def is_ours(path, ours):
    return any(path == o or (o.endswith("/") and path.startswith(o)) for o in ours)


def is_ancestor(a, b):
    return git("merge-base", "--is-ancestor", a, b, check=False).returncode == 0


def last_update(commit):
    """DrDecki's commit that was brought in last"""
    sha = line("cat-file", "blob", "%s:%s" % (commit, RECORD))
    if not re.fullmatch("[0-9a-f]{40}", sha):
        raise SystemExit("%s should have one commit in it, not %r" % (RECORD, sha))
    if git("cat-file", "-e", sha + "^{commit}", check=False).returncode:
        # only missing when an update was squashed
        git("fetch", "--no-tags", UPSTREAM_URL, sha)
    return sha


def merge_file(ours, base, theirs, union=False):
    """content of a three way merge, None if the changes touch each other"""
    with tempfile.TemporaryDirectory() as tmp:
        names = []
        for name, blob in (("ours", ours), ("base", base), ("theirs", theirs)):
            path = os.path.join(tmp, name)
            with open(path, "wb") as f:
                f.write(git("cat-file", "blob", blob))
            names.append(path)
        r = git("merge-file", "-p", *(["--union"] if union else []), *names, check=False)
        return r.stdout if r.returncode == 0 else None


def diff(a, b):
    text = git("diff", "--no-color", "--no-ext-diff", "--no-textconv", a, b).decode(errors="replace")
    return "".join(l + "\n" for l in text.split("\n")[4:] if l)


def combine(base, ours, theirs, own):
    """returns the merged tree and what happened: (kind, path, detail)"""
    merged, notes = dict(ours), []
    for path in sorted(set(base) | set(theirs)):
        b, o, t = base.get(path), ours.get(path), theirs.get(path)
        if t == b or t == o:
            continue
        if is_ours(path, own):
            notes.append(("ours", path, ""))
        elif t and t[0] not in REGULAR:
            notes.append(("special", path, "a link or a submodule"))
        elif o == b:
            if t:
                merged[path] = t
            else:
                del merged[path]
        elif b is None:
            notes.append(("same name", path, ""))
        elif o is None:
            notes.append(("deleted here", path, ""))
        elif t is None:
            notes.append(("deleted there", path, diff(b[1], o[1])))
        elif path in SHARED:
            blob = line("hash-object", "-w", "--stdin", data=merge_file(o[1], b[1], t[1], union=True))
            merged[path] = (t[0], blob)
        else:
            content = merge_file(o[1], b[1], t[1])
            if content is None:
                merged[path] = t
                notes.append(("clash", path, diff(b[1], o[1])))
            else:
                merged[path] = (t[0], line("hash-object", "-w", "--stdin", data=content))
                notes.append(("both", path, ""))
    # a file of ours where DrDecki now has a folder, or the other way round
    folders = {"/".join(p.split("/")[:n]) for p in merged for n in range(1, p.count("/") + 1)}
    for path in sorted(folders & set(merged)):
        raise SystemExit("%s is a file on one side and a folder on the other, please merge this one by hand" % path)
    return merged, notes


def write_tree(files):
    with tempfile.TemporaryDirectory() as tmp:
        env = {"GIT_INDEX_FILE": os.path.join(tmp, "index")}
        data = b"".join(("%s %s\t" % v).encode() + p.encode("utf-8", "surrogateescape") + b"\0" for p, v in files.items())
        git("update-index", "-z", "--index-info", data=data, env=env)
        return line("write-tree", env=env)


def regenerate(files):
    """fork/build.py on the merged lists"""
    with tempfile.TemporaryDirectory() as tmp:
        for path in ("README.md", "engine/functions.csv", "engine/names.csv", "fork/matches.csv", "fork/names.csv", "fork/readme.md"):
            if path not in files:
                raise SystemExit("%s is gone, please merge this one by hand" % path)
            target = Path(tmp) / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(git("cat-file", "blob", files[path][1]))
        out, lists, problems = build.generate(Path(tmp))
    for path, content in out.items():
        files[path] = ("100644", line("hash-object", "-w", "--stdin", data=content.encode("utf-8")))
    return lists, problems


def lists_of(commit):
    with tempfile.TemporaryDirectory() as tmp:
        for path in ("engine/functions.csv", "engine/names.csv", "fork/matches.csv", "fork/names.csv"):
            target = Path(tmp) / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(git("cat-file", "blob", "%s:%s" % (commit, path)))
        return build.Lists(Path(tmp))


def fenced(text, kind=""):
    """text from DrDecki's side as a block, so that nothing in it is a link, a mention or a command"""
    ticks = "`" * max([3] + [len(m) + 1 for m in re.findall("`+", text)])
    return "%s%s\n%s\n%s" % (ticks, kind, text.rstrip("\n"), ticks)


def code(text):
    return "`%s`" % text.replace("`", "'").replace("\n", " ")


def some(items, n):
    return "\n".join(items[:n]) + ("\n… and %d more" % (len(items) - n) if len(items) > n else "")


NOTES = {
    "clash": "**{0}**: we both changed the same lines. DrDecki's version is in this pull request and ours is not. "
             "Put what is still needed into a file of ours. This was our change:",
    "deleted there": "**{0}**: DrDecki deleted it, but we had changed it, so it is still here. This was our change:",
    "deleted here": "**{0}**: DrDecki changed it, but we had deleted it, so it stays deleted.",
    "same name": "**{0}**: DrDecki added a file with the name of one of ours. Ours is still here and DrDecki's was left out. "
                 "Put it into `fork/ours.txt`.",
    "ours": "**{0}**: DrDecki changed this, but `fork/ours.txt` says that it is ours, so that change was left out.",
    "special": "**{0}**: DrDecki added a link or a submodule, left out.",
    "both": "**{0}**: we both changed it, in different places. Both changes are in.",
}


# the same for the flag, in one sentence and with what to do
REASONS = {
    "clash": "you both changed the same lines, and DrDecki's version is in. If ours is still needed, put it into a file of ours.",
    "deleted there": "DrDecki deleted it, but it has changes of ours, so it stays. Delete it too, or put our changes into a file of ours.",
    "deleted here": "DrDecki changed it, but it was deleted here, so it stays deleted. Bring it back if that was a mistake.",
    "same name": "DrDecki added a file with the name of one of ours. Ours stays. Put it into `fork/ours.txt`.",
    "ours": "DrDecki changed something that is ours, and that change was left out. Look whether we want it.",
    "special": "DrDecki added a link or a submodule, which was left out. Look whether we need it.",
    "both": "you both changed it, in different places, and both changes are in. Move ours into a file of ours.",
}


def pull_request(base, upstream, notes, before, after, problems):
    """title, text and the reasons why a person has to look at it"""
    commits = line("log", "--no-merges", "--format=%h %s", "%s..%s" % (base, upstream)).split("\n")
    changed = line("diff", "--name-only", "--no-renames", base, upstream).split("\n")
    folders = {}
    for path in changed:
        key = "/".join(path.split("/")[:-1][:2]) or "main folder"
        folders[key] = folders.get(key, 0) + 1
    loud = [n for n in notes if n[0] != "both"]
    text = []
    if loud:
        text += ["## Look at this first", "",
                 "%d file%s could not simply be brought in. Nothing of ours was overwritten without being listed here."
                 % (len(loud), "" if len(loud) == 1 else "s"), ""]
    if notes and not loud:
        text += ["## Changed on both sides", ""]
    for kind, path, detail in sorted(notes, key=lambda n: n[0] == "both"):
        text.append("- " + NOTES[kind].format(code(path)))
        if detail:
            text += ["", fenced("\n".join(detail.split("\n")[:80]), "diff"), ""]
    if problems:
        text += ["", "## README", ""] + ["- " + p for p in problems]
    reasons = ["%s: %s" % (code(path), REASONS[kind]) for kind, path, _ in notes]
    if problems:
        reasons.append("Our text or numbers no longer fit DrDecki's README. Change `fork/readme.md` or the patterns in `fork/build.py`.")
    if RUNS_HERE in changed:
        reasons.append("DrDecki changed `%s`, which this workflow runs, so somebody has to read that change first." % RUNS_HERE)
        text += ["", "DrDecki changed `%s`. The map here was drawn with the version before that, so run "
                     "`python3 fork/build.py` on this branch once you have read the change." % RUNS_HERE]
    text += ["", "## What DrDecki changed", "", "%d commit%s, %d file%s: %s" % (
        len(commits), "" if len(commits) == 1 else "s", len(changed), "" if len(changed) == 1 else "s",
        ", ".join("%s (%d)" % (code(k), v) for k, v in sorted(folders.items()))), "", fenced(some(commits, 40))]
    s, t = build.stats(before.combined, before.names), build.stats(after.combined, after.names)
    own_s, own_t = build.stats(before.upstream, {}), build.stats(after.upstream, {})
    text += ["", "## Matching functions", "", "| | Before | After |", "| --- | --- | --- |",
             "| DrDecki's code alone | %d | %d |" % (own_s["matching"], own_t["matching"]),
             "| This branch | %d (%s %%) | %d (%s %%) |" % (s["matching"], s["matching_pct"], t["matching"], t["matching_pct"])]
    now = {r["address"] for r in after.combined if r["status"] == "matching"}
    lost = [r for r in before.combined if r["status"] == "matching" and r["address"] not in now]
    if lost:
        reasons.append("%d functions no longer match. They are listed in the pull request." % len(lost))
        text += ["", "%d functions no longer match, because DrDecki took them off the list and we have no version of our own:" % len(lost),
                 "", fenced(some(["%s %s" % (r["address"], r["name"]) for r in lost], 40))]
    had = {r["address"] for r in before.upstream if r["status"]}
    readable = {r["address"] for r in before.covered}
    new = [r for r in after.covered if r["address"] not in readable]
    first = [r for r in after.upstream if r["address"] in after.matches and build.is_first_pass(r) and r["address"] not in had]
    if new:
        text += ["", "%d functions that `src/game_extra` has now match in DrDecki's own code as well. The list counts DrDecki's "
                     "version from now on, so ours can be removed when nothing here uses it:" % len(new), "",
                 fenced(some(["%s %s (DrDecki: %s, ours: %s)" % (r["address"], r["name"], r["object"], after.matches[r["address"]]["object"])
                              for r in new], 60))]
    if first:
        text += ["", "%d more are new in DrDecki's first pass. Ours stay, because they are easier to read." % len(first)]
    if after.covered and len(after.covered) > len(new):
        text += ["", "In all, %d functions are in both by now. `python3 fork/sync.py overlap` lists them." % len(after.covered)]
    names = sorted(set(after.known_names) - set(before.known_names))
    if names:
        text += ["", "%d names in `fork/names.csv` are now in DrDecki's list too. DrDecki's are used." % len(names)]
    text += ["", "## What the checks cover", "",
             "- They build and test everything that runs without the game, on Windows, Mac and Linux. They also check that DrDecki's files "
             "are untouched.",
             "- They can't check that functions still match, because that takes the game and the original compiler. DrDecki's matches are what "
             "that list says. Ours can't change with the update, because `src/game_extra` doesn't use any of DrDecki's code.",
             "- They don't look for functions that are in both DrDecki's code and ours. Those are listed above and do no harm.", "",
             "## Merging it by hand", "",
             "If the checks haven't started, press **Approve workflows to run**. Then use **Create a merge commit**, not squash, so Git "
             "remembers which of DrDecki's commits are in. [docs/upstream-sync.md](https://github.com/%s/blob/%s/docs/upstream-sync.md) "
             "explains how this works." % (OUR_REPO, OUR_BRANCH)]
    title = "Update from DrDecki: %d new commit%s" % (len(commits), "" if len(commits) == 1 else "s")
    if loud:
        title += ", %d file%s to look at" % (len(loud), "" if len(loud) == 1 else "s")
    if own_t["matching"] < own_s["matching"]:
        reasons.append("DrDecki's list has %d matching functions, %d fewer than before." % (own_t["matching"], own_s["matching"] - own_t["matching"]))
    top = ["**This waits for you:**", ""] + ["- " + w for w in some(reasons, 20).split("\n")] if reasons else [
        "Nothing here needs a decision. This merges by itself once the checks have passed, unless automatic merging is turned off."]
    body = "\n".join(top + [""] + text).strip() + "\n"
    if len(body) > LIMIT:
        body = body[:LIMIT] + "\n\n… cut here, the text was too long for GitHub.\n"
    return title, body, reasons, len(new)


def merge(upstream, out):
    head, upstream = line("rev-parse", "HEAD^{commit}"), line("rev-parse", upstream + "^{commit}")
    out.mkdir(parents=True, exist_ok=True)
    result = {"head": head, "upstream": upstream, "commit": ""}
    # DrDecki's files on our branch are the ones of this commit, even if that update was squashed
    base = last_update(head)
    if not is_ancestor(base, upstream):
        stop("**Nothing was changed.** The last commit we have from DrDecki, %s, isn't part of DrDecki's `main` any more, so the "
             "history was rewritten. That needs a person to look at it." % base[:10])
    if base != upstream:
        files, notes = combine(tree(base), tree(head), tree(upstream), load_ours())
        files[RECORD] = ("100644", line("hash-object", "-w", "--stdin", data=(upstream + "\n").encode()))
        lists, problems = regenerate(files)
        title, body, reasons, both = pull_request(base, upstream, notes, lists_of(head), lists, problems)
        who = {"GIT_%s_%s" % (r, k): v for r in ("AUTHOR", "COMMITTER") for k, v in (
            ("NAME", "github-actions[bot]"), ("EMAIL", BOT))}
        result.update(commit=line("commit-tree", write_tree(files), "-p", head, "-p", upstream, "-F", "-", env=who,
                                  data=("%s\n\nMerges %s/commit/%s\n" % (title, UPSTREAM_URL, upstream)).encode()),
                      title=title, reasons=reasons, both=both, clashes=sorted(n[1] for n in notes if n[0] != "both"),
                      workflows=bool(line("log", "--format=%h", "%s..%s" % (base, upstream), "--", ".github/workflows")))
        (out / "body.md").write_text(body, encoding="utf-8")
    (out / "result.json").write_text(json.dumps(result, indent=1) + "\n")
    print("nothing new" if not result["commit"] else "%s: %s" % (result["commit"], result["title"]))
    return result


def check():
    """every file is either the way DrDecki wrote it or listed in fork/ours.txt"""
    head, theirs, own = tree("HEAD"), tree(last_update("HEAD")), load_ours()
    wrong = []
    for p in sorted(set(theirs) | set(head)):
        if p in ADDED and p in theirs and p in head:
            above, lines = (part.encode() for part in ADDED[p])
            text = git("cat-file", "blob", head[p][1])
            if text.count(above + lines) != 1:
                wrong.append("%s: the lines in ADDED in fork/sync.py are missing or in the wrong place" % p)
            elif head[p][0] != theirs[p][0] or text.replace(above + lines, above) != git("cat-file", "blob", theirs[p][1]):
                wrong.append("%s: has more changes of ours than the lines in ADDED in fork/sync.py" % p)
            continue
        if p in SHARED or is_ours(p, own) or head.get(p) == theirs.get(p):
            continue
        wrong.append("%s: %s" % (p, "new, but not in fork/ours.txt" if p not in theirs else
                                 "deleted here" if p not in head else "has changes of ours"))
    if wrong:
        print("\n".join(wrong))
        sys.exit("DrDecki's files only take updates cleanly while those files stay untouched, so please put "
                 "our changes into files of our own. docs/upstream-sync.md says where.")
    print("all of DrDecki's files are untouched, apart from " + ", ".join(sorted(SHARED | (set(ADDED) & set(theirs)))))


def say(text):
    """to the log and to the page of the workflow run"""
    print(text)
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
            f.write(text + "\n\n")


def stop(text):
    say(text)
    sys.exit(text)


def api(*args, data=None):
    r = subprocess.run(["gh", "api", *args], input=json.dumps(data).encode() if data else None,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return r.returncode, r.stdout.decode(), r.stderr.decode()


def publish(out, by_hand):
    """push the merge to SYNC_BRANCH and open or update the pull request. Returns its number and commit."""
    result = json.loads((out / "result.json").read_text())
    if not result["commit"]:
        return say("`%s` already has everything DrDecki has." % OUR_BRANCH)
    if result["workflows"]:
        # the token of a workflow may not push commits that change workflows
        stop("**DrDecki changed a GitHub workflow, and GitHub doesn't let a workflow push that.** DrDecki's workflows are "
             "left out here either way, but the commit has to be pushed by a person. docs/upstream-sync.md has the commands "
             "under \"By hand\". %s/commits/main/.github/workflows shows what changed." % UPSTREAM_URL)
    code_, text, err = api("repos/%s/pulls?state=all&base=%s&head=%s:%s&per_page=100" % (OUR_REPO, OUR_BRANCH, OWNER, SYNC_BRANCH))
    if code_:
        stop("The pull requests could not be read: " + err.strip())
    pulls = json.loads(text)
    opened = next((p for p in pulls if p["state"] == "open"), None)
    tip = line("ls-remote", "origin", "refs/heads/" + SYNC_BRANCH).split("\t")[0]
    if tip:
        git("fetch", "--no-tags", "origin", tip)
        merged = any(p["merged_at"] and p["head"]["sha"] == tip for p in pulls)     # maybe squashed, so Git can't tell
        people = [m for m in line("log", "--first-parent", "--format=%ae", tip, "^" + result["head"]).split("\n") if m and m != BOT]
        if people and opened:
            return say("%s has commits that this workflow didn't make, so it was left as it is. Merge it, and what is newer comes with "
                       "the next run." % opened["html_url"])
        if people and not merged:
            stop("The branch `%s` has commits that this workflow didn't make, and no open pull request. Keep what you need from them, "
                 "delete the branch, and run this workflow again." % SYNC_BRANCH)
        parents = line("log", "-1", "--format=%P", tip).split()
        closed = any(p["state"] == "closed" and not p["merged_at"] and p["head"]["sha"] == tip for p in pulls)
        if not opened and closed and not by_hand and parents[1:] == [result["upstream"]]:
            return say("You closed the pull request with this update, so it isn't opened again. Run this workflow by hand to get it back.")
        same = parents == [result["head"], result["upstream"]] and line("rev-parse", tip + "^{tree}") == line("rev-parse", result["commit"] + "^{tree}")
        if same and opened:
            say("The update is waiting in %s." % opened["html_url"])
            return opened["number"], tip
    else:
        same = False
    if not same:
        git("push", "--force-with-lease=refs/heads/%s:%s" % (SYNC_BRANCH, tip), "origin", "%s:refs/heads/%s" % (result["commit"], SYNC_BRANCH))
    data = {"title": result["title"], "body": (out / "body.md").read_text(encoding="utf-8")}
    if opened:
        code_, text, err = api("-X", "PATCH", "repos/%s/pulls/%d" % (OUR_REPO, opened["number"]), "--input", "-", data=data)
    else:
        code_, text, err = api("-X", "POST", "repos/%s/pulls" % OUR_REPO, "--input", "-",
                               data={**data, "head": SYNC_BRANCH, "base": OUR_BRANCH})
    if code_:
        stop("**The update is on the branch `%s`, but the pull request could not be opened:** %s\n\nIf that is about permission, "
             "turn on **Allow GitHub Actions to create and approve pull requests** under Settings, Actions, General, and run this "
             "workflow again. You can also open it yourself: https://github.com/%s/compare/%s...%s"
             % (SYNC_BRANCH, err.strip(), OUR_REPO, OUR_BRANCH, SYNC_BRANCH))
    pull = json.loads(text)
    say("%s: %s" % (pull["html_url"], result["title"]))
    return pull["number"], tip if same else result["commit"]


def wait_for_checks(sha):
    """the checks of a commit, started if they haven't been. Returns the run when it is done, None if it takes too long"""
    path = "repos/%s/actions/workflows/%s/" % (OUR_REPO, CHECKS)
    started = False
    for _ in range(90):
        code_, text, err = api(path + "runs?event=workflow_dispatch&per_page=20&head_sha=" + sha)
        if code_:
            stop("The checks could not be read: " + err.strip())
        runs = json.loads(text)["workflow_runs"]
        if runs and runs[0]["status"] == "completed":
            return runs[0]
        if not runs and not started:
            # GitHub doesn't start checks for what a workflow pushes, only when it is asked to
            code_, _, err = api("-X", "POST", path + "dispatches", "--input", "-", data={"ref": SYNC_BRANCH})
            if code_:
                stop("The checks could not be started: " + err.strip())
            started = True
        time.sleep(WAIT)
    return None


def passed_checks(run):
    """{name: page} of the checks in this run that passed"""
    code_, text, err = api("repos/%s/actions/runs/%d/jobs?per_page=100" % (OUR_REPO, run["id"]))
    if code_:
        stop("The checks could not be read: " + err.strip())
    return {j["name"]: j["html_url"] for j in json.loads(text)["jobs"] if j["conclusion"] == "success"}


def report_checks(sha, passed):
    """GitHub's rules only count checks that a pull request started. These ran on the same commit, but this workflow had
    to start them, so their results are reported once more in the way that counts, each with a link to the real one."""
    for name, page in sorted(passed.items()):
        code_, _, err = api("-X", "POST", "repos/%s/statuses/%s" % (OUR_REPO, sha), "--input", "-", data={
            "state": "success", "context": name, "target_url": page, "description": "Passed in a run that the update workflow started"})
        if code_:
            stop("The result of a check could not be reported: " + err.strip())


def required_checks():
    """the checks that the rules for main ask for"""
    code_, text, err = api("repos/%s/rules/branches/%s" % (OUR_REPO, OUR_BRANCH))
    if code_:
        stop("The rules for `%s` could not be read: %s" % (OUR_BRANCH, err.strip()))
    return {c["context"] for rule in json.loads(text) if rule["type"] == "required_status_checks"
            for c in rule["parameters"]["required_status_checks"]}


TODO = ("When it is fine, press **Approve workflows to run** if you see it, and merge with **Create a merge commit**. "
        "Otherwise push a fix to the branch `%s`, or close it to skip this update." % SYNC_BRANCH)


def key(text):
    return "<!-- flag %s -->" % hashlib.sha256(text.encode()).hexdigest()[:16]


def flags(number):
    """comments of this workflow that still ask for something"""
    code_, text, err = api("repos/%s/issues/%d/comments?per_page=100" % (OUR_REPO, number))
    if code_:
        stop("The comments could not be read: " + err.strip())
    return [c for c in json.loads(text) if c["user"]["login"] == "github-actions[bot]" and "<!-- flag " in c["body"]]


def clear(number, old=None):
    for c in flags(number) if old is None else old:
        text = re.sub("<!-- flag .*? -->\n?", "", c["body"]).replace("@" + OWNER, OWNER)
        api("-X", "PATCH", "repos/%s/issues/comments/%d" % (OUR_REPO, c["id"]), "--input", "-",
            data={"body": "**Solved.** This was the problem:\n\n" + "\n".join("> " + l for l in text.strip().split("\n"))})


def flag(number, what, todo=TODO):
    """tell the owner once what is wrong with a pull request"""
    text = "@%s this update from DrDecki waits for you.\n\n%s\n\n%s" % (OWNER, "\n".join("- " + w for w in what), todo)
    say("Flagged for you:\n\n" + "\n".join("- " + w for w in what))
    old = flags(number)
    if any(key(text) in c["body"] for c in old):
        return
    clear(number, old)
    code_, _, err = api("-X", "POST", "repos/%s/issues/%d/comments" % (OUR_REPO, number), "--input", "-", data={"body": key(text) + "\n" + text})
    if code_:
        stop("The flag could not be written: " + err.strip())
    api("-X", "POST", "repos/%s/issues/%d/assignees" % (OUR_REPO, number), "--input", "-", data={"assignees": [OWNER]})


def auto_merge(result, number, sha):
    """merge a pull request that needs no decision, once its checks have passed. Everything else is flagged."""
    if result["reasons"]:
        return flag(number, some(result["reasons"], 20).split("\n"))
    if os.environ.get("AUTO_MERGE", "").strip().lower() in ("off", "false", "no", "0"):
        return flag(number, ["Nothing is wrong with it. It isn't merged by itself, because automatic merging is turned off."])
    needed = required_checks()
    if not needed:
        return flag(number, ["The rules for `%s` don't ask for any checks, so nothing is merged by itself. docs/upstream-sync.md says "
                             "which rules it needs." % OUR_BRANCH])
    run = wait_for_checks(sha)
    if run is None:
        return flag(number, ["The checks haven't finished in half an hour. The next run looks at them again."])
    passed = passed_checks(run)
    if run["head_sha"] != sha or run["conclusion"] != "success" or needed - set(passed):
        missing = sorted(needed - set(passed))
        return flag(number, ["The checks didn't all pass%s: %s" % (" (%s)" % ", ".join(missing) if missing else "", run["html_url"])],
                    "Open that page to see what failed. If it looks like GitHub's fault, press **Re-run failed jobs**, and the next run "
                    "of the update merges it. Otherwise it needs a fix on the branch `%s`." % SYNC_BRANCH)
    if line("ls-remote", "origin", "refs/heads/" + OUR_BRANCH).split("\t")[0] != result["head"]:
        return say("`%s` changed while the checks ran. The next run tries again with the new version." % OUR_BRANCH)
    report_checks(sha, {name: passed[name] for name in needed})
    for wait in range(6):
        # GitHub refuses this when the branch moved or a rule for main isn't met
        code_, text, err = api("-X", "PUT", "repos/%s/pulls/%d/merge" % (OUR_REPO, number), "--input", "-",
                               data={"merge_method": "merge", "sha": sha, "commit_title": "%s (#%d)" % (result["title"], number)})
        if not code_:
            break
        time.sleep(WAIT)    # it can take a moment to see the results
    if code_:
        return flag(number, ["The checks passed, but GitHub refused the merge: %s" % err.strip()])
    clear(number)
    say("Merged by itself: nothing needed a look and the checks passed (%s)." % run["html_url"])
    if result["both"]:
        api("-X", "POST", "repos/%s/issues/%d/comments" % (OUR_REPO, number), "--input", "-", data={
            "body": "@%s this is merged and nothing is broken. %d functions of `src/game_extra` are in DrDecki's own code now too. They are "
                    "listed above. DrDecki's count from now on, so ours can be removed when nothing uses them." % (OWNER, result["both"])})


def stuck():
    """the open issue of this workflow"""
    code_, text, err = api("repos/%s/issues?state=open&creator=github-actions%%5Bbot%%5D&per_page=100" % OUR_REPO)
    return next((i for i in json.loads(text) if i["title"] == ISSUE and "pull_request" not in i), None) if not code_ else None


def problem():
    """the workflow failed: say so once in an issue"""
    path = os.environ.get("SYNC_PROBLEM", "")
    what = Path(path).read_text(encoding="utf-8").strip() if path and os.path.exists(path) else ""
    what = what or "The workflow stopped before it could say why. That can be GitHub's fault, or DrDecki's repository can't be reached."
    run = "%s/%s/actions/runs/%s" % (os.environ.get("GITHUB_SERVER_URL", "https://github.com"), OUR_REPO, os.environ.get("GITHUB_RUN_ID", ""))
    body = ("%s\n@%s the workflow that brings in DrDecki's commits didn't get through. `%s` wasn't changed.\n\n%s\n\nThe run is %s. "
            "This issue closes by itself when a later run works." % (key(what), OWNER, OUR_BRANCH, what, run))
    old = stuck()
    if old and key(what) in old["body"]:
        return print("already flagged in " + old["html_url"])
    if old:
        api("-X", "PATCH", "repos/%s/issues/%d" % (OUR_REPO, old["number"]), "--input", "-", data={"body": body})
        code_, text, err = api("-X", "POST", "repos/%s/issues/%d/comments" % (OUR_REPO, old["number"]), "--input", "-",
                               data={"body": "@%s it is something else now:\n\n%s" % (OWNER, what)})
    else:
        code_, text, err = api("-X", "POST", "repos/%s/issues" % OUR_REPO, "--input", "-",
                               data={"title": ISSUE, "body": body, "assignees": [OWNER]})
    say("Flagged in " + json.loads(text)["html_url"] if not code_ else
        "**No issue could be opened to flag this:** %s. Turn on Issues in the settings of this repository." % err.strip())


def solved():
    old = stuck()
    if old:
        api("-X", "PATCH", "repos/%s/issues/%d" % (OUR_REPO, old["number"]), "--input", "-", data={"state": "closed"})
        say("The issue about the last problem is closed.")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="what", required=True)
    p = sub.add_parser("merge", help="build the merge commit and the text for the pull request")
    p.add_argument("upstream")
    p.add_argument("--out", type=Path, required=True)
    sub.add_parser("check", help="fail if a file of DrDecki's has changes of ours")
    p = sub.add_parser("publish", help="push the merge and open the pull request (the workflow does this)")
    p.add_argument("--out", type=Path, required=True)
    sub.add_parser("problem", help="flag what stopped the workflow (the workflow does this)")
    sub.add_parser("solved", help="close that flag (the workflow does this)")
    sub.add_parser("overlap", help="list the functions that match in src/game_extra and in DrDecki's own code")
    args = ap.parse_args()
    if args.what == "merge":
        merge(args.upstream, args.out)
    elif args.what == "check":
        check()
    elif args.what == "publish":
        pull = publish(args.out, os.environ.get("GITHUB_EVENT_NAME") == "workflow_dispatch")
        if pull:
            auto_merge(json.loads((args.out / "result.json").read_text()), *pull)
    elif args.what in ("problem", "solved"):
        {"problem": problem, "solved": solved}[args.what]()
    else:
        lists = build.Lists(ROOT)
        for r in lists.covered:
            print(r["address"], r["name"], "DrDecki:", r["object"], "ours:", lists.matches[r["address"]]["object"])


if __name__ == "__main__":
    try:
        main()
    except (SystemExit, Exception) as e:
        if e.args and isinstance(e.args[0], str) and os.environ.get("SYNC_PROBLEM") and "problem" not in sys.argv:
            Path(os.environ["SYNC_PROBLEM"]).write_text(e.args[0], encoding="utf-8")
        raise
