#!/usr/bin/env bash
# One-command local builder for the native Apple Silicon (macOS) and Linux static recompilation.
# Usage:
#   ./recomp/build_recomp.sh /path/to/Psychonauts.exe [output_binary_path]
#   ./recomp/build_recomp.sh /path/to/game/folder     [output_binary_path]
set -euo pipefail

EXPECTED_SHA256="cec69da17e9a5a385f88b8667f9370bf25198a12604a4c251459f68ca077a7e3"

if [[ $# -lt 1 || $# -gt 2 ]]; then
    echo "Usage: $0 <Psychonauts.exe or Windows game folder> [output_binary_path]" >&2
    exit 2
fi

INPUT_PATH="$1"
OUTPUT_PATH="${2:-}"

if [[ -d "$INPUT_PATH" ]]; then
    EXE_PATH=""
    for candidate in "$INPUT_PATH/Psychonauts.exe" "$INPUT_PATH/psychonauts.exe"; do
        if [[ -f "$candidate" ]]; then
            EXE_PATH="$candidate"
            break
        fi
    done
    if [[ -z "$EXE_PATH" ]]; then
        echo "Error: no Psychonauts.exe found in $INPUT_PATH" >&2
        exit 1
    fi
else
    EXE_PATH="$INPUT_PATH"
fi

if [[ ! -f "$EXE_PATH" ]]; then
    echo "Error: file not found: $EXE_PATH" >&2
    exit 1
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

# 1. Check required host tools
MISSING=()
for tool in python3 cmake clang clang++; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        MISSING+=("$tool")
    fi
done
if [[ ${#MISSING[@]} -gt 0 ]]; then
    echo "Error: missing required build tools: ${MISSING[*]}" >&2
    if [[ "$(uname -s)" == "Darwin" ]]; then
        echo "Install Xcode Command Line Tools (xcode-select --install) and CMake (brew install cmake)." >&2
    else
        echo "Install python3, cmake, clang, and shaderc/X11 dev packages (see .github/workflows/public-tooling.yml)." >&2
    fi
    exit 1
fi

# 2. Verify pinned Steam/GOG Windows executable SHA-256
ACTUAL_SHA256="$(python3 -c '
import hashlib, sys
h = hashlib.sha256()
with open(sys.argv[1], "rb") as f:
    for chunk in iter(lambda: f.read(1 << 20), b""):
        h.update(chunk)
print(h.hexdigest())
' "$EXE_PATH")"

if [[ "$ACTUAL_SHA256" != "$EXPECTED_SHA256" ]]; then
    echo "Error: $EXE_PATH does not match the supported Steam/GOG Windows executable." >&2
    echo "  Expected SHA-256: $EXPECTED_SHA256" >&2
    echo "  Actual   SHA-256: $ACTUAL_SHA256" >&2
    exit 1
fi

# 3. Choose Python interpreter (create local .venv if pefile/capstone are missing)
PYTHON_BIN="python3"
if ! "$PYTHON_BIN" -c "import pefile, capstone" >/dev/null 2>&1; then
    VENV_DIR="$REPO_ROOT/.venv"
    if [[ ! -x "$VENV_DIR/bin/python3" ]]; then
        echo "Creating local Python virtual environment in $VENV_DIR..."
        python3 -m venv "$VENV_DIR"
    fi
    PYTHON_BIN="$VENV_DIR/bin/python3"
    if ! "$PYTHON_BIN" -c "import pefile, capstone" >/dev/null 2>&1; then
        echo "Installing translator dependencies from requirements.txt..."
        "$PYTHON_BIN" -m pip install -r "$REPO_ROOT/requirements.txt"
    fi
fi

# 4. Translate Psychonauts.exe into private local C under build/recomp/guest
echo "Translating $EXE_PATH into private local C..."
"$PYTHON_BIN" "$REPO_ROOT/recomp/translate.py" "$EXE_PATH"

# 5. Configure and build native binary with Clang + SDL3 (Metal on macOS, Vulkan on Linux)
BUILD_DIR="$REPO_ROOT/build/recomp/out"
echo "Configuring and building native binary in $BUILD_DIR..."
cmake -S "$REPO_ROOT/recomp" -B "$BUILD_DIR" \
    -DCMAKE_C_COMPILER=clang \
    -DCMAKE_CXX_COMPILER=clang++

if command -v nproc >/dev/null 2>&1; then
    JOBS="$(nproc)"
elif command -v sysctl >/dev/null 2>&1; then
    JOBS="$(sysctl -n hw.ncpu)"
else
    JOBS=4
fi
cmake --build "$BUILD_DIR" --parallel "$JOBS"

BUILT_BIN="$BUILD_DIR/psychonauts"
if [[ -n "$OUTPUT_PATH" ]]; then
    mkdir -p "$(dirname "$OUTPUT_PATH")"
    cp "$BUILT_BIN" "$OUTPUT_PATH"
    chmod +x "$OUTPUT_PATH"
    echo "Built native recomp binary: $OUTPUT_PATH"
else
    echo "Built native recomp binary: $BUILT_BIN"
    GAME_DIR="$(cd "$(dirname "$EXE_PATH")" && pwd)"
    echo "Run with:"
    echo "  \"$BUILT_BIN\" \"$GAME_DIR\" \"\$HOME/Psychonauts-saves\""
fi
