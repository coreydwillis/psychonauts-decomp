# Following DrDecki's repository

This repository is a fork of [DrDecki/psychonauts-decomp](https://github.com/DrDecki/psychonauts-decomp).
Every day the workflow [Update from DrDecki](../.github/workflows/sync.yml) looks for new commits there. When
there are some, it opens a pull request that brings them into `main`.

## What happens to an update

When nothing in it needs a decision, the workflow starts the checks, waits for them and merges the pull request. That
takes a few minutes, and you don't have to do anything. If functions of `src/game_extra` are in DrDecki's own code now too, it
mentions you to say so.

GitHub's rules only count checks that a pull request started, and a workflow can't start those. So the workflow runs the
same checks on the same commit itself, without any rights to change something, and reports each one that passed as a
status with a link to it. A check that failed or didn't run is never reported.

It stays open when something is off:

- We both changed the same file, or DrDecki changed one of ours.
- Functions no longer match, or DrDecki's list got shorter.
- Our README text or numbers no longer fit DrDecki's README.
- DrDecki changed `tools/progressmap.py`, the only file of DrDecki's that the workflow runs.
- A check failed or is missing, or the rules for `main` don't ask for any.

Then the workflow writes a comment that mentions you and assigns the pull request to you, so GitHub notifies you. The
comment says what is wrong and what to do. There is one for each problem, not one each day, and it is marked as solved when
the problem is gone.

When the workflow itself can't go on, for example because DrDecki's history was rewritten, it opens an issue that mentions you.
The issue closes by itself once a run works again.

To merge a pull request yourself, press **Approve workflows to run** if the checks haven't started, and use **Create a
merge commit**. After a squash GitHub keeps saying that this fork is behind, until the next update is merged. Nothing is
lost. If you push to its branch, the workflow leaves it alone until it is merged. If you close it, it stays closed until DrDecki
has something newer, or until you start the workflow by hand.

## Settings it needs

| Where in the settings | What |
| --- | --- |
| Actions, General | **Allow GitHub Actions to create and approve pull requests** has to be on |
| General, Features | **Issues** has to be on, or problems of the workflow itself only show as a failed run |
| Rules, Rulesets | `main` needs a pull request and the checks. Without them the workflow merges nothing |
| Secrets and variables, Actions, Variables | To turn automatic merging off, add `AUTO_MERGE` with the value `off`. Pull requests then wait for you |

## What the checks don't cover

The checks build and test everything that runs without the game. Whether a function still matches can only be checked with
the game and the original compiler, so for DrDecki's functions the workflow believes DrDecki's list. Ours can't change with an update,
because `src/game_extra` doesn't use any of DrDecki's code. To check everything, build it as the README says and run
`fork/objmatch.py`.

**Don't use GitHub's "Sync fork" button here.** "Update branch" merges without looking for any of the problems above. "Discard
commits" would replace everything that is ours with DrDecki's version. The rules for `main` block both.

## Where our changes belong

DrDecki's files stay untouched, so updates always fit. Ours are in files and folders of our own, which
[fork/ours.txt](../fork/ours.txt) lists. The "Fork files" check fails when one of DrDecki's files has changes of ours.

| You want to change | Do this |
| --- | --- |
| Matched code | Add it to `src/game_extra/`. It doesn't use DrDecki's headers, so updates can't break it |
| The list of matching functions | Run `python3 fork/objmatch.py Psychonauts.exe build/*/*.obj --write`, which writes `fork/matches.csv` |
| A function name | Add it to `fork/names.csv` |
| The README | Change `fork/readme.md` and run `python3 fork/build.py` |
| The Mac and Linux builds | `recomp/`, `src/platform/`, `tests/` and `CMakeLists.txt` are ours |
| Something in DrDecki's code | Tell DrDecki, who can fix it for everybody. If we need it before that, add whole lines to the file and list them in `ADDED` in `fork/sync.py` |

`python3 fork/build.py` combines DrDecki's lists with ours. DrDecki's readable code counts first, then `src/game_extra`, then DrDecki's
first pass. It writes `.github/README.md`, which GitHub shows instead of the `README.md` in the main folder, and
`fork/progress.svg`. `--list FILE` writes the combined function list.

Two files have lines from both sides. `src/lua/lcode.c` has four more rows at the end of its opcode table, for the opcodes that
Double Fine added to Lua. The game's table has them, and Brain Tumbler's tests build the files in `src/lua` as they are. The "Fork files"
check fails when those rows are missing or anything else in the file is different from DrDecki's version.

The other one is `.gitignore`. Git can't read ignore rules for the main folder from anywhere
else, and ours keep the game's files out of commits. `.gitattributes` tells Git to keep the lines of both sides.

## What happens to each file

| | Result |
| --- | --- |
| Only DrDecki changed it | DrDecki's version comes in |
| It is in `fork/ours.txt` | Ours stays, and DrDecki's change is left out and listed |
| We both changed one of DrDecki's files | Both changes come in if they don't touch each other. Otherwise DrDecki's version comes in and the pull request shows our lines |

A function that DrDecki matches in readable code and that `src/game_extra` has too is counted as DrDecki's from then on. The pull
request lists those, and `python3 fork/sync.py overlap` does at any time. Ours can go when nothing here uses it.

## What can stop it

The workflow stops and opens an issue when DrDecki's history was rewritten, when a file of DrDecki's has the name of a folder of ours, or
when DrDecki changed a workflow, which GitHub doesn't let a workflow push. Nothing is changed then.

GitHub turns daily workflows off in a public repository after 60 days without any activity. The Actions tab then shows
a button to turn it on again.

## By hand

In a clone with the whole history, on an up to date `main`:

```sh
git fetch https://github.com/DrDecki/psychonauts-decomp main
python3 fork/sync.py merge FETCH_HEAD --out build/sync
git push origin COMMIT:refs/heads/sync/drdecki
```

`COMMIT` is what the second command prints. Then open a pull request from `sync/drdecki` into `main` of this repository,
with the text from `build/sync/body.md`.
