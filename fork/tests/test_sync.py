"""Tests of fork/sync.py and fork/build.py with small repositories made up for each test."""
import json
import os
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
sys.path.insert(0, str(ROOT / "fork"))
import sync  # noqa: E402
HEADER = "address,size,origin,name,status,object\n"
README = """# Game

![Engine](https://img.shields.io/badge/Engine-50.00%25%20(1%2F2)-green)
![Code](https://img.shields.io/badge/Engine%20code-50.00%25-green)
![Map](engine/progress.svg)

| Engine | 1 / 2 functions (50.00 %), 50.00 % of the code | |
| of these: first pass | 1 functions, 50.00 % of the code | `src/firstpass`, 0 of them with their real name, guesses |
| Known by name | 1 functions, 50.00 % of the code | `engine/names.csv`, 0 of these don't match yet |

The rest is macros, and 1 are first pass code. Without the first pass 0.00 % of the code matches.
0 of the 1134 real functions match so far, but 0 of those have a first pass version.

First line of the page.

## End
"""


def functions(*rows):
    return HEADER + "".join("0x%08x,%d,gap,%s,%s,%s\n" % r for r in rows)


# answers like GitHub does
GITHUB = """
import json, subprocess, sys
from pathlib import Path
tmp, args = Path(TMP), sys.argv[2:]
state = json.loads((tmp / "github.json").read_text())
method = args[args.index("-X") + 1] if "-X" in args else "GET"
path = next(a for a in args if a.startswith("repos/")).split("?")[0]
if method != "GET":
    with open(tmp / "calls", "a") as f:
        f.write("%s %s\\n" % (method, path))
    (tmp / ("sent-%s.json" % method)).write_text(sys.stdin.read())
if path.endswith("/dispatches"):
    (tmp / "started").write_text("")
elif path.endswith("/runs"):
    sha = subprocess.check_output(["git", "-C", state["remote"], "rev-parse", "refs/heads/sync/drdecki"], text=True).strip()
    print(json.dumps({"workflow_runs": [{"status": "completed", "conclusion": state["checks"], "head_sha": sha, "html_url": "RUN", "id": 1}]
                      if (tmp / "started").exists() else []}))
elif path.endswith("/jobs"):
    print(json.dumps({"jobs": [{"name": n, "conclusion": state["checks"], "html_url": "JOB"} for n in state["names"]]}))
elif "/rules/" in path:
    print(json.dumps(state["rules"]))
elif path.endswith("/comments"):
    if method == "GET":
        print(json.dumps(state["comments"]))
    else:
        with open(tmp / "comments", "a") as f:
            f.write((tmp / "sent-POST.json").read_text() + "\\n")
elif "/issues/comments/" in path:
    pass
elif path.endswith("/issues"):
    if state["no_issues"]:
        sys.exit("Issues are disabled")
    print(json.dumps(state["issues"] if method == "GET" else {"html_url": "ISSUE"}))
elif method == "GET":
    print(json.dumps(state["pulls"]))
elif state["refuse"]:
    sys.exit("not permitted")
else:
    if path.endswith("/pulls"):
        (tmp / "pull.json").write_text((tmp / "sent-POST.json").read_text())
    print(json.dumps({"html_url": "PULL", "number": 7}))
"""


class SyncTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp)
        self.env = {**os.environ, "GIT_CONFIG_GLOBAL": os.devnull, "GIT_CONFIG_NOSYSTEM": "1", "GITHUB_REPOSITORY": "me/fork"}
        for k in ("GITHUB_STEP_SUMMARY", "GITHUB_EVENT_NAME"):
            self.env.pop(k, None)
        for role in ("AUTHOR", "COMMITTER"):
            self.env.update({"GIT_%s_NAME" % role: "Someone", "GIT_%s_EMAIL" % role: "someone@example.com"})
        self.his, self.ours, self.remote = self.tmp / "his", self.tmp / "ours", self.tmp / "remote.git"
        self.git(self.tmp, "init", "-q", "-b", "main", "his")
        self.base = self.commit(self.his, "start", {
            "README.md": README, ".gitignore": "build/\n", "src/game/a.cpp": "one\ntwo\nthree\nfour\nfive\n", "src/game/b.cpp": "b\n",
            "engine/functions.csv": functions((0x401000, 10, "", "matching", "firstpass/x.cpp"), (0x401010, 10, "", "", ""),
                                              (0x401020, 10, "", "", "")),
            "engine/names.csv": "address,name,file,signature\n0x00401000,First,,First()\n",
        })
        self.git(self.tmp, "clone", "-q", "his", "ours")
        files = {"fork/upstream.txt": self.base + "\n", "fork/ours.txt": ".gitattributes\n.github/\nfork/\nCMakeLists.txt\nsrc/game_extra/\ntools/\n",
                 "fork/matches.csv": "address,name,object\n0x00401000,First,game_extra/m.cpp\n0x00401010,Second,game_extra/m.cpp\n",
                 "fork/names.csv": "address,name,file,signature\n0x00401020,Third,,Third()\n",
                 "fork/readme.md": "about\n<!-- after: First line -->\nOur text, see [docs](docs/x.md).\n",
                 ".gitignore": "build/\n*.exe\n", "CMakeLists.txt": "ours\n", "src/game_extra/m.cpp": "ours\n"}
        for f in ("fork/build.py", "fork/sync.py", "tools/progressmap.py"):
            files[f] = (ROOT / f).read_text(encoding="utf-8")
        self.commit(self.ours, "our things", files)
        self.run_py("fork/build.py")
        self.head = self.commit(self.ours, "generated", {})
        self.git(self.tmp, "init", "-q", "--bare", "-b", "main", "remote.git")
        self.git(self.ours, "remote", "set-url", "origin", str(self.remote))
        self.git(self.ours, "push", "-q", "origin", "main")

    def git(self, where, *args, check=True):
        r = subprocess.run(["git", "-C", str(where), *args], env=self.env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if check and r.returncode:
            raise AssertionError("git %s: %s" % (args, r.stdout))
        return r.stdout.strip()

    def commit(self, repo, message, files, remove=()):
        for name, text in files.items():
            path = repo / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text, encoding="utf-8")
        for name in remove:
            (repo / name).unlink()
        self.git(repo, "add", "-A", "-f", "--", ".", ":!fork/__pycache__")
        self.git(repo, "commit", "-q", "-m", message)
        return self.git(repo, "rev-parse", "HEAD")

    def run_py(self, script, *args, fails=False, **env):
        r = subprocess.run([sys.executable, "-B", script, *args], cwd=self.ours, env={**self.env, **env},
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        self.assertEqual(r.returncode != 0, fails, r.stdout)
        return r.stdout

    def merge(self, fails=False):
        self.git(self.ours, "fetch", "-q", str(self.his), "+main:refs/remotes/his/main")
        out = self.run_py("fork/sync.py", "merge", "his/main", "--out", str(self.tmp / "out"), fails=fails)
        if fails:
            return out
        self.result = json.loads((self.tmp / "out/result.json").read_text())
        self.body = (self.tmp / "out/body.md").read_text() if self.result["commit"] else ""
        return self.result["commit"]

    def file(self, commit, path):
        return self.git(self.ours, "show", "%s:%s" % (commit, path))

    def changed(self, a, b):
        return set(self.git(self.ours, "diff", "--name-only", a, b).split("\n")) - {""}

    def test_nothing_new(self):
        self.assertEqual(self.merge(), "")
        self.assertIn("nothing new", self.run_py("fork/sync.py", "merge", "his/main", "--out", str(self.tmp / "out")))
        self.assertIn("untouched", self.run_py("fork/sync.py", "check"))

    def test_update_leaves_our_files_alone(self):
        new = self.commit(self.his, "Match more", {
            "src/game/a.cpp": "changed\n", "src/game/new.cpp": "new\n", ".gitignore": "build/\n*.pkg\n",
            "README.md": README.replace("50.00", "66.67").replace("(1%2F2)", "(2%2F3)"),
            "engine/functions.csv": functions((0x401000, 10, "First", "matching", "game/a.cpp"), (0x401010, 10, "", "matching", "firstpass/x.cpp"),
                                              (0x401020, 10, "", "", "")),
            "engine/names.csv": "address,name,file,signature\n0x00401000,First,,First()\n0x00401020,Renamed,,Renamed()\n",
        }, remove=["src/game/b.cpp"])
        c = self.merge()
        self.assertEqual(self.git(self.ours, "log", "-1", "--format=%P", c), "%s %s" % (self.head, new))
        self.assertEqual(self.changed(new, c) & {"src/game/a.cpp", "src/game/new.cpp", "src/game/b.cpp", "README.md", "engine/functions.csv"}, set())
        for path in ("CMakeLists.txt", "src/game_extra/m.cpp", "fork/matches.csv", "fork/names.csv", "fork/readme.md", "fork/sync.py"):
            self.assertEqual(self.file(c, path), self.file(self.head, path))
        self.assertEqual(set(self.file(c, ".gitignore").split("\n")), {"build/", "*.exe", "*.pkg"})
        self.assertEqual(self.file(c, "fork/upstream.txt"), new)
        page = self.file(c, ".github/README.md")
        self.assertIn("Engine-66.67%25%20(2%2F3)", page)
        self.assertIn("Our text, see [docs](../docs/x.md).", page)
        self.assertIn("(../fork/progress.svg)", page)
        self.assertIn("0x00401000 First (DrDecki: game/a.cpp, ours: game_extra/m.cpp)", self.body)
        self.assertIn("1 more are new in DrDecki's first pass", self.body)
        self.assertIn("1 names in `fork/names.csv`", self.body)
        self.assertNotIn("Look at this first", self.body)
        # the checkout wasn't touched, and the result passes its own checks
        self.assertEqual(self.git(self.ours, "status", "--porcelain", "--", ":!fork/__pycache__"), "")
        self.git(self.ours, "merge", "-q", "--ff-only", c)
        self.run_py("fork/sync.py", "check")
        self.run_py("fork/build.py", "--check")
        self.assertIn("0x00401000 First", self.run_py("fork/sync.py", "overlap"))
        self.assertEqual(self.merge(), "")

    def test_lines_that_we_add(self):
        path = "src/lua/lcode.c"
        above, lines = sync.ADDED[path]
        theirs = "first\n  row\n" + above + "};\n"
        self.commit(self.his, "Lua", {path: theirs})
        self.git(self.ours, "merge", "-q", "--ff-only", self.merge())
        self.assertIn("src/lua/lcode.c: the lines in ADDED", self.run_py("fork/sync.py", "check", fails=True))
        self.commit(self.ours, "too early", {path: theirs.replace(above, lines + above)})
        self.assertIn("in the wrong place", self.run_py("fork/sync.py", "check", fails=True))
        mine = theirs.replace(above, above + lines)
        self.commit(self.ours, "our rows", {path: mine})
        self.assertIn("apart from .gitignore, src/lua/lcode.c", self.run_py("fork/sync.py", "check"))
        # an update of the rest of the file keeps them
        self.commit(self.his, "edit it", {path: "NEW\n" + theirs})
        self.git(self.ours, "merge", "-q", "--ff-only", self.merge())
        self.assertEqual(self.file("HEAD", path) + "\n", "NEW\n" + mine)
        self.run_py("fork/sync.py", "check")
        self.commit(self.ours, "something else", {path: "NEW\n" + mine.replace("row", "OURS", 1)})
        self.assertIn("src/lua/lcode.c: has more changes of ours", self.run_py("fork/sync.py", "check", fails=True))

    def test_lines_that_we_add_are_in_drdeckis_file_too(self):
        path = "src/lua/lcode.c"
        self.commit(self.his, "Lua", {path: "a\nb\nc\n" + sync.ADDED[path][0] + "};\n"})
        self.git(self.ours, "merge", "-q", "--ff-only", self.merge())
        self.commit(self.ours, "our rows", {path: "a\nb\nc\n" + "".join(sync.ADDED[path]) + "};\n"})
        self.commit(self.his, "the same rows", {path: "a\nb\nc\n  {iAB, VD, 0},\n  {iU, 0, 0}\n};\n"})
        self.merge()
        self.assertEqual(self.result["clashes"], [path])

    def test_same_lines_changed(self):
        text = "one\ntwo\nthree\nfour\nfive\n"
        self.head = self.commit(self.ours, "edit DrDecki's file", {"src/game/a.cpp": text.replace("three", "OURS")})
        self.assertIn("src/game/a.cpp: has changes of ours", self.run_py("fork/sync.py", "check", fails=True))
        self.commit(self.his, "edit too", {"src/game/a.cpp": text.replace("three", "HIS")})
        c = self.merge()
        self.assertIn("HIS", self.file(c, "src/game/a.cpp"))
        self.assertNotIn("<<<<", self.file(c, "src/game/a.cpp"))
        self.assertIn("+OURS", self.body)
        self.assertIn("1 file to look at", self.result["title"])
        self.assertEqual(self.result["clashes"], ["src/game/a.cpp"])

    def test_different_lines_changed(self):
        text = "one\ntwo\nthree\nfour\nfive\n"
        self.head = self.commit(self.ours, "edit DrDecki's file", {"src/game/a.cpp": text.replace("one", "OURS")})
        self.commit(self.his, "edit too", {"src/game/a.cpp": text.replace("five", "HIS")})
        self.assertEqual(self.file(self.merge(), "src/game/a.cpp"), "OURS\ntwo\nthree\nfour\nHIS")
        self.assertIn("Changed on both sides", self.body)
        self.assertEqual(self.result["clashes"], [])

    def test_file_with_the_name_of_ours(self):
        self.commit(self.his, "add a build", {"CMakeLists.txt": "his\n", ".github/workflows/x.yml": "his\n", "src/game_extra/new.cpp": "his\n"})
        c = self.merge()
        self.assertEqual(self.file(c, "CMakeLists.txt"), "ours")
        for path in (".github/workflows/x.yml", "src/game_extra/new.cpp"):
            self.assertNotIn(path, self.git(self.ours, "ls-tree", "-r", "--name-only", c))
        self.assertEqual(self.result["clashes"], [".github/workflows/x.yml", "CMakeLists.txt", "src/game_extra/new.cpp"])
        self.assertTrue(self.result["workflows"])
        self.git(self.ours, "merge", "-q", "--ff-only", c)
        self.run_py("fork/sync.py", "check")
        # and again when DrDecki changes it later
        self.commit(self.his, "change the build", {"CMakeLists.txt": "his, newer\n"})
        self.assertEqual(self.file(self.merge(), "CMakeLists.txt"), "ours")

    def test_deleted_files(self):
        self.head = self.commit(self.ours, "changes", {"src/game/b.cpp": "ours\n"}, remove=["src/game/a.cpp"])
        self.commit(self.his, "changes", {"src/game/a.cpp": "his\n"}, remove=["src/game/b.cpp"])
        c = self.merge()
        self.assertEqual(self.file(c, "src/game/b.cpp"), "ours")
        self.assertNotIn("src/game/a.cpp", self.git(self.ours, "ls-tree", "-r", "--name-only", c))
        self.assertEqual(self.result["clashes"], ["src/game/a.cpp", "src/game/b.cpp"])

    def test_links_are_left_out(self):
        os.symlink("/etc/passwd", self.his / "src/link")
        self.commit(self.his, "a link", {})
        self.assertNotIn("src/link", self.git(self.ours, "ls-tree", "-r", "--name-only", self.merge()))
        self.assertIn("left out", self.body)

    def test_file_where_we_have_a_folder(self):
        self.commit(self.his, "a file", {"fork": "his\n"})
        self.assertIn("by hand", self.merge(fails=True))

    def test_rewritten_history(self):
        self.git(self.his, "commit", "-q", "--amend", "-m", "another start")
        self.assertIn("history was rewritten", self.merge(fails=True))

    def test_text_from_outside_stays_text(self):
        self.commit(self.his, "Fixes #1 @someone ``` [x](http://example.com)", {"src/game/a.cpp": "x\n"})
        self.merge()
        block = self.body[self.body.index("````"):]
        self.assertIn("Fixes #1 @someone", block[:block.index("````", 4)])

    def test_new_file_has_to_be_listed(self):
        self.commit(self.ours, "something", {"notes.txt": "x\n"})
        self.assertIn("notes.txt: new, but not in fork/ours.txt", self.run_py("fork/sync.py", "check", fails=True))

    def test_reworded_readme(self):
        self.commit(self.his, "new readme", {"README.md": "# Game\n\nAll new.\n"})
        page = self.file(self.merge(), ".github/README.md")
        self.assertIn("All new.", page)
        self.assertIn("Our text", page)
        self.assertIn("our text went to the end", self.body)

    # publish, with a stand-in for GitHub

    def github(self, **state):
        """a stand-in for the gh command"""
        (self.tmp / "bin").mkdir(exist_ok=True)
        for name in ("calls", "comments"):
            (self.tmp / name).write_text("")
        (self.tmp / "github.json").write_text(json.dumps({"comments": [], "issues": [], "no_issues": False, "pulls": [], "refuse": False,
                                                          "remote": str(self.remote), **state}))
        gh = self.tmp / "bin/gh"
        gh.write_text("#!%s\n" % sys.executable + GITHUB.replace("TMP", repr(str(self.tmp))))
        gh.chmod(gh.stat().st_mode | stat.S_IEXEC)
        for old in self.tmp.glob("started"):
            old.unlink()
        return {"PATH": "%s:%s" % (gh.parent, os.environ["PATH"])}

    def comments(self):
        return [json.loads(l)["body"] for l in (self.tmp / "comments").read_text().split("\n") if l]

    def publish(self, pulls=(), fails=False, refuse=False, checks="success", missing=(), needed=("One", "Two"), auto="", comments=(), **env):
        """returns what was printed and the calls that would change something on GitHub"""
        path = self.github(pulls=list(pulls), refuse=refuse, checks=checks, comments=list(comments),
                           names=[n for n in ("One", "Two", "Three") if n not in missing],
                           rules=[{"type": "deletion"}] + ([{"type": "required_status_checks", "parameters": {
                               "required_status_checks": [{"context": n} for n in needed]}}] if needed else []))
        out = self.run_py("fork/sync.py", "publish", "--out", str(self.tmp / "out"), fails=fails, SYNC_WAIT="0", AUTO_MERGE=auto, **path, **env)
        return out, "\n".join(l for l in (self.tmp / "calls").read_text().split("\n") if "/issues/" not in l)

    def tip(self):
        return self.git(self.remote, "rev-parse", "-q", "--verify", "refs/heads/sync/drdecki", check=False)

    def pull(self, sha, state="open", merged=None):
        return {"number": 7, "state": state, "merged_at": merged, "html_url": "PULL7", "head": {"sha": sha}}

    def test_publish(self):
        self.merge()
        out, calls = self.publish(auto="off")
        self.assertIn("already has everything", out)
        self.assertEqual((calls, self.tip()), ("", ""))
        self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        first = self.merge()
        out, calls = self.publish(auto="off")
        self.assertIn("POST repos/me/fork/pulls\n", calls)
        sent = json.loads((self.tmp / "pull.json").read_text())
        self.assertEqual((sent["head"], sent["base"]), ("sync/drdecki", "main"))
        self.assertEqual(self.tip(), first)
        self.assertEqual(self.git(self.remote, "rev-parse", "main"), self.head)
        # the next day, nothing happened since
        self.merge()
        out, calls = self.publish([self.pull(first)], auto="off")
        self.assertIn("waiting in PULL7", out)
        self.assertEqual((calls, self.tip()), ("", first))
        # something newer goes to the same pull request
        self.commit(self.his, "even more", {"src/game/a.cpp": "y\n"})
        second = self.merge()
        out, calls = self.publish([self.pull(first)], auto="off")
        self.assertIn("PATCH repos/me/fork/pulls/7", calls)
        self.assertEqual(self.tip(), second)
        self.assertEqual(json.loads((self.tmp / "sent-PATCH.json").read_text())["title"], self.result["title"])
        # closed on purpose: only opened again by hand
        out, calls = self.publish([self.pull(second, "closed")], auto="off")
        self.assertIn("You closed", out)
        self.assertEqual(calls, "")
        out, calls = self.publish([self.pull(second, "closed")], GITHUB_EVENT_NAME="workflow_dispatch", auto="off")
        self.assertIn("POST repos/me/fork/pulls\n", calls)

    def test_publish_leaves_commits_of_people_alone(self):
        self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        first = self.merge()
        self.publish(auto="off")
        self.git(self.ours, "switch", "-q", "-c", "fix", first)
        mine = self.commit(self.ours, "a fix", {"src/game/a.cpp": "fixed\n"})
        self.git(self.ours, "push", "-q", "origin", "fix:sync/drdecki")
        self.git(self.ours, "switch", "-q", "main")
        self.commit(self.his, "even more", {"src/game/a.cpp": "y\n"})
        self.merge()
        out, calls = self.publish([self.pull(mine)], auto="off")
        self.assertIn("left as it is", out)
        self.assertEqual((calls, self.tip()), ("", mine))

    def test_publish_after_a_closed_pull_request_with_commits_of_people(self):
        self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        first = self.merge()
        self.publish(auto="off")
        self.git(self.ours, "switch", "-q", "-c", "fix", first)
        mine = self.commit(self.ours, "a fix", {"src/game_extra/m.cpp": "fixed\n"})
        self.git(self.ours, "push", "-q", "origin", "fix:sync/drdecki")
        self.git(self.ours, "switch", "-q", "main")
        self.commit(self.his, "even more", {"src/game/a.cpp": "y\n"})
        self.merge()
        out, calls = self.publish([self.pull(mine, "closed")], fails=True, auto="off")
        self.assertIn("delete the branch", out)
        self.assertEqual((calls, self.tip()), ("", mine))
        # after a squash those commits aren't in main, but what they changed is
        out, calls = self.publish([self.pull(mine, "closed", "2026-12-27T00:00:00Z")], auto="off")
        self.assertIn("POST repos/me/fork/pulls\n", calls)

    def test_function_list_changes(self):
        self.commit(self.his, "new list", {"engine/functions.csv": functions(
            (0x401008, 8, "", "matching", "firstpass/x.cpp"), (0x401010, 10, "", "", ""), (0x401020, 10, "", "", ""))})
        self.merge()
        self.assertIn("1 functions no longer match", self.body)
        self.assertIn("0x00401000 First", self.body)

    def test_publish_without_permission(self):
        self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        self.merge()
        out, _ = self.publish(fails=True, refuse=True)
        self.assertIn("Allow GitHub Actions to create and approve pull requests", out)
        self.assertIn("https://github.com/me/fork/compare/main...sync/drdecki", out)

    def test_publish_stops_at_workflows(self):
        self.commit(self.his, "a workflow", {".github/workflows/x.yml": "x\n"})
        self.merge()
        out, calls = self.publish(fails=True)
        self.assertIn("pushed by a person", out)
        self.assertEqual((calls, self.tip()), ("", ""))

    # merging by itself

    def test_clean_update_is_merged(self):
        self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        c = self.merge()
        self.assertIn("merges by itself", self.body)
        out, calls = self.publish()
        self.assertIn("Merged by itself", out)
        self.assertEqual(calls.split("\n")[1:5], [
            "POST repos/me/fork/actions/workflows/ci.yml/dispatches", "POST repos/me/fork/statuses/" + c,
            "POST repos/me/fork/statuses/" + c, "PUT repos/me/fork/pulls/7/merge"])
        sent = json.loads((self.tmp / "sent-PUT.json").read_text())
        self.assertEqual((sent["merge_method"], sent["sha"]), ("merge", c))

    def test_what_is_not_merged(self):
        self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        self.merge()
        for text, options in (("turned off", {"auto": "off"}), ("didn't all pass", {"checks": "failure"}), ("didn't all pass", {"missing": ["Two"]}),
                              ("don't ask for any checks", {"needed": []})):
            out, calls = self.publish(**options)
            self.assertIn(text, out)
            self.assertNotIn("PUT", calls)
            self.assertNotIn("statuses", calls)
            self.assertIn("@me this update", self.comments()[0])
        # main moved while the checks ran
        self.commit(self.ours, "ours", {"src/game_extra/m.cpp": "newer\n"})
        self.git(self.ours, "push", "-q", "origin", "main")
        out, calls = self.publish()
        self.assertIn("changed while the checks ran", out)
        self.assertNotIn("PUT", calls)

    def test_updates_that_need_a_look_are_not_merged(self):
        for files, reason in (({"CMakeLists.txt": "his\n"}, "`CMakeLists.txt`: DrDecki changed something that is ours"), ({"README.md": "# New\n"}, "no longer fit"),
                              ({"tools/progressmap.py": "print()\n"}, "which this workflow runs"),
                              ({"fork/json.py": "print()\n"}, "`fork/json.py`: DrDecki changed something that is ours")):
            start = self.git(self.his, "rev-parse", "HEAD")
            self.commit(self.his, "change", files)
            self.merge()
            out, calls = self.publish()
            self.assertIn(reason, out)
            self.assertIn("**This waits for you:**", self.body)
            self.assertNotIn("dispatches", calls)
            self.assertNotIn("PUT", calls)
            self.git(self.his, "reset", "-q", "--hard", start)

    def test_a_clash_is_flagged_once(self):
        text = "one\ntwo\nthree\nfour\nfive\n"
        self.head = self.commit(self.ours, "edit DrDecki's file", {"src/game/a.cpp": text.replace("three", "OURS")})
        self.git(self.ours, "push", "-q", "origin", "main")
        self.commit(self.his, "edit too", {"src/game/a.cpp": text.replace("three", "HIS")})
        self.merge()
        self.publish()
        (flag,) = self.comments()
        self.assertIn("@me this update from DrDecki waits for you.\n\n- `src/game/a.cpp`: you both changed the same lines", flag)
        self.assertIn("POST repos/me/fork/issues/7/assignees", (self.tmp / "calls").read_text())
        # the next day it is still there, so nothing new is written
        there = {"id": 5, "user": {"login": "github-actions[bot]"}, "body": flag}
        self.publish([self.pull(self.tip())], comments=[there])
        self.assertEqual((self.comments(), "/issues/" in (self.tmp / "calls").read_text()), ([], False))
        # solved here, so the update has nothing to look at any more and the flag is cleared
        self.commit(self.ours, "DrDecki's version again", {"src/game/a.cpp": text})
        self.git(self.ours, "push", "-q", "origin", "main")
        self.merge()
        out, _ = self.publish([self.pull(self.tip())], comments=[there])
        self.assertIn("Merged by itself", out)
        self.assertIn("PATCH repos/me/fork/issues/comments/5", (self.tmp / "calls").read_text())
        self.assertNotIn("@me", json.loads((self.tmp / "sent-PATCH.json").read_text())["body"])

    def test_functions_in_both_are_mentioned(self):
        self.commit(self.his, "more", {"engine/functions.csv": functions(
            (0x401000, 10, "First", "matching", "game/a.cpp"), (0x401010, 10, "", "", ""), (0x401020, 10, "", "", ""))})
        self.merge()
        out, calls = self.publish()
        self.assertIn("Merged by itself", out)
        self.assertIn("1 functions of `src/game_extra` are in DrDecki's own code", self.comments()[0])

    def test_problem_is_flagged_in_an_issue(self):
        what = self.tmp / "problem.txt"
        self.git(self.his, "commit", "-q", "--amend", "-m", "another start")
        self.git(self.ours, "fetch", "-q", str(self.his), "+main:refs/remotes/his/main")
        self.run_py("fork/sync.py", "merge", "his/main", "--out", str(self.tmp / "out"), fails=True, SYNC_PROBLEM=str(what))
        out = self.run_py("fork/sync.py", "problem", SYNC_PROBLEM=str(what), **self.github())
        self.assertIn("Flagged in ISSUE", out)
        sent = json.loads((self.tmp / "sent-POST.json").read_text())
        self.assertIn("history was rewritten", sent["body"])
        self.assertIn("@me", sent["body"])
        self.assertEqual(sent["assignees"], ["me"])
        there = {"number": 3, "title": sent["title"], "body": sent["body"], "html_url": "ISSUE"}
        self.run_py("fork/sync.py", "problem", SYNC_PROBLEM=str(what), **self.github(issues=[there]))
        self.assertEqual((self.tmp / "calls").read_text(), "")
        self.run_py("fork/sync.py", "solved", **self.github(issues=[there]))
        self.assertEqual((self.tmp / "calls").read_text(), "PATCH repos/me/fork/issues/3\n")
        self.assertIn("Turn on Issues", self.run_py("fork/sync.py", "problem", **self.github(no_issues=True)))
        self.run_py("fork/sync.py", "solved", **self.github(no_issues=True))

    def test_after_a_squash(self):
        new = self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        c = self.merge()
        squashed = self.git(self.ours, "commit-tree", c + "^{tree}", "-p", self.head, "-m", "squashed")
        self.git(self.ours, "reset", "-q", "--hard", squashed)
        self.run_py("fork/sync.py", "check")
        self.assertEqual(self.merge(), "")
        self.commit(self.his, "even more", {"src/game/a.cpp": "y\n"})
        c = self.merge()
        self.assertEqual(self.file(c, "src/game/a.cpp"), "y")
        self.assertEqual(self.result["clashes"], [])
        self.assertNotIn(new[:7], self.body)


class ListsTest(unittest.TestCase):
    """the real lists of this repository"""

    def setUp(self):
        sys.path.insert(0, str(ROOT / "fork"))
        import build
        self.build = build

    def test_numbers_in_drdeckis_readme(self):
        """our formulas give the numbers that DrDecki wrote, from that list alone"""
        lists = self.build.Lists(ROOT)
        names = {r["address"] for r in self.build.read_csv(ROOT / "engine/names.csv")}
        n = self.build.stats(lists.upstream, names)
        text = (ROOT / "README.md").read_text(encoding="utf-8")
        if "| Engine | %(matching)d / %(total)d functions (%(matching_pct)s %%), %(code_pct)s %% of the code |" % n not in text:
            self.skipTest("DrDecki's README is older than the list, or worded in another way")
        self.assertIn("%(first)d functions, %(first_pct)s %% of the code" % n, text)
        self.assertIn("%(named)d functions, %(named_pct)s %% of the code" % n, text)
        self.assertIn("Without the first pass %(readable_pct)s %% of the code matches" % n, text)

    def test_combined_list(self):
        lists = self.build.Lists(ROOT)
        status = {r["address"]: r["status"] for r in lists.combined}
        self.assertEqual([r["address"] for r in lists.upstream if r["status"] and not status[r["address"]]], [])
        self.assertEqual([a for a in lists.matches if status[a] != "matching"], [])


if __name__ == "__main__":
    unittest.main()
