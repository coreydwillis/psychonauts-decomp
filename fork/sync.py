#!/usr/bin/env python3
"""Bring DrDecki's new commits to this fork without touching our files.

.github/workflows/sync.yml runs this every day. It can be run by hand too, in a clone with
the whole history:

    python3 fork/sync.py merge UPSTREAM --out DIR
        builds a merge of UPSTREAM (a commit of DrDecki's) into HEAD as a commit of its own,
        without changing the checkout. DIR gets the text for the pull request and result.json.
    python3 fork/sync.py check
        fails if a file that belongs to DrDecki isn't the way he wrote it.
    python3 fork/sync.py overlap
        lists the functions that match in src/game_extra and in DrDecki's own code.

    python3 fork/sync.py publish --out DIR
        pushes the merge to the branch sync/drdecki and opens the pull request. Only the
        workflow needs this. Nothing here ever pushes to main or merges a pull request.

fork/upstream.txt has the commit of DrDecki's that was brought in last.

Nothing from UPSTREAM is ever run or checked out, it is only copied from one place in Git to
another. The rules are the same for every file:

    only DrDecki changed it      his version comes in
    it is in fork/ours.txt       ours stays, and the pull request says that he has one too
    both changed it              merged if the changes don't touch each other, otherwise his
                                 version comes in and the pull request shows our lines
    .github/                     ours only, his changes there are listed but left out
"""
import argparse
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "fork"))
import build  # noqa: E402  (fork/build.py)

UPSTREAM_URL = "https://github.com/DrDecki/psychonauts-decomp"
OUR_REPO = os.environ.get("GITHUB_REPOSITORY", "coreydwillis/psychonauts-decomp")
OUR_BRANCH = "main"
RECORD = "fork/upstream.txt"
SYNC_BRANCH = "sync/drdecki"
BOT = "41898282+github-actions[bot]@users.noreply.github.com"
SHARED = {".gitignore"}     # DrDecki's files that have lines of ours, see .gitattributes
REGULAR = ("100644", "100755")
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
        if path.startswith(".github/"):
            notes.append(("github", path, ""))
        elif t and t[0] not in REGULAR:
            notes.append(("special", path, "a link or a submodule"))
        elif o == b and not (o and is_ours(path, own)):
            if t:
                merged[path] = t
            else:
                del merged[path]
        elif o and (b is None or is_ours(path, own)):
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
    "same name": "**{0}**: DrDecki has a file with the name of one of ours and changed it. Ours is still here and his was left out.",
    "github": "**{0}**: changed by DrDecki, left out, because workflows run with the rights of this repository.",
    "special": "**{0}**: DrDecki added a link or a submodule, left out.",
    "both": "**{0}**: we both changed it, in different places. Both changes are in.",
}


