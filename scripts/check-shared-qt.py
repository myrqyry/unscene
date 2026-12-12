#!/usr/bin/env python3
"""Verify the exact committed Aftermarket shared Qt snapshots (no network)."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("aftermarket", type=Path)
    args = parser.parse_args()
    directory = Path(__file__).resolve().parents[1] / "src/shared-qt"
    manifest = json.loads((directory / "origin.json").read_text())
    repo = "https://github.com/myrqyry/aftermarket"
    remote = subprocess.check_output(
        ["git", "-C", str(args.aftermarket), "remote", "get-url", "origin"], text=True
    ).strip()
    if remote.removesuffix(".git") not in (repo, "git@github.com:myrqyry/aftermarket"):
        raise ValueError("unexpected source repository")
    if manifest["schema"] != 1 or manifest["repository"] != repo or not manifest["headers"]:
        raise ValueError("invalid shared Qt origin")
    for name, entry in manifest["headers"].items():
        if not re.fullmatch(r"[a-z0-9-]+\.hpp", name) or entry["path"] != "src/shared-qt/" + name:
            raise ValueError("invalid header path")
        if not re.fullmatch(r"[0-9a-f]{40}", entry["commit"]):
            raise ValueError("expected a full committed revision")
        path = directory / name
        if path.is_symlink() or not path.is_file():
            raise ValueError("expected a regular snapshot: " + name)
        data = subprocess.check_output(
            ["git", "-C", str(args.aftermarket), "show", entry["commit"] + ":" + entry["path"]]
        )
        if path.read_bytes() != data or hashlib.sha256(data).hexdigest() != entry["sha256"]:
            raise ValueError("shared Qt snapshot drift: " + name)
        print("Verified", name, entry["commit"])

if __name__ == "__main__":
    main()
