"""Install only the exact reviewed East wing mesh over its certified current revision. Dry run default."""
import argparse,hashlib,json,pathlib,zipfile,tempfile,os
sha=lambda b:hashlib.sha256(b).hexdigest()
def catalog():return json.loads(pathlib.Path(__file__).with_name('EastReservePortalV001Runtime.json').read_text())
def provision(root,overlay,apply=False):
 root=pathlib.Path(root).resolve();m=catalog();a=m['asset']
 if (root/'.git').exists() or not (root/'Poker3D.exe').is_file() or not (root/'caldera.toml').is_file():raise ValueError('Use private built runtime, not source checkout')
 def path(row):
  p=root
  for part in pathlib.Path(row['path']).parts:
   p=p/part
   if p.is_symlink() or getattr(p,'is_junction',lambda:False)():raise ValueError('Linked path forbidden')
  p.resolve().relative_to(root);return p
 def valid(b,row):return len(b)==row['bytes'] and sha(b)==row['sha256']
 if any(not valid(path(row).read_bytes(),row) for row in m['required_baseline']):raise ValueError('Exact inherited geometry/texture prerequisite mismatch')
 if sha(pathlib.Path(overlay).read_bytes())!=m['overlay_sha256']:raise ValueError('Exact review archive checksum mismatch')
 with zipfile.ZipFile(overlay) as z:
  names=z.namelist()
  if len(names)!=len({p.casefold() for p in names}) or [p for p in names if p.startswith('assets/')]!=[a['path']]:raise ValueError('Unexpected overlay assets')
  b=z.read(a['path']);assert valid(b,a)
 dest=path(a);old=dest.read_bytes();same=valid(old,a)
 if not same and (len(old)!=a['old_bytes'] or sha(old)!=a['old_sha256']):raise ValueError('Existing wing differs from exact source revision; refuse replacement')
 if apply and not same:
  fd,tmp=tempfile.mkstemp(dir=dest.parent,prefix='.east-portal-',suffix='.tmp');t=pathlib.Path(tmp)
  try:
   with os.fdopen(fd,'wb') as f:f.write(b);f.flush();os.fsync(f.fileno())
   if not valid(t.read_bytes(),a) or dest.read_bytes()!=old:raise ValueError('Concurrent change or staged checksum mismatch')
   os.replace(t,dest)
   assert valid(dest.read_bytes(),a)
  finally:t.unlink(missing_ok=True)
 return {'verified_baseline':len(m['required_baseline']),'would_replace':not same,'applied':apply,'same':same}
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game-root',required=True);p.add_argument('--overlay',required=True);p.add_argument('--apply',action='store_true');a=p.parse_args();print(json.dumps(provision(a.game_root,a.overlay,a.apply)))
