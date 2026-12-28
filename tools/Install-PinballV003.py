#!/usr/bin/env python3
"""Install the exact owner-authorized solo pinball runtime; no downloads."""
import argparse,hashlib,json,os,re,tempfile,zipfile
from pathlib import Path
from PinballV003NodeBake import derive, MANIFEST as BAKED_MANIFEST
ZIP_SHA="cf1af996150325a9d0a010c83c7fbe14d195bb546b715204d17b1962023dc89e"
MANIFEST_SHA="cb8a4f51ea8a87b61f26004649a95d977df9bf279121b79b025e1464ac415f81"
BAKED_SHA="3372bafda70ef04efbb46153ba5ce975a02e8a656bfc462b9e1193b78b9c26e6"
MARKER=Path("assets/models/pinball-midnight-express-v003/runtime-installed.sha256")
PATH=re.compile(r"assets/(models/pinball-midnight-express-v003/[a-z0-9-]+\.glb|textures/wh-pinball-v003-[a-z0-9-]+\.png)")
def digest(data):return hashlib.sha256(data).hexdigest()
def install(archive,game):
    game=game.resolve(strict=True)
    if not (game/"caldera.toml").is_file() or (game/".git").exists():
        raise ValueError("Select a built game runtime, not source checkout")
    manifest=Path(__file__).with_name("PinballMidnightV003Assets.json").read_bytes().replace(b"\r\n",b"\n")
    if digest(manifest)!=MANIFEST_SHA or digest(archive.read_bytes())!=ZIP_SHA:raise ValueError("Exact approved pinball archive/manifest required")
    rows=json.loads(manifest)
    if len(rows)!=69 or len({r["path"] for r in rows})!=69:raise ValueError("Invalid catalogue")
    payload={}
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None:raise ValueError("Invalid archive CRC")
        names=[n for n in z.namelist() if n.startswith("assets/") and not n.endswith("/")]
        if len(names)!=69 or set(names)!={r["path"] for r in rows}:raise ValueError("Unexpected runtime entries")
        for r in rows:
            p=r["path"]
            if not PATH.fullmatch(p):raise ValueError("Unexpected protected asset path")
            b=z.read(p)
            if len(b)!=r["bytes"] or digest(b)!=r["sha256"]:raise ValueError("Asset hash mismatch")
            payload[p]=b
    baked_manifest=Path(__file__).with_name(BAKED_MANIFEST).read_bytes().replace(b"\r\n",b"\n")
    if digest(baked_manifest)!=BAKED_SHA:raise ValueError("Exact v003 compatibility catalogue required")
    baked=derive(payload)
    expected=[dict(path=p,bytes=len(b),sha256=digest(b)) for p,b in sorted(baked.items())]
    if len(expected)!=36 or expected!=json.loads(baked_manifest):
        raise ValueError("Derived model bytes differ from the reviewed bake")
    payload.update(baked);rows+=expected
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
    lock=game/".pinball-v003-install.lock";lock.mkdir()
    try:
        with tempfile.TemporaryDirectory(prefix=".pinball-v003-stage-",dir=game) as tmp:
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
    print("Verified pinball 69 exact assets and 36 derived Caldera models. Solo mode only: POKER3D_ENABLE_PINBALL=1, Poker3D.exe --casino-interior")
if __name__=="__main__":
    parser=argparse.ArgumentParser();parser.add_argument("--overlay",type=Path,required=True);parser.add_argument("--game-root",type=Path,required=True)
    args=parser.parse_args();install(args.overlay,args.game_root)
