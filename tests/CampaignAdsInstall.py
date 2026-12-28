import importlib.util,pathlib,tempfile,zipfile,sys
src=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("installer",src/"tools/Install-CampaignAdsV007.py")
installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
fixture,review,overlay=map(pathlib.Path,sys.argv[1:])
m=installer.load_manifest()
with tempfile.TemporaryDirectory() as tmp,zipfile.ZipFile(fixture) as base,zipfile.ZipFile(review) as approved:
 root=pathlib.Path(tmp);(root/"Poker3D.exe").touch();(root/"caldera.toml").touch()
 for r in m["required_shells"]:
  p=root/r["path"];p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(base.read("base/"+p.name))
 for r in m["required_shared_frame_textures"]:
  p=root/r["path"];p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(approved.read("caldera/"+r["path"]))
 assert installer.provision(root,overlay)=={"verified_shells":2,"verified_shared_textures":6,"verified_overlay_assets":15,"new_files":15,"applied":False}
 assert not any((root/a["path"]).exists() for a in m["required_assets"])
 assert installer.provision(root,overlay,True)["new_files"]==15
 assert installer.provision(root,overlay,True)["new_files"]==0
 for groups in ("required_shells","required_shared_frame_textures","required_assets"):
  p=root/m[groups][0]["path"];saved=p.read_bytes();p.write_bytes(b"wrong")
  try:installer.provision(root,overlay,True);assert False
  except ValueError:assert p.read_bytes()==b"wrong"
  p.write_bytes(saved)
 bad=root/"bad.zip"
 with zipfile.ZipFile(bad,"w") as z:z.writestr(m["required_assets"][0]["path"],b"wrong")
 try:installer.provision(root,bad,True);assert False
 except ValueError:pass
 print("Campaign v007 installer PASS: dry-run, exact 15 new assets, preserve 8 prerequisites, idempotence, failure on changed shell/shared/new file or incomplete overlay.")
