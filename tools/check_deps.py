#!/usr/bin/env python3
"""Dependency boundary checker for White Bot V4 modules (warning mode by default).

Rules (simplified M1):
  - src/replay/gdr.* must not include Geode or cocos headers
  - src/utils/sha256.* and safe_parse.hpp must not include Geode
  - Only src/ under geode-facing paths may include <Geode/...>

Exit 0 always in --warn mode (default). Exit 1 on violations with --strict.
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

GEODE_INC = re.compile(r'#\s*include\s*[<"]Geode/')
COCOS_INC = re.compile(r'#\s*include\s*[<"]cocos')

# Paths relative to repo root that must stay Geode-free
PURE = [
    "src/replay/gdr.cpp",
    "src/replay/gdr.hpp",
    "src/utils/sha256.cpp",
    "src/utils/sha256.hpp",
    "src/utils/safe_parse.hpp",
]

# Module prefixes that should not include UI (soft)
SOFT_BANS = [
    # (glob-ish prefix, forbidden substring in include)
]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[1])
    ap.add_argument("--strict", action="store_true")
    ap.add_argument("--warn", action="store_true", default=True)
    args = ap.parse_args()
    root: Path = args.root
    violations: list[str] = []

    for rel in PURE:
        path = root / rel
        if not path.is_file():
            violations.append(f"MISSING pure unit: {rel}")
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if GEODE_INC.search(text):
            violations.append(f"{rel}: includes Geode (forbidden in pure unit)")
        if COCOS_INC.search(text):
            violations.append(f"{rel}: includes cocos (forbidden in pure unit)")

    # Soft: gdr.cpp should not pull UI
    gdr = root / "src/replay/gdr.cpp"
    if gdr.is_file():
        t = gdr.read_text(encoding="utf-8", errors="replace")
        if "record_layer" in t or "ui/" in t:
            violations.append("src/replay/gdr.cpp: references UI (soft)")

    if not violations:
        print("check_deps: OK (no violations)")
        return 0

    mode = "ERROR" if args.strict else "WARN"
    for v in violations:
        print(f"[{mode}] {v}")
    print(f"check_deps: {len(violations)} issue(s)")
    return 1 if args.strict else 0


if __name__ == "__main__":
    sys.exit(main())
