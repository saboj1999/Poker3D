"""Exact reviewed overlay, baseline, strict install and package-source witness."""
import argparse,hashlib,importlib.util,json,pathlib,shutil,tempfile,zipfile
R=pathlib.Path(__file__).resolve().parent.parent
a=argparse.ArgumentParser();a.add_argument('overlay',type=pathlib.Path);a.add_argument('cage',type=pathlib.Path);a.add_argument('return_model',type=pathlib.Path);p=a.parse_args()
spec=importlib.util.spec_from_file_location('installer',R/'tools/Install-RecoveryClipboardV002.py');mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
m=mod.load_manifest();assert len(m['required_assets'])==2 and len(m['required_baseline'])==2
with zipfile.ZipFile(p.overlay) as z:
 assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))==2
 import struct
 glb=z.read(m['required_assets'][0]['path']);n=struct.unpack_from('<I',glb,12)[0];j=json.loads(glb[20:20+n]);assert j['images'][0]['uri']=='../../textures/recovery-clipboard-v001.png'
 assert sum(j['accessors'][p['indices']]['count']//3 for p in j['meshes'][0]['primitives'])==122
def refuse(fn):
 try:fn()
 except (ValueError,OSError):return
 raise AssertionError('unsafe overlay was accepted')
with tempfile.TemporaryDirectory() as td:
 root=pathlib.Path(td)/'built';root.mkdir();(root/'Poker3D.exe').touch();(root/'caldera.toml').touch()
 for row,src in zip(m['required_baseline'],[p.cage,p.return_model]):
  dest=root/row['path'];dest.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(src,dest);assert mod.sha(dest.read_bytes())==row['sha256']
 assert mod.provision(root,p.overlay)['new_files']==2
 assert not any((root/a['path']).exists()for a in m['required_assets'])
 assert mod.provision(root,p.overlay,True)['new_files']==2 and mod.provision(root,p.overlay,True)['new_files']==0
 for row in m['required_assets']:
  path=root/row['path'];assert mod.sha(path.read_bytes())==row['sha256']
 changed=root/m['required_assets'][0]['path'];exact=changed.read_bytes();changed.write_bytes(b'unknown');refuse(lambda:mod.provision(root,p.overlay,True));assert changed.read_bytes()==b'unknown';changed.write_bytes(exact)
 wrong=pathlib.Path(td)/'wrong.zip';wrong.write_bytes(p.overlay.read_bytes()+b'x');refuse(lambda:mod.provision(root,wrong,True))
 target=pathlib.Path(td)/'linked';target.write_bytes(exact);changed.unlink()
 try:changed.symlink_to(target)
 except OSError:pass
 else:refuse(lambda:mod.provision(root,p.overlay,True))
s=(R/'tools/New-PlaytestZip.ps1').read_text();assert 'RecoveryClipboardV002Runtime.json' in s and '$recoveryAssets.Count -ne 2' in s and '$recoveryManifest.marker' in s and 'foreach ($asset in ($queueAssets + $queueBase + $recoveryAssets))' in s
print('Exact two assets + two #48 baseline pins; GLB URI closure, 122 tris, ZIP CRC/SHA, dry run/apply/idempotent, unknown/hash/link refusal and package source PASS')
