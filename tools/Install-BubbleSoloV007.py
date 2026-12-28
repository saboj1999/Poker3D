"""Exact isolated preview overlay verifier. Dry-run defaults; --apply explicitly."""
from pathlib import Path
from zipfile import ZipFile
import argparse,hashlib,json
parser=argparse.ArgumentParser()
parser.add_argument('--overlay',type=Path,required=True);parser.add_argument('--game-root',type=Path,required=True)
parser.add_argument('--apply',action='store_true');a=parser.parse_args()
m=json.loads((Path(__file__).parent/'BubbleSoloV007Manifest.json').read_text())['required_files']
expected={i['path']:i for i in m};root=a.game_root.resolve();root.mkdir(parents=True,exist_ok=True) if a.apply else None
with ZipFile(a.overlay) as z:
 if len(z.namelist())!=len(expected) or set(z.namelist())!=set(expected):raise SystemExit('Unexpected, duplicate or missing archive path')
 data={}
 for n,v in expected.items():
  b=z.read(n)
  if len(b)!=v['bytes'] or hashlib.sha256(b).hexdigest()!=v['sha256']:raise SystemExit('Mismatch: '+n)
  target=(root/n).resolve()
  if root not in target.parents:raise SystemExit('Invalid target '+n)
  if target.exists() and (not target.is_file() or target.read_bytes()!=b):raise SystemExit('Conflicting existing asset: '+n)
  data[target]=b
 if a.apply:
  for target,b in data.items():
   target.parent.mkdir(parents=True,exist_ok=True)
   if not target.exists():target.write_bytes(b)
  for target,b in data.items():
   if target.read_bytes()!=b:raise SystemExit('Readback mismatch: '+str(target))
print(len(data),'exact assets; '+('applied/readback' if a.apply else 'verified dry-run'))
