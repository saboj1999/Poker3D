"""Provision only the approved optional 3 GLBs + 3 textures. Dry run by default."""
import argparse,hashlib,json,pathlib,zipfile
def sha(data):return hashlib.sha256(data).hexdigest()
def load_manifest():
    return json.loads(pathlib.Path(__file__).with_name("DecisionPlaquesV001Manifest.json").read_text())
def provision(root,overlay,apply=False):
    root=pathlib.Path(root).resolve()
    if (root/".git").exists() or not (root/"Poker3D.exe").is_file() or not (root/"caldera.toml").is_file():
        raise ValueError("Use a built Poker3D runtime directory, not a source checkout.")
    m=load_manifest()
    def validate(data,row):
        if len(data)!=row["bytes"] or sha(data)!=row["sha256"]:
            raise ValueError(f"Exact SHA/size mismatch: {row['path']}")
    shell=m["required_shell"];path=root/shell["path"]
    for part in [path,*path.parents]:
        if part==root:break
        if part.is_symlink() or getattr(part,"is_junction",lambda:False)():raise ValueError("Linked shell path forbidden.")
    data=path.read_bytes()
    repair=json.loads(pathlib.Path(__file__).with_name("Poker2WallRepairV001Manifest.json").read_text())
    accepted=list(shell["accepted"])
    if shell["path"]==repair["path"] and repair["prior"] in accepted:accepted.append(repair["candidate"])
    if not any(len(data)==a["bytes"] and sha(data)==a["sha256"] for a in accepted):
        raise ValueError("Decision plaques require exact reviewed lower shell.")
    pending=[]
    with zipfile.ZipFile(overlay) as z:
        paths=[p for p in z.namelist() if not p.endswith("/")]
        if len(paths)!=len({p.casefold() for p in paths}) or set(paths)!={a["path"] for a in m["required_assets"]}:
            raise ValueError("Overlay must contain exactly the six known files; no duplicates.")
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
    return {"verified_shells":1,"verified_overlay_assets":len(m["required_assets"]),"new_files":len(pending),"applied":apply}
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--game-root",required=True);p.add_argument("--overlay",required=True);p.add_argument("--apply",action="store_true")
    a=p.parse_args();print(json.dumps(provision(a.game_root,a.overlay,a.apply)))
