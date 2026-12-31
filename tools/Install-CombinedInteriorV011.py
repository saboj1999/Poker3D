"""Exact last visual overlay. Dry-run default. Use a closed staged runtime, never a checkout."""
import argparse, hashlib, json, os, pathlib, stat, tempfile, zipfile
MANIFEST=pathlib.Path(__file__).with_name("CombinedInteriorV011.json")
def pin(d):return dict(bytes=len(d),sha256=hashlib.sha256(d).hexdigest())
def manifest():
 b=MANIFEST.read_bytes()
 if pin(b)['sha256']!='351106c9a5383fd27ef8fb259ca2fc81a355dd1082c72b2a181f271f06ceba27':raise ValueError('Combined contract differs')
 return json.loads(b)
def safe(root,p):
 x=pathlib.PurePosixPath(p)
 if x.is_absolute() or '..' in x.parts or '\\' in p or ':' in p:raise ValueError('Unsafe path')
 f=root
 for part in x.parts:
  f=f/part
  if f.is_symlink() or getattr(f,'is_junction',lambda:False)() or (f.exists() and getattr(f.stat(),'st_file_attributes',0)&1024):raise ValueError('Linked path')
 f.resolve().relative_to(root)
 if not f.is_file():raise ValueError('Missing runtime '+p)
 return f
def payload(zpath,m,prefix=''):
 expected={prefix+r['path']:r['candidate'] for r in m['assets']}
 if prefix:expected.update({prefix+r['path']:{k:r[k] for k in ('bytes','sha256')} for r in m['dependencies']})
 with zipfile.ZipFile(zpath) as z:
  names=[x.filename for x in z.infolist() if not x.is_dir()]
  if len(names)!=len(set(x.casefold() for x in names)) or (not prefix and set(names)!=set(expected)) or (prefix and not set(expected)<=set(names)):raise ValueError('ZIP file set mismatch')
  result={}
  for p,w in expected.items():
   if z.getinfo(p).file_size!=w['bytes'] or pin(b:=z.read(p))!=w:raise ValueError('ZIP content mismatch: '+p)
   result[p]=b
 return result
def provision(root,overlay,apply=False):
 root=pathlib.Path(root).resolve(strict=True)
 if (root/'.git').exists():raise ValueError('Use built runtime')
 m=manifest();exe=safe(root,'Poker3D.exe').read_bytes();safe(root,'caldera.toml')
 if any(x.encode() not in exe for x in [m['marker']]+m['required_markers']):raise ValueError('Matching binary required')
 new=payload(overlay,m);pending=[];installed=0
 for r in m['dependencies']:
  if pin(safe(root,r['path']).read_bytes())!={k:r[k] for k in ('bytes','sha256')}:raise ValueError('Dependency mismatch '+r['path'])
 for r in m['assets']:
  p=safe(root,r['path']);old=p.read_bytes()
  if pin(old)==r['prior']:pending.append((p,old,new[r['path']]))
  elif pin(old)==r['candidate']:installed+=1
  else:raise ValueError('Unknown prior '+r['path'])
 if pending and installed:raise ValueError('Partial combined profile')
 if apply and pending:
  with tempfile.TemporaryDirectory(prefix='.combined-',dir=root) as d:
   d=pathlib.Path(d);changed=[]
   try:
    for i,(p,old,new) in enumerate(pending):
     (d/f'{i}.new').write_bytes(new);(d/f'{i}.old').write_bytes(old)
    for i,(p,old,new) in enumerate(pending):
     if safe(root,p.relative_to(root).as_posix()).read_bytes()!=old:raise ValueError('Changed during install')
     os.replace(d/f'{i}.new',p);changed.append((i,p))
     if p.read_bytes()!=new:raise ValueError('Post-copy mismatch')
   except BaseException:
    for i,p in reversed(changed):os.replace(d/f'{i}.old',p)
    raise
 return dict(matched_prior=len(pending),matched_postimages=installed,replaced=len(pending) if apply else 0,dependency_count=len(m['dependencies']))
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game-root');p.add_argument('--overlay',required=True);p.add_argument('--apply',action='store_true');p.add_argument('--check-playtest',action='store_true');a=p.parse_args()
 if a.check_playtest:
  if a.apply or a.game_root:p.error('Read-only archive mode')
  print(json.dumps(dict(verified_playtest_files=len(payload(a.overlay,manifest(),'Poker3D/')))))
 else:
  if not a.game_root:p.error('--game-root required')
  print(json.dumps(provision(a.game_root,a.overlay,a.apply)))
