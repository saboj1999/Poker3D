#!/usr/bin/env python3
"""Upgrade only 19 already-installed exact Prize art textures; dry-run by default."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import tempfile
import zipfile

MANIFEST = Path(__file__).with_name("PrizeDetailV007RuntimeAssets.json")
DIGEST = "47cfc5565a938b96066e71cdbfb4eea76482db1d18a37f7be7e22cb2013b14a3"
PATTERN = r"assets/textures/[a-z0-9_.-]+\.png"

def sha(data):
    return hashlib.sha256(data).hexdigest()

def linked(path):
    # Detect symlinks and Windows junctions/reparse points, including ancestors.
    if path.is_symlink() or getattr(path, "is_junction", lambda: False)():
        return True
    try:
        return bool(getattr(path.lstat(), "st_file_attributes", 0) & getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0x400))
    except FileNotFoundError:
        return False

def safe_root(root):
    root = root.absolute()
    if any(linked(p) for p in (root, *root.parents)):
        raise ValueError("Linked runtime root forbidden")
    root = root.resolve(strict=True)
    if not (root / "assets/textures").is_dir():
        raise ValueError("Choose existing Poker3D runtime or authorized asset root")
    return root

def safe_target(root, name):
    if not re.fullmatch(PATTERN, name):
        raise ValueError("Unexpected asset path " + name)
    dest = root
    for part in name.split("/"):
        dest = dest / part
        if linked(dest):
            raise ValueError("Linked destination forbidden: " + str(dest))
    if not dest.is_file() or dest.stat().st_nlink != 1 or not dest.resolve().is_relative_to(root):
        raise ValueError("Missing, linked or invalid destination: " + str(dest))
    return dest

def plan(archive, root):
    root = safe_root(root)
    raw = MANIFEST.read_bytes()
    if sha(raw) != DIGEST:
        raise ValueError("Pinned manifest differs")
    entries = json.loads(raw)
    names = [r["path"] for r in entries]
    if len(names) != 19 or len({n.casefold() for n in names}) != 19 or any(not re.fullmatch(PATTERN,n) for n in names):
        raise ValueError("Invalid prize catalogue")
    result = []
    with zipfile.ZipFile(archive) as z:
        infos = z.infolist()
        paths = [i.filename for i in infos]
        if len(paths) != len({p.casefold() for p in paths}) or set(paths) != set(names) | {MANIFEST.name} or any(i.is_dir() or stat.S_ISLNK(i.external_attr >> 16) for i in infos):
            raise ValueError("Unexpected, linked or duplicate archive path")
        if z.read(MANIFEST.name) != raw:
            raise ValueError("Overlay manifest differs")
        for r in entries:
            dest = safe_target(root, r["path"])
            data = z.read(r["path"])
            if len(data) != r["bytes"] or sha(data) != r["sha256"]:
                raise ValueError("Overlay digest mismatch: " + r["path"])
            old = dest.read_bytes()
            observed = (len(old), sha(old))
            if observed not in ((r["previous_bytes"], r["previous_sha256"]), (r["bytes"], r["sha256"])):
                raise ValueError("Existing texture differs: " + r["path"])
            result.append((r, dest, data, observed))
    return root, result

def install(archive, root, apply=False):
    root, result = plan(archive, root)
    if apply:
        for row, dest, data, observed in result:
            dest = safe_target(root, row["path"])
            current = dest.read_bytes()
            check = (len(current), sha(current))
            target = (row["bytes"], row["sha256"])
            if check == target:
                continue
            if check != observed:
                raise ValueError("Destination changed after preflight: " + row["path"])
            with tempfile.NamedTemporaryFile(dir=dest.parent, delete=False) as tmp:
                tmp.write(data)
                name = tmp.name
            try:
                dest = safe_target(root,row["path"])
                now = dest.read_bytes()
                if (len(now), sha(now)) != check:
                    raise ValueError("Destination changed before replacement: " + row["path"])
                os.replace(name, dest)
            finally:
                if os.path.exists(name): os.unlink(name)
        _, verified = plan(archive, root)
        if any(observed != (row["bytes"], row["sha256"]) for row, _, _, observed in verified):
            raise ValueError("Installed readback mismatch")
    return len(result)

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("overlay", type=Path)
    parser.add_argument("root", type=Path)
    parser.add_argument("--apply", action="store_true")
    args = parser.parse_args()
    print(f"{install(args.overlay,args.root,args.apply)} exact textures {'installed/readback' if args.apply else 'verified dry-run'}")
