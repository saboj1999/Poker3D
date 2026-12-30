"""Install exact optional 14-path Gallery V001 overlay against the verified Rev13 lower shell; dry run default."""
import argparse,hashlib,json,pathlib,zipfile,stat
def digest(data):return hashlib.sha256(data).hexdigest()
def load_manifest():return json.loads(pathlib.Path(__file__).with_name("CasinoGalleryV001Runtime.json").read_text())
def provision(root,overlay,apply=False):
    root=pathlib.Path(root).resolve()
    if (root/".git").exists() or not (root/"Poker3D.exe").is_file() or not (root/"caldera.toml").is_file():
        raise ValueError("Use a matching built runtime, not a source checkout.")
    m=load_manifest()
    def validate(data,row):
        if len(data)!=row["bytes"] or digest(data)!=row["sha256"]:
            raise ValueError("Exact SHA/size mismatch: "+row["path"])
    def destination(row):
        p=root/row["path"];p.resolve().relative_to(root)
        item=root
        for part in pathlib.Path(row["path"]).parts:
            item=item/part
            if item.is_symlink() or getattr(item,"is_junction",lambda:False)():
                raise ValueError("Linked asset path forbidden")
            if item.exists() and getattr(item.lstat(),"st_file_attributes",0)&getattr(stat,"FILE_ATTRIBUTE_REPARSE_POINT",0):
                raise ValueError("Reparse point asset path forbidden")
        return p
    for row in m["required_baseline"]:validate(destination(row).read_bytes(),row)
    if digest(pathlib.Path(overlay).read_bytes())!=m["overlay_sha256"]:raise ValueError("Reviewed archive SHA mismatch")
    pending=[]
    with zipfile.ZipFile(overlay) as z:
        names=z.namelist()
        if len(names)!=len({n.casefold() for n in names}) or set(names)!={r["path"] for r in m["required_assets"]}:
            raise ValueError("Overlay must contain exactly the reviewed 14 files")
        for row in m["required_assets"]:
            data=z.read(row["path"]);validate(data,row);p=destination(row)
            if p.exists():validate(p.read_bytes(),row)
            else:pending.append((p,data))
    made=[]
    if apply:
        try:
            for p,data in pending:
                p.parent.mkdir(parents=True,exist_ok=True)
                with p.open("xb") as f:made.append(p);f.write(data)
                if digest(p.read_bytes())!=digest(data):raise ValueError("Install verification failed")
        except Exception:
            for p in reversed(made):p.unlink(missing_ok=True)
            raise
    return {"verified_baseline":len(m["required_baseline"]),"verified_overlay_assets":len(m["required_assets"]),"new_files":len(pending),"applied":apply}
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--game-root",required=True);p.add_argument("--overlay",required=True);p.add_argument("--apply",action="store_true");a=p.parse_args()
    print(json.dumps(provision(a.game_root,a.overlay,a.apply)))
