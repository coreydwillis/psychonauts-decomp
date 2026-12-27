#!/usr/bin/env bash
# One-command local builder for the static recompilation on macOS (Apple Silicon or Intel) and Linux.
# Accepts either an installed Windows Steam/GOG Psychonauts folder (with Psychonauts.exe)
# or GOG offline backup installer files (setup_psychonauts_*.exe + -1.bin + -2.bin via innoextract).
#
# RECOMP_CC and RECOMP_CXX choose other compilers than clang and clang++, such as GCC 15 or later.
#
# Usage:
#   ./recomp/build_recomp.sh <Windows game folder | Psychonauts.exe | GOG setup_psychonauts_*.exe> [output_binary_path] [extracted_game_dir]
set -euo pipefail

EXPECTED_SHA256="cec69da17e9a5a385f88b8667f9370bf25198a12604a4c251459f68ca077a7e3"

if [[ $# -lt 1 || $# -gt 3 ]]; then
    echo "Usage: $0 <Windows game folder | Psychonauts.exe | GOG setup_psychonauts_*.exe> [output_binary_path] [extracted_game_dir]" >&2
    exit 2
fi

INPUT_PATH="$1"
OUTPUT_PATH="${2:-}"
EXTRACT_DIR="${3:-}"

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

sha256_file() {
    python3 -c '
import hashlib, sys
h = hashlib.sha256()
with open(sys.argv[1], "rb") as f:
    for chunk in iter(lambda: f.read(1 << 20), b""):
        h.update(chunk)
print(h.hexdigest())
' "$1"
}

find_exe_in_dir() {
    local dir="$1"
    for candidate in \
        "$dir/Psychonauts.exe" "$dir/psychonauts.exe" \
        "$dir/game/Psychonauts.exe" "$dir/game/psychonauts.exe" \
        "$dir/app/Psychonauts.exe" "$dir/app/psychonauts.exe"; do
        if [[ -f "$candidate" ]]; then
            printf '%s\n' "$candidate"
            return 0
        fi
    done
    return 1
}

find_gog_installer_in_dir() {
    local dir="$1"
    local entry base lower
    shopt -s nullglob
    for entry in "$dir"/*.exe "$dir"/*.EXE; do
        [[ -f "$entry" ]] || continue
        base="$(basename "$entry")"
        lower="$(printf '%s' "$base" | tr '[:upper:]' '[:lower:]')"
        if [[ "$lower" == setup_psychonauts*.exe ]]; then
            printf '%s\n' "$entry"
            shopt -u nullglob
            return 0
        fi
    done
    shopt -u nullglob
    return 1
}

# 1. Check required host tools
MISSING=()
C_COMPILER="${RECOMP_CC:-clang}"
CXX_COMPILER="${RECOMP_CXX:-clang++}"
for tool in python3 cmake "$C_COMPILER" "$CXX_COMPILER"; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        MISSING+=("$tool")
    fi
done
if [[ ${#MISSING[@]} -gt 0 ]]; then
    echo "Error: missing required build tools: ${MISSING[*]}" >&2
    if [[ "$(uname -s)" == "Darwin" ]]; then
        echo "Install Xcode Command Line Tools (xcode-select --install) and CMake (brew install cmake)." >&2
    else
        echo "Install python3, cmake, clang, pkg-config and the PulseAudio, shaderc and X11 dev packages (listed in .github/workflows/ci.yml)." >&2
    fi
    exit 1
fi

# 2. Resolve Psychonauts.exe from either an installed folder or GOG offline installer files
EXE_PATH=""
GOG_EXE=""

if [[ -d "$INPUT_PATH" ]]; then
    if EXE_PATH="$(find_exe_in_dir "$INPUT_PATH")"; then
        :
    elif GOG_EXE="$(find_gog_installer_in_dir "$INPUT_PATH")"; then
        :
    else
        echo "Error: no Psychonauts.exe or GOG setup_psychonauts_*.exe found in $INPUT_PATH" >&2
        exit 1
    fi
elif [[ -f "$INPUT_PATH" ]]; then
    base="$(basename "$INPUT_PATH")"
    lower="$(printf '%s' "$base" | tr '[:upper:]' '[:lower:]')"
    if [[ "$lower" == setup_psychonauts*.exe ]]; then
        GOG_EXE="$INPUT_PATH"
    else
        EXE_PATH="$INPUT_PATH"
    fi
else
    echo "Error: path not found: $INPUT_PATH" >&2
    exit 1
fi

if [[ -n "$GOG_EXE" ]]; then
    if ! command -v innoextract >/dev/null 2>&1; then
        echo "Error: innoextract is required to unpack GOG offline installers." >&2
        if [[ "$(uname -s)" == "Darwin" ]]; then
            echo "Install it with: brew install innoextract" >&2
        else
            echo "Install it with your package manager (for example: sudo apt install innoextract)." >&2
        fi
        exit 1
    fi
    PART1="${GOG_EXE%.[eE][xX][eE]}-1.bin"
    if [[ ! -f "$PART1" ]]; then
        echo "Error: missing GOG installer part: $PART1" >&2
        echo "Keep all downloaded GOG offline installer parts (.exe, -1.bin, -2.bin) in the same folder." >&2
        exit 1
    fi
    if [[ -z "$EXTRACT_DIR" ]]; then
        EXTRACT_DIR="$REPO_ROOT/build/recomp/game-data"
    fi
    mkdir -p "$EXTRACT_DIR"
    NEED_EXTRACT=1
    if EXISTING_EXE="$(find_exe_in_dir "$EXTRACT_DIR")" && [[ "$(sha256_file "$EXISTING_EXE")" == "$EXPECTED_SHA256" ]]; then
        echo "Using previously extracted GOG game data in $EXTRACT_DIR"
        EXE_PATH="$EXISTING_EXE"
        NEED_EXTRACT=0
    fi
    if [[ "$NEED_EXTRACT" -eq 1 ]]; then
        echo "Extracting GOG offline installer $(basename "$GOG_EXE") into $EXTRACT_DIR..."
        innoextract --gog --progress=0 --output-dir "$EXTRACT_DIR" "$GOG_EXE"
        # GOG offline installers unpack game files into game/ (RAR-packed v2.2.0.13) or app/ (InnoSetup)
        for subdir in game app; do
            if [[ -d "$EXTRACT_DIR/$subdir" && ! -f "$EXTRACT_DIR/Psychonauts.exe" ]]; then
                if [[ -f "$EXTRACT_DIR/$subdir/Psychonauts.exe" || -f "$EXTRACT_DIR/$subdir/psychonauts.exe" ]]; then
                    shopt -s dotglob nullglob
                    mv "$EXTRACT_DIR/$subdir"/* "$EXTRACT_DIR/"
                    rmdir "$EXTRACT_DIR/$subdir" 2>/dev/null || true
                    shopt -u dotglob nullglob
                fi
            fi
        done
        if [[ -d "$EXTRACT_DIR/support/app" ]]; then
            shopt -s nullglob
            for ini in "$EXTRACT_DIR/support/app"/*.ini; do
                base_ini="$(basename "$ini")"
                [[ -f "$EXTRACT_DIR/$base_ini" ]] || cp "$ini" "$EXTRACT_DIR/$base_ini"
            done
            shopt -u nullglob
        fi
        rm -rf "$EXTRACT_DIR/tmp" "$EXTRACT_DIR/__unpacker" "$EXTRACT_DIR/support"
        if ! EXE_PATH="$(find_exe_in_dir "$EXTRACT_DIR")"; then
            echo "Error: extracted GOG archive did not contain Psychonauts.exe in $EXTRACT_DIR" >&2
            exit 1
        fi
    fi
fi

# 3. Verify pinned Steam/GOG Windows executable SHA-256
ACTUAL_SHA256="$(sha256_file "$EXE_PATH")"
if [[ "$ACTUAL_SHA256" != "$EXPECTED_SHA256" ]]; then
    echo "Error: $EXE_PATH does not match the supported Steam/GOG Windows executable." >&2
    echo "  Expected SHA-256: $EXPECTED_SHA256" >&2
    echo "  Actual   SHA-256: $ACTUAL_SHA256" >&2
    exit 1
fi

# 4. Choose Python interpreter (create local .venv if pefile/capstone are missing)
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

# 5. Translate Psychonauts.exe into private local C under build/recomp/guest
echo "Translating $EXE_PATH into private local C..."
"$PYTHON_BIN" "$REPO_ROOT/recomp/translate.py" "$EXE_PATH"

# 6. Configure and build native binary with Clang + SDL3 (Metal on macOS, Vulkan on Linux)
BUILD_DIR="$REPO_ROOT/build/recomp/out"
echo "Configuring and building native binary in $BUILD_DIR..."
cmake -S "$REPO_ROOT/recomp" -B "$BUILD_DIR" \
    -DCMAKE_C_COMPILER="$C_COMPILER" \
    -DCMAKE_CXX_COMPILER="$CXX_COMPILER"

if command -v nproc >/dev/null 2>&1; then
    JOBS="$(nproc)"
elif command -v sysctl >/dev/null 2>&1; then
    JOBS="$(sysctl -n hw.ncpu)"
else
    JOBS=4
fi
cmake --build "$BUILD_DIR" --parallel "$JOBS"

BUILT_BIN="$BUILD_DIR/psychonauts"
GAME_DIR="$(cd "$(dirname "$EXE_PATH")" && pwd)"
if [[ -n "$OUTPUT_PATH" ]]; then
    mkdir -p "$(dirname "$OUTPUT_PATH")"
    cp "$BUILT_BIN" "$OUTPUT_PATH"
    chmod +x "$OUTPUT_PATH"
    echo "Built native recomp binary: $OUTPUT_PATH"
    echo "Game data directory: $GAME_DIR"
else
    echo "Built native recomp binary: $BUILT_BIN"
    echo "Run with:"
    echo "  \"$BUILT_BIN\" \"$GAME_DIR\" \"\$HOME/Psychonauts-saves\""
fi
