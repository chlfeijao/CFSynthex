#!/usr/bin/env python3
"""Download and verify the pinned CFSynthex release files with Python's standard library."""

import argparse
import hashlib
import json
from pathlib import Path
import tempfile
from urllib.error import URLError
from urllib.request import urlopen

MANIFEST = Path(__file__).resolve().parents[1] / "docs/recuperacao/artefatos.json"
BLOCK_SIZE = 1024 * 1024


def check(path, entry):
    if path.stat().st_size != entry["size"]:
        raise ValueError(f"incorrect size: {path}")
    digest = hashlib.sha256()
    with path.open("rb") as file:
        for block in iter(lambda: file.read(BLOCK_SIZE), b""):
            digest.update(block)
    if digest.hexdigest() != entry["sha256"]:
        raise ValueError(f"SHA-256 mismatch: {path}")


def recover(folder, entry, verify_only):
    name = entry["name"]
    if not name or Path(name).name != name or name in (".", ".."):
        raise ValueError(f"invalid artifact filename: {name}")
    target = folder / name
    if target.exists() or verify_only:
        check(target, entry)
        print(f"OK  {target}")
        return

    print(f"Downloading {name}", flush=True)
    with tempfile.TemporaryDirectory(prefix=".cfsynthex-", dir=folder) as staging:
        temp = Path(staging) / name
        with urlopen(entry["url"], timeout=60) as response, temp.open("wb") as file:
            total = 0
            for block in iter(lambda: response.read(BLOCK_SIZE), b""):
                total += len(block)
                if total > entry["size"]:
                    raise ValueError(f"download exceeds expected size: {name}")
                file.write(block)
        check(temp, entry)
        if target.exists():
            check(target, entry)
        else:
            temp.rename(target)
    print(f"OK  {target}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--include-reference", action="store_true",
                        help="Include the archived MPC 1.1.3 binary for comparison.")
    parser.add_argument("--verify-only", action="store_true",
                        help="Verify files already present without network access.")
    args = parser.parse_args()
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    artifacts = manifest["artifacts"] + (manifest["references"] if args.include_reference else [])
    if not args.verify_only:
        args.folder.mkdir(parents=True, exist_ok=True)
    failures = 0
    for entry in artifacts:
        try:
            recover(args.folder, entry, args.verify_only)
        except (OSError, URLError, ValueError) as error:
            print(f"FAIL  {entry['name']}: {error}")
            failures += 1
    return int(failures != 0)


if __name__ == "__main__":
    raise SystemExit(main())
