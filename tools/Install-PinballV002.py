#!/usr/bin/env python3
"""Install the exact owner-authorized solo pinball runtime; no downloads."""
import argparse,hashlib,json,os,re,tempfile,zipfile
from pathlib import Path
ZIP_SHA="8033c551b36c135aa680662f7ab2f92b99c44f32fab63fa89cfbe4416e81d6a2"
MANIFEST_SHA="8b236d6f07764de86581a544d6dcaf6a3741f125019db59039e54e4b4133d3da"
MARKER=Path("assets/models/pinball-midnight-express-v002/runtime-installed.sha256")
PATH=re.compile(r"assets/(models/pinball-midnight-express-v002/[a-z0-9-]+\.glb|textures/wh-pinball-v002-[a-z0-9-]+\.png)")
def digest(data):return hashlib.sha256(data).hexdigest()
def install(archive,game):
    game=game.resolve(strict=True)
    if not (game/"caldera.toml").is_file() or (game/".git").exists():
        raise ValueError("Select a built game runtime, not source checkout")
    manifest=Path(__file__).with_name("PinballMidnightV002Assets.json").read_bytes().replace(b"\r\n",b"\n")
    if digest(manifest)!=MANIFEST_SHA or digest(archive.read_bytes())!=ZIP_SHA:raise ValueError("Exact approved pinball archive/manifest required")
    rows=json.loads(manifest)
    if len(rows)!=67 or len({r["path"] for r in rows})!=67:raise ValueError("Invalid catalogue")
    payload={}
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None:raise ValueError("Invalid archive CRC")
        names=[n for n in z.namelist() if n.startswith("assets/") and not n.endswith("/")]
        if len(names)!=67 or set(names)!={r["path"] for r in rows}:raise ValueError("Unexpected runtime entries")
        for r in rows:
            p=r["path"]
            if not PATH.fullmatch(p):raise ValueError("Unexpected protected asset path")
            b=z.read(p)
            if len(b)!=r["bytes"] or digest(b)!=r["sha256"]:raise ValueError("Asset hash mismatch")
            payload[p]=b
    # Reject links/reparse points or escapes before changing runtime. One
    # marker published only after full final SHA readback, lock excludes
    # concurrent installer. Game must be closed; no rollback to suspect files.
    def target(p):
        path=game/p
        current=game
        for piece in Path(p).parts:
            current=current/piece
            if current.is_symlink() or (current.exists() and current.resolve()!=current):
                raise ValueError("Linked runtime path forbidden")
        if not path.resolve().is_relative_to(game):raise ValueError("Path escapes runtime")
        return path
    for p in payload:target(p)
    marker=target(MARKER)
    lock=game/".pinball-v002-install.lock";lock.mkdir()
    try:
        with tempfile.TemporaryDirectory(prefix=".pinball-v002-stage-",dir=game) as tmp:
            tmp=Path(tmp)
            for p,b in payload.items():
                f=tmp/p;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(b)
                if digest(f.read_bytes())!=digest(b):raise ValueError("Staging verification failed")
            marker.unlink(missing_ok=True)
            for p in payload:
                f=target(p);f.parent.mkdir(parents=True,exist_ok=True);os.replace(tmp/p,f)
            for r in rows:
                b=target(r["path"]).read_bytes()
                if len(b)!=r["bytes"] or digest(b)!=r["sha256"]:raise ValueError("Final readback failed")
            pending=tmp/"marker";pending.write_text(MANIFEST_SHA+"\n",encoding="ascii",newline="\n")
            marker.parent.mkdir(parents=True,exist_ok=True);os.replace(pending,marker)
    finally:lock.rmdir()
    print("Verified pinball 67 exact assets. Solo mode only: POKER3D_ENABLE_PINBALL=1, Poker3D.exe --casino-interior")
if __name__=="__main__":
    parser=argparse.ArgumentParser();parser.add_argument("--overlay",type=Path,required=True);parser.add_argument("--game-root",type=Path,required=True)
    args=parser.parse_args();install(args.overlay,args.game_root)
