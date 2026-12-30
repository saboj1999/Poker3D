import hashlib,json,posixpath,re,struct,subprocess,sys,tempfile,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]; archive=Path(sys.argv[1]).resolve()
digest=lambda b:hashlib.sha256(b).hexdigest()
manifest=(root/'tools/PinballMidnightV006Assets.json').read_bytes()
baked=(root/'tools/PinballMidnightV006BakedAssets.json').read_bytes()
assert digest(manifest)=="a05d554118c3dffae5cc0295339380b750c82e2999e06958f8c37823f65eef12"
assert digest(baked)=="835cb96e8a9662c871323d23ef4f181d8fdb41b486872c23e8cd6567688e384e"
rows={r['path']:r for r in json.loads(manifest)+json.loads(baked)}
models={p for p in rows if p.endswith('.glb')}
assert len(rows)==126 and len(models)==92
with zipfile.ZipFile(archive) as z:
 assert z.testzip() is None
 refs=set()
 for p,r in rows.items():
  b=z.read(p);assert len(b)==r['bytes'] and digest(b)==r['sha256']
  if p in models:
   size=struct.unpack_from('<I',b,12)[0];data=json.loads(b[20:20+size])
   refs.update(posixpath.normpath(posixpath.join(posixpath.dirname(p),i['uri'])) for i in data.get('images',[]))
 assert refs==set(rows)-models
 assert json.loads(z.read('qa/component-contract.json'))==json.loads((root/'tools/PinballV006GeometryContract.json').read_bytes())
contract=json.loads((root/'tools/PinballV006GeometryContract.json').read_bytes())
header=(root/'src/PinballBoardV006.h').read_text()
render=(root/'src/PinballMidnightParts.h').read_text()
expected=[]
for name,g in contract['outer_rails'].items():
 for a,b in zip(g['pts'],g['pts'][1:]):
  expected.append((a+b+[g['half'],g['normal_min'],g['normal_max']],name))
actual=[]
for line in header.splitlines():
 if '// ' in line and line.lstrip().startswith('{ {{'):
  values,name=line.split('// ',1);actual.append(([float(t) for t in re.findall(r'-?\d+(?:\.\d+)?',values)],name))
assert actual==expected and len(actual)==31
for part in contract['model_components']:
 if not part['caldera_path']:continue
 line=next(l for l in render.splitlines() if f'"{part["name"]}","{part["caldera_path"]}"' in l)
 p=line.split('",{',1)[-1].split('}',1)[0]
 assert max(abs(x-y) for x,y in zip([float(n[:-1]) for n in p.split(',')],part['pivot_gltf']))<1e-8
with tempfile.TemporaryDirectory() as tmp:
 runtime=Path(tmp)/'runtime';runtime.mkdir();(runtime/'caldera.toml').touch()
 command=[sys.executable,'-B',str(root/'tools/Install-PinballV006.py'),'--overlay',str(archive),'--game-root',str(runtime)]
 subprocess.run(command,check=True); marker=runtime/'assets/models/pinball-midnight-express-v006/runtime-installed.sha256'
 assert marker.read_text().strip()==digest(manifest)
 assert all(digest((runtime/p).read_bytes())==r['sha256'] for p,r in rows.items())
 subprocess.run(command,check=True)
 bad=Path(tmp)/'bad.zip';bad.write_bytes(archive.read_bytes()[:-1]+b'x')
 bad_cmd=command.copy();bad_cmd[4]=str(bad)
 assert subprocess.run(bad_cmd,capture_output=True).returncode!=0 and marker.read_text().strip()==digest(manifest)
 (runtime/'.git').mkdir();assert subprocess.run(command,capture_output=True).returncode!=0
print('V006 exact runtime PASS: 126 hashes (92 GLBs,34 closure textures), exact 31 source spans and 46 render pivots, idempotent installer and tamper/source rejection')
