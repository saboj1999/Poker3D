#!/usr/bin/env python3
"""Install the exact owner-authorized solo pinball runtime; no downloads."""
import argparse,hashlib,json,os,re,tempfile,zipfile
from pathlib import Path
BAKED_MANIFEST="PinballMidnightV006BakedAssets.json"
ZIP_SHA="d707f876aacf870eda2ef13c5774d7ca08cb23d721d5b28c65e8042f59ec8ac8"
MANIFEST_SHA="df6a8fe324c49fe96983711e915c76f1892f55b21ab86730af86a942644ce94f"
BAKED_SHA="f6c65c254e35061709ecd91360c39eaf03deeb248c0536f86f7f6d5ae4aec3ce"
MARKER=Path("assets/models/pinball-midnight-express-v006/runtime-installed.sha256")
PATH=re.compile(r"assets/(models/pinball-midnight-express-v006(?:-baked)?/[a-z0-9-]+\.glb|textures/wh-pinball-v006-[a-z0-9-]+\.png)")
def digest(data):return hashlib.sha256(data).hexdigest()
def install(archive,game):
    game=game.resolve(strict=True)
    if not (game/"caldera.toml").is_file() or (game/".git").exists():
        raise ValueError("Select a built game runtime, not source checkout")
    manifest=Path(__file__).with_name("PinballMidnightV006Assets.json").read_bytes().replace(b"\r\n",b"\n")
    if digest(manifest)!=MANIFEST_SHA or digest(archive.read_bytes())!=ZIP_SHA:raise ValueError("Exact approved pinball archive/manifest required")
    rows=json.loads(manifest)
    baked_manifest=Path(__file__).with_name(BAKED_MANIFEST).read_bytes().replace(b"\r\n",b"\n")
    if digest(baked_manifest)!=BAKED_SHA:raise ValueError("Exact baked model catalogue required")
    baked=json.loads(baked_manifest)
    if len(rows)!=80 or len(baked)!=46 or len({r["path"] for r in rows+baked})!=126:raise ValueError("Invalid catalogue")
    rows+=baked
    payload={}
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None:raise ValueError("Invalid archive CRC")
        names=[n for n in z.namelist() if n.startswith("assets/") and not n.endswith("/")]
        if len(names)!=126 or set(names)!={r["path"] for r in rows}:raise ValueError("Unexpected runtime entries")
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
    lock=game/".pinball-v006-install.lock";lock.mkdir()
    try:
        with tempfile.TemporaryDirectory(prefix=".pinball-v006-stage-",dir=game) as tmp:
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
    print("Verified pinball 126 exact runtime paths including 46 baked Caldera models. Solo launcher: POKER3D_ENABLE_PINBALL=1, Poker3D.exe --casino-interior")
if __name__=="__main__":
    parser=argparse.ArgumentParser();parser.add_argument("--overlay",type=Path,required=True);parser.add_argument("--game-root",type=Path,required=True)
    args=parser.parse_args();install(args.overlay,args.game_root)
