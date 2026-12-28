import importlib.util,pathlib,tempfile,zipfile,sys
src=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("installer",src/"tools/Install-ArchitecturalDecorV002.py")
installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
fixture,overlay=map(pathlib.Path,sys.argv[1:])
m=installer.load_manifest()
with tempfile.TemporaryDirectory() as tmp,zipfile.ZipFile(fixture) as base:
 root=pathlib.Path(tmp);(root/"Poker3D.exe").touch();(root/"caldera.toml").touch()
 for r in m["required_shells"]:
  p=root/r["path"];p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(base.read("base/"+p.name))
 assert installer.provision(root,overlay)=={"verified_shells":3,"verified_overlay_assets":10,"new_files":10,"applied":False}
 assert not any((root/a["path"]).exists() for a in m["required_assets"])
 assert installer.provision(root,overlay,True)["new_files"]==10
 assert installer.provision(root,overlay,True)["new_files"]==0
 # Exact base change and partial overlay fail before touching existing files.
 shell=root/m["required_shells"][0]["path"];saved=shell.read_bytes();shell.write_bytes(saved[:-1]+bytes([saved[-1]^1]))
 try:installer.provision(root,overlay,True);assert False
 except ValueError:pass
 shell.write_bytes(saved)
 bad=root/"bad.zip"
 with zipfile.ZipFile(bad,"w") as z:z.writestr(m["required_assets"][0]["path"],b"wrong")
 try:installer.provision(root,bad,True);assert False
 except ValueError:pass
 p=root/m["required_assets"][0]["path"];backup=p.with_name("linked-target");p.rename(backup)
 try:
  p.symlink_to(backup.name)
 except OSError as e:
  if getattr(e,"winerror",None)!=1314:raise
  print("SKIP physical symlink fixture: Windows symlink privilege unavailable")
 else:
  try:installer.provision(root,overlay,True);assert False
  except ValueError:assert p.is_symlink() and backup.exists()
  p.unlink()
 backup.rename(p)
 p.write_bytes(b"wrong")
 try:installer.provision(root,overlay,True);assert False
 except ValueError:assert p.read_bytes()==b"wrong"
print("Exact SHA installer PASS: dry-run no write, all ten assets verified, idempotent, reject changed shell/partial overlay/conflicting destination/linked destination.")
