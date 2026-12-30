"""Install the exact seven optional map PNGs; dry-run by default."""
import argparse,hashlib,json,pathlib,zipfile
MARKER=b"POKER3D_MAP_V005_LAYOUT338"
EXPECTED={
    "assets/textures/hud-map-ground-v005.png","assets/textures/hud-map-reserve-v005.png",
    "assets/textures/hud-map-exterior-v004.png","assets/textures/hud-map-plaza-v004.png",
    "assets/textures/hud-map-marker-v004.png","assets/textures/hud-map-ground-slots-v005.png",
    "assets/textures/hud-map-reserve-slots-v005.png"
}
def pins():
    m=json.loads(pathlib.Path(__file__).with_name("RuntimeAssets.json").read_text())["required_assets"]
    if set(m)!=EXPECTED:raise ValueError("Map manifest must pin exactly seven approved paths.")
    return m
def sha(data):return hashlib.sha256(data).hexdigest()
def install(root,overlay,apply=False):
    root=pathlib.Path(root).resolve()
    if (root/".git").exists() or not (root/"Poker3D.exe").is_file() or not (root/"caldera.toml").is_file():
        raise ValueError("Use a built Poker3D runtime directory, not a source checkout.")
    if MARKER not in (root/"Poker3D.exe").read_bytes():
        raise ValueError("Build the matching sprite-enabled map executable first.")
    m=pins();pending=[]
    with zipfile.ZipFile(overlay) as z:
        paths=[p for p in z.namelist() if not p.endswith("/")]
        if len(paths)!=len(set(paths)) or set(paths)!=EXPECTED:raise ValueError("Overlay must contain exactly seven known PNGs.")
        for path,digest in m.items():
            data=z.read(path)
            if sha(data)!=digest:raise ValueError(f"Map PNG hash mismatch: {path}")
            dest=root/path;dest.resolve().relative_to(root)
            if dest.exists():
                if not dest.is_file() or sha(dest.read_bytes())!=digest:raise ValueError(f"Conflicting installed file: {path}")
            else:pending.append((dest,data,digest))
    made=[]
    if apply:
        try:
            for dest,data,digest in pending:
                dest.parent.mkdir(parents=True,exist_ok=True)
                with dest.open("xb") as f:made.append(dest);f.write(data)
                if sha(dest.read_bytes())!=digest:raise ValueError(f"Map destination mismatch: {dest.name}")
        except Exception:
            for dest in reversed(made):dest.unlink(missing_ok=True)
            raise
    return {"verified_assets":len(m),"new_files":len(pending),"applied":apply}
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--game-root",required=True);p.add_argument("--overlay",required=True);p.add_argument("--apply",action="store_true")
    a=p.parse_args();print(json.dumps(install(a.game_root,a.overlay,a.apply)))
