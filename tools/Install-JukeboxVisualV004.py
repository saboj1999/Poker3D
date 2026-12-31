"""Install only exact reviewed visual assets; retain original fallback files; dry-run default."""
import argparse,hashlib,json,pathlib,zipfile
def sha(data):return hashlib.sha256(data).hexdigest()
def manifest():return json.loads(pathlib.Path(__file__).with_name('JukeboxVisualV004Runtime.json').read_text())
def install(root,overlay,apply=False):
    root=pathlib.Path(root).resolve();m=manifest()
    if (root/'.git').exists() or not (root/'Poker3D.exe').is_file() or not (root/'caldera.toml').is_file():
        raise ValueError('Use a built runtime directory, not source.')
    if m['marker'].encode() not in (root/'Poker3D.exe').read_bytes():
        raise ValueError('Matching jukebox visual source build required.')
    def safe(row):
        p=root
        for part in pathlib.Path(row['path']).parts:
            if part in ('..','.') or part.startswith('/'):raise ValueError('Unsafe path')
            p=p/part
            if p.is_symlink() or getattr(p,'is_junction',lambda:False)():raise ValueError('No linked assets.')
        p.resolve().relative_to(root);return p
    def exact(data,row):
        if len(data)!=row['bytes'] or sha(data)!=row['sha256']:raise ValueError('Asset mismatch: '+row['path'])
    for row in m['required_baseline']:exact(safe(row).read_bytes(),row)
    overlay=pathlib.Path(overlay)
    if sha(overlay.read_bytes())!=m['overlay_sha256']:raise ValueError('Overlay SHA mismatch.')
    pending=[]
    with zipfile.ZipFile(overlay) as z:
        names=z.namelist();expected={r['path'] for r in m['required_assets']}
        if set(names)!=expected or len(names)!=len({s.casefold() for s in names}):raise ValueError('Exactly 11 files required.')
        for row in m['required_assets']:
            data=z.read(row['path']);exact(data,row);p=safe(row)
            if p.exists():exact(p.read_bytes(),row)
            else:pending.append((p,data,row))
    made=[]
    if apply:
        try:
            for p,data,row in pending:
                p.parent.mkdir(parents=True,exist_ok=True)
                with p.open('xb') as stream:made.append(p);stream.write(data)
                exact(p.read_bytes(),row)
        except Exception:
            for p in reversed(made):p.unlink(missing_ok=True)
            raise
    return {'verified_baseline':len(m['required_baseline']),'verified_assets':len(m['required_assets']),'new_files':len(pending),'applied':apply}
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('--game-root',required=True);a.add_argument('--overlay',required=True);a.add_argument('--apply',action='store_true');v=a.parse_args();print(json.dumps(install(v.game_root,v.overlay,v.apply)))
