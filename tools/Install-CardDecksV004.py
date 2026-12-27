#!/usr/bin/env python3
"""Verify, then install only the approved external deck PNGs. No legacy replacements."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import tempfile
import zipfile

MANIFEST=Path(__file__).with_name("CardDecksV004RuntimeAssets.json")
DIGEST="0170b78d4b4240a96aaf31fb142268cfad84ad73bbea24a0d86968fc94d6d4ec"
CATALOG=r"assets/textures/card-decks-v004/(A-classic|B-deco|C-jumbo|D-jumbo-deco|E-casino-red|F-casino-blue|G-reserve-navy|H-reserve-burgundy|I-club-forest|J-club-charcoal|K-imperial-black|L-royal-violet)/poker3d-(holdem-atlas|card-back|card-ace-heart|card-ace-spade)\.png"

def sha(data): return hashlib.sha256(data).hexdigest()

def plan(overlay, root):
    root=root.resolve(strict=True)
    if not (root/"assets/textures").is_dir():
        raise ValueError("Choose an existing Poker3D checkout or built runtime directory")
    raw=MANIFEST.read_bytes()
    if sha(raw)!=DIGEST: raise ValueError("Pinned manifest differs")
    entries=json.loads(raw)
    names=[e["path"] for e in entries]
    if len(names)!=48 or len({n.casefold() for n in names})!=48 or any(not re.fullmatch(CATALOG,n) for n in names):
        raise ValueError("Invalid manifest catalogue")
    payload=[]
    with zipfile.ZipFile(overlay) as z:
        archive=[x.filename for x in z.infolist() if not x.is_dir()]
        if len(archive)!=len({n.casefold() for n in archive}) or set(archive)!=set(names)|{"CardDecksV004RuntimeAssets.json","asset-audit.json"}:
            raise ValueError("Unexpected or duplicate archive entry")
        if z.read("CardDecksV004RuntimeAssets.json")!=raw: raise ValueError("Overlay manifest differs")
        for e in entries:
            dest=root
            for part in e["path"].split("/"):
                dest=dest/part
                if dest.is_symlink() or getattr(dest,"is_junction",lambda:False)():
                    raise ValueError("Linked path forbidden: "+str(dest))
            data=z.read(e["path"])
            if len(data)!=e["bytes"] or sha(data)!=e["sha256"]: raise ValueError("Asset digest mismatch: "+e["path"])
            if dest.exists() and (not dest.is_file() or sha(dest.read_bytes())!=e["sha256"]):
                raise ValueError("Existing asset differs: "+str(dest))
            payload.append((dest,data))
    return payload

def install(overlay, root, apply=False):
    payload=plan(overlay,root)
    if apply:
        for dest,data in payload:
            if dest.exists(): continue
            dest.parent.mkdir(parents=True,exist_ok=True)
            with tempfile.NamedTemporaryFile(dir=dest.parent,delete=False) as tmp:
                tmp.write(data); name=tmp.name
            # Refuse an accidental different pre-existing file, even after preflight.
            try:
                if dest.exists():
                    if dest.read_bytes()!=data: raise ValueError("Destination changed: "+str(dest))
                else: os.replace(name,dest)
            finally:
                if os.path.exists(name): os.unlink(name)
        plan(overlay,root)
    return len(payload)

if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("overlay",type=Path)
    parser.add_argument("root",type=Path)
    parser.add_argument("--apply",action="store_true")
    args=parser.parse_args()
    print(f"{install(args.overlay,args.root,args.apply)} exact assets {'installed/verified' if args.apply else 'verified for dry-run'}")
