#!/usr/bin/env python3
"""Stage world/model data from a legally owned GTA San Andreas PC folder.

Only data files needed by the native world loader are copied. The source game
folder is never modified. The destination is APK assets and should not be
committed to a public repository because the copied game assets are copyrighted.
"""
from __future__ import annotations

import argparse
import shutil
from pathlib import Path

ALLOWED = {".img", ".ide", ".ipl", ".txd"}
MAX_FILES = 100_000


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", required=True, type=Path,
                        help="Root of an installed/extracted GTA San Andreas PC copy")
    parser.add_argument("--destination", type=Path,
                        default=Path("app/src/main/assets/florida/data/game"))
    args = parser.parse_args()

    source = args.source.expanduser().resolve()
    destination = args.destination.resolve()
    if not source.is_dir():
        parser.error(f"Source directory does not exist: {source}")

    candidates = sorted(
        p for p in source.rglob("*")
        if p.is_file() and p.suffix.lower() in ALLOWED
        and ("models" in {part.lower() for part in p.relative_to(source).parts}
             or "data" in {part.lower() for part in p.relative_to(source).parts}
             or p.suffix.lower() == ".img")
    )
    if not candidates:
        parser.error("No IMG/IDE/IPL/TXD files found under source folder")
    if len(candidates) > MAX_FILES:
        parser.error(f"Refusing to stage more than {MAX_FILES} files")

    copied = 0
    total_bytes = 0
    for item in candidates:
        relative = item.relative_to(source)
        target = destination / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(item, target)
        copied += 1
        total_bytes += item.stat().st_size
        print(f"[{copied}/{len(candidates)}] {relative}")

    print(f"Staged {copied} files ({total_bytes / (1024**3):.2f} GiB)")
    print(f"APK asset root: {destination}")
    print("Do not commit the staged game assets to a public repository.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