def pull_request(base, head, upstream, notes, before, after, problems):
    """title and text"""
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
    if "tools/progressmap.py" in changed:
        text += ["", "DrDecki changed `tools/progressmap.py`. The map here was drawn with the version before that, so run "
                     "`python3 fork/build.py` on this branch once you have read the change."]
    text += ["", "## What DrDecki changed", "", "%d commit%s, %d file%s: %s" % (
        len(commits), "" if len(commits) == 1 else "s", len(changed), "" if len(changed) == 1 else "s",
        ", ".join("%s (%d)" % (code(k), v) for k, v in sorted(folders.items()))), "", fenced(some(commits, 40))]
    s, t = build.stats(before.combined, before.names), build.stats(after.combined, after.names)
    own_s, own_t = build.stats(before.upstream, {}), build.stats(after.upstream, {})
    text += ["", "## Matching functions", "", "| | Before | After |", "| --- | --- | --- |",
             "| DrDecki's code alone | %d | %d |" % (own_s["matching"], own_t["matching"]),
             "| This branch | %d (%s %%) | %d (%s %%) |" % (s["matching"], s["matching_pct"], t["matching"], t["matching_pct"])]
    lost = [r for r, q in zip(before.combined, after.combined) if r["status"] == "matching" and q["status"] != "matching"]
    if lost:
        text += ["", "%d functions no longer match, because DrDecki took them off his list and we have no version of our own:" % len(lost),
                 "", fenced(some(["%s %s" % (r["address"], r["name"]) for r in lost], 40))]
    was = {r["address"]: r for r in before.upstream}
    readable = {r["address"] for r in before.covered}
    new = [r for r in after.covered if r["address"] not in readable]
    first = [r for r in after.upstream if r["address"] in after.matches and build.is_first_pass(r) and not was[r["address"]]["status"]]
    if new:
        text += ["", "%d functions that `src/game_extra` has now match in DrDecki's own code as well. The list counts his "
                     "version from now on, so ours can be removed when nothing here uses it:" % len(new), "",
                 fenced(some(["%s %s (his: %s, ours: %s)" % (r["address"], r["name"], r["object"], after.matches[r["address"]]["object"])
                              for r in new], 60))]
    if first:
        text += ["", "%d more are new in his first pass. Ours stay, because they are easier to read." % len(first)]
    if after.covered and len(after.covered) > len(new):
        text += ["", "In all, %d functions are in both by now. `python3 fork/sync.py overlap` lists them." % len(after.covered)]
    names = sorted(set(after.known_names) - set(before.known_names))
    if names:
        text += ["", "%d names in `fork/names.csv` are now in DrDecki's list too. His are used." % len(names)]
    text += ["", "## Before you merge", "",
             "1. If the checks haven't started, press **Approve workflows to run**. GitHub asks for that when a workflow opened the pull request.",
             "2. Merge with **Create a merge commit**, not squash, so Git remembers which of his commits are in.", "",
             "The checks build and test everything that runs without the game. Whether every function still matches can only be "
             "checked with the game and the original compiler, but his update can't change our matches: "
             "`src/game_extra` doesn't use any of his code. [docs/upstream-sync.md](%s) explains how this works."
             % ("https://github.com/%s/blob/%s/docs/upstream-sync.md" % (OUR_REPO, OUR_BRANCH))]
    title = "Update from DrDecki: %d new commit%s" % (len(commits), "" if len(commits) == 1 else "s")
    if loud:
        title += ", %d file%s to look at" % (len(loud), "" if len(loud) == 1 else "s")
    body = "\n".join(text).strip() + "\n"
    if len(body) > LIMIT:
        body = body[:LIMIT] + "\n\n… cut here, the text was too long for GitHub.\n"
    return title, body


