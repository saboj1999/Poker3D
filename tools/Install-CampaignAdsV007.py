"""Provision only the approved optional five v007 ads (5 GLBs + 10 textures). Dry run by default."""
import argparse,hashlib,json,pathlib,zipfile
def sha(data):return hashlib.sha256(data).hexdigest()
def load_manifest():
    return json.loads(pathlib.Path(__file__).with_name("CampaignAdsV007Manifest.json").read_text())
def provision(root,overlay,apply=False):
    root=pathlib.Path(root).resolve()
    if (root/".git").exists() or not (root/"Poker3D.exe").is_file() or not (root/"caldera.toml").is_file():
        raise ValueError("Use a built Poker3D runtime directory, not a source checkout.")
    m=load_manifest()
    def validate(data,row):
        if len(data)!=row["bytes"] or sha(data)!=row["sha256"]:
            raise ValueError(f"Exact SHA/size mismatch: {row['path']}")
    repair=json.loads(pathlib.Path(__file__).with_name("Poker2WallRepairV001Manifest.json").read_text())
    for row in m["required_shells"]:
        data=(root/row["path"]).read_bytes()
        if row["path"]==repair["path"] and all(row[k]==repair["prior"][k] for k in ("bytes","sha256")) and len(data)==repair["candidate"]["bytes"] and sha(data)==repair["candidate"]["sha256"]:
            continue
        validate(data,row)
    for row in m["required_shared_frame_textures"]:validate((root/row["path"]).read_bytes(),row)
    pending=[]
    with zipfile.ZipFile(overlay) as z:
        paths=[p for p in z.namelist() if not p.endswith("/")]
        aux={"AdsV007FirstFiveRuntimeAssets.json","AdsV007SharedFramePrerequisites.json"}
        if len(paths)!=len({p.casefold() for p in paths}) or set(paths)!=({a["path"] for a in m["required_assets"]}|aux):
            raise ValueError("Overlay must contain exactly the fifteen new assets and two manifest arrays; no duplicates.")
        for name,key in [("AdsV007FirstFiveRuntimeAssets.json","required_assets"),("AdsV007SharedFramePrerequisites.json","required_shared_frame_textures")]:
            if sorted(json.loads(z.read(name)),key=lambda r:r["path"])!=sorted(m[key],key=lambda r:r["path"]):
                raise ValueError("Overlay manifest differs from exact approved catalogue")
        for row in m["required_assets"]:
            data=z.read(row["path"]);validate(data,row);dest=root/row["path"]
            # Never overwrite a different version or follow a symlink out of root.
            dest.resolve().relative_to(root)
            path=root
            for part in pathlib.Path(row["path"]).parts:
                path=path/part
                if path.is_symlink() or getattr(path,"is_junction",lambda:False)():
                    raise ValueError("Linked path forbidden: "+str(path))
            if dest.exists():
                validate(dest.read_bytes(),row)
            else:pending.append((dest,data))
    made=[]
    if apply:
        try:
            for dest,data in pending:
                dest.parent.mkdir(parents=True,exist_ok=True)
                # Exclusive destination creation; roll back only our new files.
                with dest.open("xb") as f:
                    made.append(dest);f.write(data)
                if sha(dest.read_bytes())!=sha(data):raise ValueError(f"Destination mismatch: {dest.name}")
        except Exception:
            for dest in reversed(made):dest.unlink(missing_ok=True)
            raise
    return {"verified_shells":len(m["required_shells"]),"verified_shared_textures":len(m["required_shared_frame_textures"]),"verified_overlay_assets":len(m["required_assets"]),"new_files":len(pending),"applied":apply}
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--game-root",required=True);p.add_argument("--overlay",required=True);p.add_argument("--apply",action="store_true")
    a=p.parse_args();print(json.dumps(provision(a.game_root,a.overlay,a.apply)))
