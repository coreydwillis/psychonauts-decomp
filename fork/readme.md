What our README says on top of DrDecki's. `python3 fork/build.py` puts it into
`.github/README.md`, which is the page GitHub shows for this repository, and works out
the numbers. Every part starts with a line that says where it goes: `after`, `before` or
`replace`, and how the line in DrDecki's README starts.

<!-- after: A work-in-progress decompilation of Psychonauts -->
This is a fork of [DrDecki's decompilation](https://github.com/DrDecki/psychonauts-decomp). It adds more matched functions, and builds the game for Apple Silicon Macs and Linux. See [Mac and Linux builds](#mac-and-linux-builds).

<!-- replace: python3 tools/progressmap.py engine/functions.csv engine/progress.svg -->
python3 fork/build.py

<!-- replace: python3 tools/objmatch.py /path/to/Psychonauts.exe engine/functions.csv build/*/*.obj -->
python3 fork/objmatch.py /path/to/Psychonauts.exe build/*/*.obj

<!-- before: ### First pass -->
`fork/objmatch.py` is only in this fork. It is `objmatch.py` with the code in `src/game_extra` as well, and here `--write` puts our matches into `fork/matches.csv`, not into `engine/functions.csv`, which stays DrDecki's. [docs/upstream-sync.md](docs/upstream-sync.md) says how this fork follows DrDecki's repository.

<!-- before: ## About the script format -->
## Mac and Linux builds

`recomp/` turns your own `Psychonauts.exe` into C and builds it for Apple Silicon Macs and Linux. It needs the Windows version from Steam or GOG, Python 3.10 or newer, CMake and Clang:

```sh
./recomp/build_recomp.sh /path/to/game/folder
```

GOG's offline installer works in place of the folder. Sound and videos have only been tried on Linux. The C code it writes is the game's program, so keep it private. [recomp/README.md](recomp/README.md) has the packages Linux needs, how to start the game and how it works.

<!-- after: | `src/game/` | -->
| `src/game_extra/` | More matched engine code, only in this fork |
| `src/platform/` | Replacements for Direct3D's math functions, and hooks for multiplayer |

<!-- after: | `psyluac/` | -->
| `recomp/` | The Mac and Linux builds |
| `fork/` | What this fork adds to DrDecki's lists and README, and the update from DrDecki's repository |
| `tests/` | Tests for the engine code that also builds as 64 bit |
| `docs/` | Notes on the game's bugs, versions, file formats and Lua functions, and on following DrDecki's repository |
