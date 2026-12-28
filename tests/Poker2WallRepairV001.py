"""Exact prior B+ archive variants, one-file visual layer and existing optional decor installers."""
import hashlib,importlib.util,json,pathlib,sys,tempfile,zipfile
S=pathlib.Path(__file__).resolve().parents[1]
def load(name):
 spec=importlib.util.spec_from_file_location(name,S/"tools"/(name+".py"));v=importlib.util.module_from_spec(spec);spec.loader.exec_module(v);return v
I=load("Install-Poker2WallRepairV001");D=load("Install-ArchitecturalDecorV002");A=load("Install-CampaignAdsV007");P=load("Install-DecisionPlaquesV001")
m=I.manifest();path=m["path"]
overlay,base06,base07,manifest07,upper,decor,ads,oldads,plaques=map(pathlib.Path,sys.argv[1:])
sha=lambda b:hashlib.sha256(b).hexdigest()
def fail(fn):
 try:fn()
 except (ValueError,FileNotFoundError):return
 raise AssertionError("expected rejection")
def write(root,rel,data):
 p=root/rel;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(data)
def exact(root,cat):
 for p,h in cat.items():assert sha((root/p).read_bytes())==h,p
for prior,source in [(base06,S/"tools/BplusRuntimeAssets.json"),(base07,manifest07)]:
 b=json.loads(source.read_text());pins=b["required_assets"]
 assert len(pins)==325 and pins[path]==m["prior"]["sha256"] and sha(prior.read_bytes())==b["post_release_visual_finish"]["composed_archive_sha256"]
 with tempfile.TemporaryDirectory() as tmp, zipfile.ZipFile(prior) as z:
  root=pathlib.Path(tmp);assert len(z.namelist())==325 and set(z.namelist())==set(pins)
  for p,h in pins.items():
   data=z.read(p);assert sha(data)==h;write(root,p,data)
  write(root,"Poker3D.exe",b"test "+m["marker"].encode()+b" POKER3D_BPLUS_MAIN_BAR_V004");write(root,"caldera.toml",b"")
  old=(root/path).read_bytes();assert I.provision(root,overlay)=={"verified_dependencies":9,"changed_files":1,"applied":False} and (root/path).read_bytes()==old
  assert I.provision(root,overlay,True)["changed_files"]==1 and I.provision(root,overlay,True)["changed_files"]==0
  changed=pins.copy();changed[path]=m["candidate"]["sha256"];exact(root,changed)
  for r in D.load_manifest()["required_shells"]:
   if r["path"]!=path:write(root,r["path"],(upper/pathlib.Path(r["path"]).name).read_bytes())
  with zipfile.ZipFile(oldads) as oldz:
   for r in A.load_manifest()["required_shared_frame_textures"]:
    rel="caldera/"+r["path"];write(root,r["path"],oldz.read(rel))
  for inst,ov,n in [(D,decor,10),(A,ads,15),(P,plaques,6)]:
   assert inst.provision(root,ov)["new_files"]==n
   assert inst.provision(root,ov,True)["new_files"]==n
   assert inst.provision(root,ov,True)["new_files"]==0
  # Mutated same-size shell fails both layer and every dependent installer.
  good=(root/path).read_bytes();bad=good[:-1]+bytes([good[-1]^1]);write(root,path,bad)
  fail(lambda:I.provision(root,overlay,True))
  for inst,ov in [(D,decor),(A,ads),(P,plaques)]:fail(lambda inst=inst,ov=ov:inst.provision(root,ov,True))
  assert (root/path).read_bytes()==bad
  write(root,path,old)
  # Exact prior shell is still accepted for baseline and existing optional art.
  for inst,ov in [(D,decor),(A,ads),(P,plaques)]:assert inst.provision(root,ov,True)["new_files"]==0
  dep=m["dependencies"][0]["path"];saved=(root/dep).read_bytes();write(root,dep,b"bad");fail(lambda:I.provision(root,overlay,True));assert (root/path).read_bytes()==old;write(root,dep,saved)
  write(root,"Poker3D.exe",b"old build");fail(lambda:I.provision(root,overlay,True));write(root,"Poker3D.exe",b"test "+m["marker"].encode()+b" POKER3D_BPLUS_MAIN_BAR_V004")
  badzip=root/"bad.zip"
  with zipfile.ZipFile(badzip,"w") as wrong:wrong.writestr(path,good);wrong.writestr("unexpected",b"x")
  fail(lambda:I.provision(root,badzip,True))
  with zipfile.ZipFile(badzip,"w") as wrong:wrong.writestr(path,b"wrong")
  fail(lambda:I.provision(root,badzip,True));assert (root/path).read_bytes()==old
  assert I.provision(root,overlay,True)["changed_files"]==1;exact(root,changed)
  print(prior.name,"325 exact runtime pins; one changed path, 324 unchanged; 3 actual optional art installers/31 files, legacy and new gate, fail closed PASS")
ps=(S/"tools/New-PlaytestZip.ps1").read_text()
assert ps.count("$pin.Value = $poker2Repair.candidate.sha256")==1 and ps.count("$bplus.required_assets.PSObject.Properties)")==2
assert "Use-Poker2ReviewedShellPin $decorShells" in ps and "Use-Poker2ReviewedShellPin $adShells" in ps
assert "@($plaqueShell.accepted) + @($poker2Repair.candidate)" in ps
assert "if ($Poker2WallRepairV001)" in ps and "-cne '"+m["candidate"]["sha256"]+"'" in ps
print("PowerShell effective exact pre/post B+ pin and optional decor wiring static PASS; native Windows execution not performed.")