def merge(upstream, out):
    head, upstream = line("rev-parse", "HEAD^{commit}"), line("rev-parse", upstream + "^{commit}")
    out.mkdir(parents=True, exist_ok=True)
    result = {"head": head, "upstream": upstream, "commit": ""}
    # his files on our branch are the ones of this commit, even if that update was squashed
    base = last_update(head)
    if not is_ancestor(base, upstream):
        stop("**Nothing was changed.** The last commit we have from DrDecki, %s, isn't part of his `main` any more, so he "
             "rewrote his history. That needs a person to look at it." % base[:10])
    if base != upstream:
        files, notes = combine(tree(base), tree(head), tree(upstream), load_ours())
        files[RECORD] = ("100644", line("hash-object", "-w", "--stdin", data=(upstream + "\n").encode()))
        lists, problems = regenerate(files)
        title, body = pull_request(base, head, upstream, notes, lists_of(head), lists, problems)
        who = {"GIT_%s_%s" % (r, k): v for r in ("AUTHOR", "COMMITTER") for k, v in (
            ("NAME", "github-actions[bot]"), ("EMAIL", BOT))}
        result.update(commit=line("commit-tree", write_tree(files), "-p", head, "-p", upstream, "-F", "-", env=who,
                                  data=("%s\n\nMerges %s/commit/%s\n" % (title, UPSTREAM_URL, upstream)).encode()),
                      title=title, clashes=sorted(n[1] for n in notes if n[0] != "both"),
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
        if p in SHARED or is_ours(p, own) or head.get(p) == theirs.get(p):
            continue
        wrong.append("%s: %s" % (p, "new, but not in fork/ours.txt" if p not in theirs else
                                 "deleted here" if p not in head else "has changes of ours"))
    if wrong:
        print("\n".join(wrong))
        sys.exit("DrDecki's files only take his updates cleanly while they stay the way he wrote them, so please put "
                 "our changes into files of our own. docs/upstream-sync.md says where.")
    print("all of DrDecki's files are untouched, apart from " + ", ".join(sorted(SHARED)))


def say(text):
    """to the log and to the page of the workflow run"""
    print(text)
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
            f.write(text + "\n\n")


def stop(text):
    say(text)
    sys.exit("stopped, nothing was forced")


def api(*args, data=None):
    r = subprocess.run(["gh", "api", *args], input=json.dumps(data).encode() if data else None,
                       stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    return r.returncode, r.stdout.decode(), r.stderr.decode()


def publish(out, by_hand):
    """push the merge to SYNC_BRANCH and open or update the pull request, never merge it"""
    result = json.loads((out / "result.json").read_text())
    if not result["commit"]:
        return say("`%s` already has everything DrDecki has." % OUR_BRANCH)
    if result["workflows"]:
        # the token of a workflow may not push commits that change workflows
        stop("**DrDecki changed one of his GitHub workflows, and GitHub doesn't let a workflow push that.** His workflows are "
             "left out here either way, but the commit has to be pushed by a person. docs/upstream-sync.md has the commands "
             "under \"By hand\". %s/commits/main/.github/workflows shows what he changed." % UPSTREAM_URL)
    owner = OUR_REPO.split("/")[0]
    code_, text, err = api("repos/%s/pulls?state=all&base=%s&head=%s:%s&per_page=100" % (OUR_REPO, OUR_BRANCH, owner, SYNC_BRANCH))
    if code_:
        stop("The pull requests could not be read: " + err.strip())
    pulls = json.loads(text)
    opened = next((p for p in pulls if p["state"] == "open"), None)
    tip = line("ls-remote", "origin", "refs/heads/" + SYNC_BRANCH).split("\t")[0]
    if tip:
        git("fetch", "--no-tags", "origin", tip)
        if opened and any(m != BOT for m in line("log", "--format=%ae", tip, "^" + result["head"], "^" + result["upstream"]).split("\n") if m):
            return say("%s has commits that this workflow didn't make, so it was left as it is. Merge it, and what is newer comes with "
                       "the next run." % opened["html_url"])
        parents = line("log", "-1", "--format=%P", tip).split()
        closed = any(p["state"] == "closed" and not p["merged_at"] and p["head"]["sha"] == tip for p in pulls)
        if not opened and closed and not by_hand and parents[1:] == [result["upstream"]]:
            return say("You closed the pull request with this update, so it isn't opened again. Run this workflow by hand to get it back.")
        same = parents == [result["head"], result["upstream"]] and line("rev-parse", tip + "^{tree}") == line("rev-parse", result["commit"] + "^{tree}")
        if same and opened:
            return say("The update is waiting in %s." % opened["html_url"])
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
    say("%s: %s" % (json.loads(text)["html_url"], result["title"]))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="what", required=True)
    p = sub.add_parser("merge", help="build the merge commit and the text for the pull request")
    p.add_argument("upstream")
    p.add_argument("--out", type=Path, required=True)
    sub.add_parser("check", help="fail if a file of DrDecki's has changes of ours")
    p = sub.add_parser("publish", help="push the merge and open the pull request (the workflow does this)")
    p.add_argument("--out", type=Path, required=True)
    sub.add_parser("overlap", help="list the functions that match in src/game_extra and in DrDecki's own code")
    args = ap.parse_args()
    if args.what == "merge":
        merge(args.upstream, args.out)
    elif args.what == "check":
        check()
    elif args.what == "publish":
        publish(args.out, os.environ.get("GITHUB_EVENT_NAME") == "workflow_dispatch")
    else:
        lists = build.Lists(ROOT)
        for r in lists.covered:
            print(r["address"], r["name"], "his:", r["object"], "ours:", lists.matches[r["address"]]["object"])


if __name__ == "__main__":
    main()
