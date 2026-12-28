"""Install one exact private visual lower-shell layer after reviewed B+ geometry. Dry-run default."""
import argparse,hashlib,json,os,pathlib,tempfile,zipfile
def sha(data):return hashlib.sha256(data).hexdigest()
def manifest():return json.loads(pathlib.Path(__file__).with_name("Poker2WallRepairV001Manifest.json").read_text())
def known(data,row):return len(data)==row["bytes"] and sha(data)==row["sha256"]
def provision(root,overlay,apply=False):
    root=pathlib.Path(root).resolve();m=manifest()
    if (root/".git").exists() or not (root/"Poker3D.exe").is_file() or not (root/"caldera.toml").is_file():
        raise ValueError("Use a built Poker3D runtime directory, not a source checkout.")
    def path(rel):
        p=root
        for part in pathlib.PurePosixPath(rel).parts:
            if part in ("..",".","/"):raise ValueError("Unsafe path")
            p=p/part
            if p.is_symlink() or getattr(p,"is_junction",lambda:False)():raise ValueError("Linked path forbidden.")
        p.resolve().relative_to(root)
        return p
    exe=path("Poker3D.exe").read_bytes()
    if m["marker"].encode() not in exe or b"POKER3D_BPLUS_MAIN_BAR_V004" not in exe:
        raise ValueError("Build matching compatible Poker2 and B+ source first.")
    for row in m["dependencies"]:
        if not known(path(row["path"]).read_bytes(),row):raise ValueError("Exact unchanged texture dependency differs: "+row["path"])
    dest=path(m["path"]);before=dest.read_bytes()
    if not (known(before,m["prior"]) or known(before,m["candidate"])):raise ValueError("Unknown installed lower shell; no replacement.")
    with zipfile.ZipFile(overlay) as z:
        if z.namelist()!=[m["path"]]:raise ValueError("Overlay must contain exactly one known lower shell path.")
        data=z.read(m["path"])
        if not known(data,m["candidate"]):raise ValueError("Exact candidate differs.")
    changed=before!=data
    if apply and changed:
        tmp=None
        try:
            with tempfile.NamedTemporaryFile(prefix=".poker2wall-",dir=dest.parent,delete=False) as f:
                tmp=pathlib.Path(f.name);f.write(data);f.flush();os.fsync(f.fileno())
            if not known(tmp.read_bytes(),m["candidate"]) or path(m["path"]).read_bytes()!=before:
                raise ValueError("Destination changed during staging.")
            os.replace(tmp,dest);tmp=None
        finally:
            if tmp is not None:tmp.unlink(missing_ok=True)
    return {"verified_dependencies":len(m["dependencies"]),"changed_files":int(changed),"applied":apply}
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--game-root",required=True);p.add_argument("--overlay",required=True);p.add_argument("--apply",action="store_true");a=p.parse_args();print(json.dumps(provision(a.game_root,a.overlay,a.apply)))
