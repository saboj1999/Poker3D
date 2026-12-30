"""Exact isolated preview overlay verifier. Dry-run defaults; --apply explicitly."""
from pathlib import Path
from zipfile import ZipFile
import argparse,hashlib,json
parser=argparse.ArgumentParser()
parser.add_argument('--overlay',type=Path,required=True);parser.add_argument('--game-root',type=Path,required=True)
parser.add_argument('--apply',action='store_true');a=parser.parse_args()
manifest_bytes=(Path(__file__).parent/'BubbleMultiV003Manifest.json').read_bytes()
if hashlib.sha256(manifest_bytes).hexdigest()!='deb5c937489a342195924494376ecedbea4e5a32254a327cbe818db018f8a7c8':raise SystemExit('Catalog digest mismatch')
m=json.loads(manifest_bytes);expected={i['path']:i for i in m['required_files']};root=a.game_root.absolute()
def linked(path):
 return path.is_symlink() or getattr(path,'is_junction',lambda:False)()
if any(linked(p) for p in (root,*root.parents)):raise SystemExit('Linked runtime root forbidden')
root=root.resolve()
def safe_target(n):
 target=root
 for part in Path(n).parts:
  target=target/part
  if linked(target):raise SystemExit('Linked asset destination: '+n)
 if not target.resolve().is_relative_to(root):raise SystemExit('Invalid target '+n)
 return target
for v in m['required_baseline']:
 target=safe_target(v['path'])
 if not target.is_file() or target.stat().st_size!=v['bytes'] or hashlib.sha256(target.read_bytes()).hexdigest()!=v['sha256']:raise SystemExit('Required existing asset mismatch: '+v['path'])
with ZipFile(a.overlay) as z:
 if len(z.namelist())!=len(expected) or set(z.namelist())!=set(expected):raise SystemExit('Unexpected, duplicate or missing archive path')
 data={}
 for n,v in expected.items():
  b=z.read(n)
  if len(b)!=v['bytes'] or hashlib.sha256(b).hexdigest()!=v['sha256']:raise SystemExit('Mismatch: '+n)
  target=safe_target(n)
  if target in data:raise SystemExit('Aliased destination: '+n)
  if target.exists() and (not target.is_file() or target.read_bytes()!=b):raise SystemExit('Conflicting existing asset: '+n)
  data[target]=b
 if a.apply:
  for target,b in data.items():
   target.parent.mkdir(parents=True,exist_ok=True)
   if not target.exists():target.write_bytes(b)
  for target,b in data.items():
   if target.read_bytes()!=b:raise SystemExit('Readback mismatch: '+str(target))
print(len(data),'exact assets; '+('applied/readback' if a.apply else 'verified dry-run'))
