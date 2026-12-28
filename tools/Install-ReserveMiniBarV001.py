"""Exact source-paired private Reserve mini bar install, dry run default."""
import argparse,hashlib,json,pathlib,zipfile,os,tempfile
sha=lambda b:hashlib.sha256(b).hexdigest()
def catalogue():return json.loads(pathlib.Path(__file__).with_name('ReserveMiniBarV001Runtime.json').read_text())
def provision(root,overlay,apply=False):
 root=pathlib.Path(root).resolve();m=catalogue();assert len(m['required_assets'])==2 and len(m['required_baseline'])==19
 if (root/'.git').exists() or not (root/'Poker3D.exe').is_file() or not (root/'caldera.toml').is_file():raise ValueError('Use matching built private runtime, never source')
 def safe(r):
  p=root
  for part in pathlib.Path(r['path']).parts:
   p=p/part
   if p.is_symlink() or getattr(p,'is_junction',lambda:False)():raise ValueError('Linked path forbidden '+str(p))
  p.resolve().relative_to(root);return p
 def valid(b,r):return len(b)==r['bytes'] and sha(b)==r['sha256']
 for r in m['required_baseline']:
  if not valid(safe(r).read_bytes(),r):raise ValueError('Exact inherited dependency mismatch '+r['path'])
 if sha(pathlib.Path(overlay).read_bytes())!=m['overlay_sha256']:raise ValueError('Exact reviewed overlay archive mismatch')
 planned=[]
 with zipfile.ZipFile(overlay) as z:
  names=z.namelist()
  if len(names)!=2 or set(names)!={r['path'] for r in m['required_assets']}:raise ValueError('Expected precisely West shell and original companion asset')
  for r in m['required_assets']:
   dest=safe(r);data=z.read(r['path'])
   if not valid(data,r):raise ValueError('Exact overlay asset mismatch')
   old=dest.read_bytes() if dest.exists() else None
   if old is not None and valid(old,r):continue
   if 'old_sha256' in r:
    if old is None or sha(old)!=r['old_sha256'] or len(old)!=r['old_bytes']:raise ValueError('Refuse unknown West shell replacement')
   elif old is not None:raise ValueError('Refuse unknown service model overwrite')
   planned.append((r,dest,data,old))
 if apply:
  # New companion file first; rollback only our new path if the West migration fails.
  written=[]
  try:
   for r,dest,data,old in sorted(planned,key=lambda p:p[3] is not None):
    dest.parent.mkdir(parents=True,exist_ok=True)
    if old is None:
     with dest.open('xb') as f:written.append(dest);f.write(data)
    else:
     if dest.read_bytes()!=old:raise ValueError('Concurrent West shell edit')
     fd,tmp=tempfile.mkstemp(dir=dest.parent,prefix='.west-reserve-',suffix='.tmp');t=pathlib.Path(tmp)
     try:
      with os.fdopen(fd,'wb') as f:f.write(data);f.flush();os.fsync(f.fileno())
      if not valid(t.read_bytes(),r) or dest.read_bytes()!=old:raise ValueError('Staged checksum or concurrent edit')
      os.replace(t,dest)
     finally:t.unlink(missing_ok=True)
    if not valid(dest.read_bytes(),r):raise ValueError('Destination verification failed')
  except Exception:
   for d in written:d.unlink(missing_ok=True)
   raise
 return {'verified_baseline':len(m['required_baseline']),'pending':len(planned),'applied':apply}
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game-root',required=True);p.add_argument('--overlay',required=True);p.add_argument('--apply',action='store_true');a=p.parse_args();print(json.dumps(provision(a.game_root,a.overlay,a.apply)))
