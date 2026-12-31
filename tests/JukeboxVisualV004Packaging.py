"""Private exact overlay installer, manifest, source guard and optional package policy witness."""
import importlib.util,pathlib,tempfile,zipfile,sys,re,hashlib,json
SRC=pathlib.Path(__file__).resolve().parents[1];OVERLAY=pathlib.Path(sys.argv[1]);BASE=pathlib.Path(sys.argv[2])
spec=importlib.util.spec_from_file_location("install",(SRC/'tools/Install-JukeboxVisualV004.py'))
inst=importlib.util.module_from_spec(spec);spec.loader.exec_module(inst)
m=inst.manifest();paths={x['path']:x for x in m['required_assets']};assert len(paths)==11
assert len(m['required_baseline'])==13
def sha(b):return hashlib.sha256(b).hexdigest()
assert sha(OVERLAY.read_bytes())==m['overlay_sha256']
p=(SRC/'tools/New-PlaytestZip.ps1').read_text();h=(SRC/'src/JukeboxVisuals.h').read_text()
assert sha((SRC/'tools/JukeboxVisualV004Runtime.json').read_bytes()) in p
assert {q:int(n) for q,n in re.findall(r'\{"([^"]+)",(\d+)u\}',h)}=={q:r['bytes'] for q,r in paths.items()}
pre=p.split('# Visual-only jukebox overlay',1)[1].split('$prizeDetailManifest',1)[0]
post=p.split("if ($IncludeJukeboxVisualV004) {",2)[2].split("if ($IncludeSlotsV007)",1)[0]
assert set(re.findall(r"'(assets/[^']+)'",pre))==set(paths)
assert '$playtestRuntimeNames += $jukeExpected' in pre and 'Get-FileHash' in pre and '$matches.Count -ne 1' in post and 'ComputeHash' in post
assert not any(q in (SRC/'tools/PlaytestRuntimeAssets.ps1').read_text() for q in paths)
assert m['marker'] in (SRC/'src/main.cpp').read_text()
assert '[switch] $IncludeJukeboxVisualV004' in p
def rejects(fn):
 try:fn()
 except (ValueError,OSError):return
 raise AssertionError('unexpected accept')
with tempfile.TemporaryDirectory() as d:
 root=pathlib.Path(d);(root/'Poker3D.exe').write_bytes(b'old');(root/'caldera.toml').touch()
 for r in m['required_baseline']:
  f=root/r['path'];f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes((BASE/r['path']).read_bytes())
  assert sha(f.read_bytes())==r['sha256']
 rejects(lambda:inst.install(root,OVERLAY))
 (root/'Poker3D.exe').write_bytes(b'fixture '+m['marker'].encode());r=inst.install(root,OVERLAY)
 assert r=={'verified_baseline':13,'verified_assets':11,'new_files':11,'applied':False}
 assert not any((root/q).exists() for q in paths)
 assert inst.install(root,OVERLAY,True)['new_files']==11
 assert inst.install(root,OVERLAY,True)['new_files']==0
 for q,r in paths.items():assert sha((root/q).read_bytes())==r['sha256']
 for q,r in paths.items():
  f=root/q;data=f.read_bytes();f.write_bytes(b'x'*len(data));rejects(lambda:inst.install(root,OVERLAY,True));assert f.read_bytes()==b'x'*len(data);f.write_bytes(data)
 for r in m['required_baseline']:
  f=root/r['path'];data=f.read_bytes();f.unlink();rejects(lambda:inst.install(root,OVERLAY,True));f.write_bytes(data)
 # Baseline ZIP whitelist must not accidentally bundle the new variants; candidate exact.
 baseline_zip=root/'baseline.zip'
 with zipfile.ZipFile(baseline_zip,'w') as z:
  for r in m['required_baseline']:z.write(root/r['path'],'Poker3D/'+r['path'])
 with zipfile.ZipFile(baseline_zip) as z:assert not any('Poker3D/'+q in z.namelist() for q in paths)
 with zipfile.ZipFile(root/'candidate.zip','w') as z:
  for q,r in paths.items():z.write(root/q,'Poker3D/'+q)
 with zipfile.ZipFile(root/'candidate.zip') as z:
  assert len(z.namelist())==11
  for q,r in paths.items():assert sha(z.read('Poker3D/'+q))==r['sha256']
 bad=root/'bad.zip';bad.write_bytes(OVERLAY.read_bytes()+b'x');rejects(lambda:inst.install(root,bad,True))
 print('PASS: 11 exact approved overlays, 13 legacy fallback dependency pins; source marker, dry-run, full install/idempotence, 11 same-size corrupt destination rejects, 13 missing fallback rejects, altered archive reject; statically checked opt-in Windows ZIP pre/post path/length/SHA guards. PowerShell/native execution not performed.')
