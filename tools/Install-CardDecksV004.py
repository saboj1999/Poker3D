#!/usr/bin/env python3
"""Verify, then install only the approved deck PNGs. Migrate two exact v004 or private v005 court atlases."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import tempfile
import zipfile

MANIFEST=Path(__file__).with_name("CardDecksV004RuntimeAssets.json")
DIGEST="c5ad8e4b3a3f74929e0535ed956449c4796f7e01de950eb6f67961d50cf97a98"
PRIOR_COURT_ATLASES={'assets/textures/card-decks-v004/A-classic/poker3d-holdem-atlas.png': ['deda862d71a8298eb1f86744cd5be1e743366d1fd25e68467e7d3564dd2e7dfd', 'f6e35a2ac83211c14edfb7d072669d72ad663422f69c09e98cdfc43e54328614'], 'assets/textures/card-decks-v004/B-deco/poker3d-holdem-atlas.png': ['2ec357aa65613e6b7697a42ef49b1e3ca2e8bc7c84b7d0918ed620bbd4276fec', '4cc5ed8a8e09e6d9aa8bed250e094ce75aa11c1378a6900b0f1de77d8d231056']}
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
        if len(archive)!=len({n.casefold() for n in archive}) or set(archive)!=set(names)|{"CardDecksV004RuntimeAssets.json","Card-Uniformity-Audit.json"}:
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
            previous=None
            if dest.exists():
                if not dest.is_file(): raise ValueError("Existing asset is not a file: "+str(dest))
                previous=sha(dest.read_bytes())
                if previous not in (e["sha256"], *PRIOR_COURT_ATLASES.get(e["path"], ())):
                    raise ValueError("Existing asset differs: "+str(dest))
            payload.append((dest,data,previous))
    return payload

def install(overlay, root, apply=False):
    payload=plan(overlay,root)
    if apply:
        for dest,data,previous in payload:
            if previous==sha(data): continue
            dest.parent.mkdir(parents=True,exist_ok=True)
            with tempfile.NamedTemporaryFile(dir=dest.parent,delete=False) as tmp:
                tmp.write(data); name=tmp.name
            # Only exact known previous content may be replaced after preflight.
            try:
                if dest.is_symlink() or getattr(dest,"is_junction",lambda:False)():
                    raise ValueError("Destination changed: "+str(dest))
                current=sha(dest.read_bytes()) if dest.is_file() else None
                if current==sha(data): continue
                if current!=previous or (dest.exists() and not dest.is_file()):
                    raise ValueError("Destination changed: "+str(dest))
                os.replace(name,dest)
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
