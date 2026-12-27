# Following DrDecki's repository

This repository is a fork of [DrDecki/psychonauts-decomp](https://github.com/DrDecki/psychonauts-decomp).
Every day the workflow [Update from DrDecki](../.github/workflows/sync.yml) looks for new commits there. When
there are some, it opens a pull request that brings them into `main`. It never merges one itself.

## When a pull request comes

1. Read its text. It lists his commits, the files that need a look, and how the number of matching functions changes.
2. If the checks haven't started, press **Approve workflows to run**. GitHub asks for that when a workflow opened the
   pull request.
3. Merge it with **Create a merge commit**. After a squash GitHub keeps saying that this fork is behind, until the next
   update is merged the right way. Nothing is lost.

If more commits arrive before you merge, the same pull request is updated. If you push to its branch yourself, the
workflow leaves it alone until it is merged. If you close it, it stays closed until he has something newer, or until you
start the workflow by hand.

**Don't use GitHub's "Sync fork" button here.** "Update branch" merges without any of the checks below. "Discard
commits" would replace everything that is ours with his version. The protection rules for `main` block both.

## Where our changes belong

His files stay exactly the way he wrote them, so his changes always fit. Ours are in files and folders of our own, which
[fork/ours.txt](../fork/ours.txt) lists. The "Fork files" check fails when one of his files has changes of ours.

| You want to change | Do this |
| --- | --- |
| Matched code | Add it to `src/game_extra/`. It doesn't use his headers, so his updates can't break it |
| The list of matching functions | Run `python3 fork/objmatch.py Psychonauts.exe build/*/*.obj --write`, which writes `fork/matches.csv` |
| A function name | Add it to `fork/names.csv` |
| The README | Change `fork/readme.md` and run `python3 fork/build.py` |
| The Mac and Linux builds | `recomp/`, `src/platform/`, `tests/` and `CMakeLists.txt` are ours |
| Something in his code | Tell him, he can fix it for everybody. Until then `CMakeLists.txt` can patch a copy, as it does for `src/lua/lcode.c` |

`python3 fork/build.py` combines his lists with ours. His readable code counts first, then `src/game_extra`, then his
first pass. It writes `.github/README.md`, which GitHub shows instead of the `README.md` in the main folder, and
`fork/progress.svg`. `--list FILE` writes the combined function list.

`.gitignore` is the only file with lines from both sides. Git can't read ignore rules for the main folder from anywhere
else, and ours keep the game's files out of commits. `.gitattributes` tells Git to keep the lines of both sides.

## What happens to each file

| | Result |
| --- | --- |
| Only he changed it | His version comes in |
| It is in `fork/ours.txt` | Ours stays, and the pull request says that he has one too |
| We both changed one of his files | Both changes come in if they don't touch each other. Otherwise his version comes in and the pull request shows our lines |
| Anything in `.github/` | Left out and listed, because workflows run with the rights of this repository |

A function that he matches in readable code and that `src/game_extra` has too is counted as his from then on. The pull
request lists those, and `python3 fork/sync.py overlap` does at any time. Ours can go when nothing here uses it.

## What can stop it

The run fails, and GitHub sends an email about that, when he rewrote his history, when a file of his has the name of a
folder of ours, or when he changed one of his own workflows, which GitHub doesn't let a workflow push. Nothing is changed
then.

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
