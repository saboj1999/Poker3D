"""Exact approved overlay tests; pass runtime overlay and cached Rev09 subset ZIP."""
import hashlib, importlib.util, json, pathlib, shutil, sys, tempfile, zipfile
P=pathlib.Path(__file__).resolve().parents[1];spec=importlib.util.spec_from_file_location('installer',P/'tools/Install-PrizeDetailV007.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
rows=json.loads(m.MANIFEST.read_text());names={r['path'] for r in rows};sha=lambda b:hashlib.sha256(b).hexdigest()
assert len(names)==19
allow=set((P/'tools/PrizeV006Assets.txt').read_text().splitlines());assert names<=allow
for file in ('LocalCasinoAssets-v0.1.0.json','LocalCasinoAssets-Deco.json'):
 pins={e['path']:e['sha256'] for e in json.loads((P/'tools'/file).read_text())}
 assert all(pins[r['path']]==r['sha256'] for r in rows)
script=(P/'tools/New-PlaytestZip.ps1').read_text();assert m.DIGEST in script and 'Prize detail runtime differs' in script and 'Prize detail ZIP entry checksum mismatch' in script
if len(sys.argv)==1:
 print('Prize detail source pin/allowlist and packaging guard PASS (external exact overlay required for migration tests)');raise SystemExit
archive=pathlib.Path(sys.argv[1]).resolve();old=pathlib.Path(sys.argv[2]).resolve();assert sha(old.read_bytes())=='9f199b88d4a5250abf587666fe39e8e86914c32fd41be4958563da4f5b219327';assert sha(archive.read_bytes())=='377688a9181271b791009d8b36d79fa9a4a3e90bf734dccdbc9dc0cb61c01bcb'
def seed(root):
 with zipfile.ZipFile(old) as z:
  for r in rows:
   p=root/r['path'];p.parent.mkdir(parents=True,exist_ok=True);data=z.read('Poker3D/'+r['path']);assert len(data)==r['previous_bytes'] and sha(data)==r['previous_sha256'];p.write_bytes(data)
def digest(root):return {r['path']:sha((root/r['path']).read_bytes()) for r in rows}
def refuse(fn):
 try:fn()
 except (ValueError,zipfile.BadZipFile,FileNotFoundError):return
 raise AssertionError('Conflict was not rejected')
with tempfile.TemporaryDirectory() as d:
 d=pathlib.Path(d);root=d/'old';seed(root);before=digest(root)
 assert m.install(archive,root,False)==19 and digest(root)==before
 assert m.install(archive,root,True)==19 and all(digest(root)[r['path']]==r['sha256'] for r in rows)
 updated=digest(root);assert m.install(archive,root,True)==19 and digest(root)==updated
 wrong=d/'wrong';seed(wrong);p=wrong/rows[-1]['path'];p.write_bytes(b'wrong');baseline=digest(wrong);refuse(lambda:m.install(archive,wrong,True));assert digest(wrong)==baseline
 missing=d/'missing';seed(missing);(missing/rows[-1]['path']).unlink();refuse(lambda:m.install(archive,missing,True));assert sha((missing/rows[0]['path']).read_bytes())==rows[0]['previous_sha256']
 fresh=d/'fresh';seed(fresh);bad=d/'bad.zip'
 with zipfile.ZipFile(archive) as z,zipfile.ZipFile(bad,'w')as out:
  for name in z.namelist():out.writestr(name,b'tampered' if name==rows[-1]['path'] else z.read(name))
 refuse(lambda:m.install(bad,fresh,True));assert digest(fresh)==before
 duplicate=d/'duplicate.zip'
 with zipfile.ZipFile(archive)as z,zipfile.ZipFile(duplicate,'w')as out:
  for name in z.namelist():out.writestr(name,z.read(name))
  out.writestr(rows[0]['path'].upper(),b'case alias')
 refuse(lambda:m.install(duplicate,fresh,True));assert digest(fresh)==before
 # Link targets and root aliases must never be admitted (where supported).
 try:
  alias=d/'root-alias';alias.symlink_to(fresh,target_is_directory=True)
  refuse(lambda:m.install(archive,alias,True));assert digest(fresh)==before
  p=fresh/rows[-1]['path'];p.unlink();p.symlink_to(root/rows[-1]['path']);refuse(lambda:m.install(archive,fresh,True));assert sha((fresh/rows[0]['path']).read_bytes())==rows[0]['previous_sha256']
 except OSError:print('Windows symlink creation unavailable in this fixture')
print('PASS: exact 19 source/ZIP pins, dry-run old, apply/readback, repeat, wrong existing, missing, archive tamper, duplicate case path, link refusals')
