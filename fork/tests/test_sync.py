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
HEADER = "address,size,origin,name,status,object\n"
README = """# Game

![Engine](https://img.shields.io/badge/Engine-50.00%25%20(1%2F2)-green)
![Map](engine/progress.svg)

First line of the page.

## End
"""


def functions(*rows):
    return HEADER + "".join("0x%08x,%d,gap,%s,%s,%s\n" % r for r in rows)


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
        self.assertIn("0x00401000 First (his: game/a.cpp, ours: game_extra/m.cpp)", self.body)
        self.assertIn("1 more are new in his first pass", self.body)
        self.assertIn("1 names in `fork/names.csv`", self.body)
        self.assertNotIn("Look at this first", self.body)
        # the checkout wasn't touched, and the result passes its own checks
        self.assertEqual(self.git(self.ours, "status", "--porcelain", "--", ":!fork/__pycache__"), "")
        self.git(self.ours, "merge", "-q", "--ff-only", c)
        self.run_py("fork/sync.py", "check")
        self.run_py("fork/build.py", "--check")
        self.assertIn("0x00401000 First", self.run_py("fork/sync.py", "overlap"))
        self.assertEqual(self.merge(), "")

    def test_same_lines_changed(self):
        text = "one\ntwo\nthree\nfour\nfive\n"
        self.head = self.commit(self.ours, "edit his file", {"src/game/a.cpp": text.replace("three", "OURS")})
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
        self.head = self.commit(self.ours, "edit his file", {"src/game/a.cpp": text.replace("one", "OURS")})
        self.commit(self.his, "edit too", {"src/game/a.cpp": text.replace("five", "HIS")})
        self.assertEqual(self.file(self.merge(), "src/game/a.cpp"), "OURS\ntwo\nthree\nfour\nHIS")
        self.assertIn("Changed on both sides", self.body)
        self.assertEqual(self.result["clashes"], [])

    def test_file_with_the_name_of_ours(self):
        self.commit(self.his, "add a build", {"CMakeLists.txt": "his\n", ".github/workflows/x.yml": "his\n", "src/game_extra/new.cpp": "his\n"})
        c = self.merge()
        self.assertEqual(self.file(c, "CMakeLists.txt"), "ours")
        self.assertEqual(self.file(c, "src/game_extra/new.cpp"), "his")
        self.assertNotIn(".github/workflows/x.yml", self.git(self.ours, "ls-tree", "-r", "--name-only", c))
        self.assertEqual(self.result["clashes"], [".github/workflows/x.yml", "CMakeLists.txt"])
        self.assertTrue(self.result["workflows"])
        self.git(self.ours, "merge", "-q", "--ff-only", c)
        self.run_py("fork/sync.py", "check")
        # and again when he changes it later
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
        self.assertIn("rewrote his history", self.merge(fails=True))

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

    def publish(self, pulls=(), fails=False, refuse=False, **env):
        """returns what was printed and the calls that would change something on GitHub"""
        (self.tmp / "bin").mkdir(exist_ok=True)
        gh = self.tmp / "bin/gh"
        (self.tmp / "pulls.json").write_text(json.dumps(list(pulls)))
        log = self.tmp / "calls"
        log.write_text("")
        gh.write_text("#!/bin/sh\ncase \"$*\" in *-X*) echo \"$*\" >> '%s'; cat > '%s/sent.json'; %s echo '{\"html_url\": \"PULL\"}';; *) cat '%s/pulls.json';; esac\n"
                      % (log, self.tmp, "echo 'not permitted to create' >&2; exit 1;" if refuse else "", self.tmp))
        gh.chmod(gh.stat().st_mode | stat.S_IEXEC)
        out = self.run_py("fork/sync.py", "publish", "--out", str(self.tmp / "out"), fails=fails,
                          PATH="%s:%s" % (gh.parent, os.environ["PATH"]), **env)
        return out, log.read_text()

    def tip(self):
        return self.git(self.remote, "rev-parse", "-q", "--verify", "refs/heads/sync/drdecki", check=False)

    def pull(self, sha, state="open", merged=None):
        return {"number": 7, "state": state, "merged_at": merged, "html_url": "PULL7", "head": {"sha": sha}}

    def test_publish(self):
        self.merge()
        out, calls = self.publish()
        self.assertIn("already has everything", out)
        self.assertEqual((calls, self.tip()), ("", ""))
        self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        first = self.merge()
        out, calls = self.publish()
        self.assertIn("-X POST repos/me/fork/pulls ", calls)
        sent = json.loads((self.tmp / "sent.json").read_text())
        self.assertEqual((sent["head"], sent["base"]), ("sync/drdecki", "main"))
        self.assertEqual(self.tip(), first)
        self.assertEqual(self.git(self.remote, "rev-parse", "main"), self.head)
        # the next day, nothing happened since
        self.merge()
        out, calls = self.publish([self.pull(first)])
        self.assertIn("waiting in PULL7", out)
        self.assertEqual((calls, self.tip()), ("", first))
        # something newer goes to the same pull request
        self.commit(self.his, "even more", {"src/game/a.cpp": "y\n"})
        second = self.merge()
        out, calls = self.publish([self.pull(first)])
        self.assertIn("-X PATCH repos/me/fork/pulls/7", calls)
        self.assertEqual(self.tip(), second)
        # closed on purpose: only opened again by hand
        out, calls = self.publish([self.pull(second, "closed")])
        self.assertIn("You closed", out)
        self.assertEqual(calls, "")
        out, calls = self.publish([self.pull(second, "closed")], GITHUB_EVENT_NAME="workflow_dispatch")
        self.assertIn("-X POST", calls)

    def test_publish_leaves_commits_of_people_alone(self):
        self.commit(self.his, "more", {"src/game/a.cpp": "x\n"})
        first = self.merge()
        self.publish()
        self.git(self.ours, "switch", "-q", "-c", "fix", first)
        mine = self.commit(self.ours, "a fix", {"src/game/a.cpp": "fixed\n"})
        self.git(self.ours, "push", "-q", "origin", "fix:sync/drdecki")
        self.git(self.ours, "switch", "-q", "main")
        self.commit(self.his, "even more", {"src/game/a.cpp": "y\n"})
        self.merge()
        out, calls = self.publish([self.pull(mine)])
        self.assertIn("left as it is", out)
        self.assertEqual((calls, self.tip()), ("", mine))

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

    def test_numbers_in_his_readme(self):
        """our formulas give the numbers that DrDecki wrote, from his list alone"""
        lists = self.build.Lists(ROOT)
        names = {r["address"] for r in self.build.read_csv(ROOT / "engine/names.csv")}
        n = self.build.stats(lists.upstream, names)
        text = (ROOT / "README.md").read_text(encoding="utf-8")
        if "| Engine | %(matching)d / %(total)d functions (%(matching_pct)s %%), %(code_pct)s %% of the code |" % n not in text:
            self.skipTest("his README is older than his list, or worded in another way")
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
