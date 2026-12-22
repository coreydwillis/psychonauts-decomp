#!/usr/bin/env python3
"""Validate engine/multiplayer-hooks.json and check/generate docs/multiplayer-hooks.md (#44)."""
import argparse
import json
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "contribute" / "tools"))

import engine_backlog  # noqa: E402

VALID_STATUSES = {"verified", "provisional", "pending"}
VALID_KINDS = {"function", "global", "offset"}
BUILD_COLUMNS = {
    "win_steam_gog": "Windows (Steam/GOG)",
    "linux_steam_gog": "Linux (Steam/GOG)",
    "macos_steam_gog": "macOS (Steam/GOG)",
    "recomp": "Recomp",
    "decomp": "Decomp",
}


def validate_manifest(data, rows):
    if data.get("schema_version") != 1 or not isinstance(data.get("hooks"), list):
        raise ValueError("invalid multiplayer-hooks.json schema")
    builds = data.get("builds")
    if (not isinstance(builds, list) or len(builds) != len(BUILD_COLUMNS)
            or any(build not in builds for build in BUILD_COLUMNS)):
        raise ValueError("builds must list each schema build column exactly once")
    seen = set()
    for hook in data["hooks"]:
        hid = hook.get("id")
        if not hid or hid in seen:
            raise ValueError(f"missing or duplicate hook id: {hid!r}")
        seen.add(hid)
        kind = hook.get("kind")
        if kind not in VALID_KINDS:
            raise ValueError(f"invalid kind {kind!r} for {hid}")
        for b in BUILD_COLUMNS:
            cell = hook.get(b)
            if not isinstance(cell, dict):
                raise ValueError(f"invalid build entry {b!r} for {hid}")
            status = cell.get("status")
            value = cell.get("value")
            if (not isinstance(status, str) or status not in VALID_STATUSES
                    or not isinstance(value, str) or not value.strip()
                    or any(char in value for char in "|\r\n`")):
                raise ValueError(f"invalid build entry {b!r} for {hid}")
        if kind == "function":
            win_val = hook["win_steam_gog"]["value"]
            va = int(win_val, 16)
            if va not in rows:
                raise ValueError(f"Windows function VA {win_val} for {hid} not in engine/functions.csv")
            if hook.get("matched_in_csv") and rows[va]["status"] != "matching":
                raise ValueError(f"Hook {hid} ({win_val}) expected matching in engine/functions.csv")


def render_doc(data):
    lines = [
        "# Multiplayer Hook Points Across Supported Builds (#44)",
        "",
        "> Generated from `engine/multiplayer-hooks.json` by `contribute/tools/check_mp_hooks.py`.",
        "> Re-run `python -B contribute/tools/check_mp_hooks.py --write` after updating hook addresses; CI validates function VAs against `engine/functions.csv` and checks this table for drift.",
        "",
        "Machine-readable source for PsyCoopDX (`#18`, PsyCoopDX `#6`): [`engine/multiplayer-hooks.json`](../engine/multiplayer-hooks.json).",
        "",
    ]
    categories = []
    for h in data["hooks"]:
        if h["category"] not in categories:
            categories.append(h["category"])

    for cat in categories:
        lines += [
            f"## {cat}",
            "",
            "| Hook | Purpose | " + " | ".join(BUILD_COLUMNS.values()) + " |",
            "| :--- | :--- |" + " :--- |" * len(BUILD_COLUMNS),
        ]
        for h in data["hooks"]:
            if h["category"] != cat:
                continue
            def fmt(b):
                c = h[b]
                return f"`{c['value']}` ({c['status']})"
            cells = " | ".join(fmt(build) for build in BUILD_COLUMNS)
            lines.append(f"| `{h['id']}` | {h['purpose']} | {cells} |")
        lines.append("")
    return "\n".join(lines)


def check_or_write(root=ROOT, write=False):
    rows = engine_backlog.read_map((root / engine_backlog.MAP).read_text(encoding="utf-8"))
    data = json.loads((root / "engine" / "multiplayer-hooks.json").read_text(encoding="utf-8"))
    validate_manifest(data, rows)
    rendered = render_doc(data)
    target = root / "docs" / "multiplayer-hooks.md"
    if write:
        target.write_text(rendered, encoding="utf-8")
        return dict(schema_version=1, action="write", hooks=len(data["hooks"]), success=True)
    if not target.exists():
        return dict(schema_version=1, action="check", reason="missing", success=False)
    ok = target.read_text(encoding="utf-8") == rendered
    return dict(schema_version=1, action="check", hooks=len(data["hooks"]),
                reason=None if ok else "drift", success=ok)


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--write", action="store_true", help="regenerate docs/multiplayer-hooks.md")
    args = ap.parse_args()
    res = check_or_write(root=ROOT, write=args.write)
    print(json.dumps(res, indent=2))
    return 0 if res["success"] else 1


if __name__ == "__main__":
    sys.exit(main())
