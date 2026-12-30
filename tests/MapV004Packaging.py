"""Installer and exact manifest/ZIP proof; PowerShell native execution remains pending."""
import importlib.util,pathlib,tempfile,zipfile,sys,re,hashlib
src=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("installer",src/"tools/map-v004/InstallMapV004.py")
installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
overlay=pathlib.Path(sys.argv[1]);pins=installer.pins()
pack=(src/"tools/New-PlaytestZip.ps1").read_text()
pre=pack.split("# Map v004 runtime art is explicit",1)[1].split("$assetRoot",1)[0]
post=pack.split("if ($MapV004) {",2)[2]
found=set(re.findall(r"'(assets/textures/hud-map[^']+\.png)'",pre))
assert found==set(pins) and all(p not in (src/"tools/PlaytestRuntimeAssets.ps1").read_text() for p in pins)
assert "$playtestRuntimeNames += $mapExpected" in pre and "$required +=" in pre
assert "Get-FileHash" in pre and "ComputeHash" in post and "$entry.Count -ne 1" in post
assert "if ($IncludeSlotsV007)" in pack and pack.index("if ($IncludeSlotsV007)")<pack.index("# Map v004 runtime art")
assert "POKER3D_MAP_V005_LAYOUT338" in (src/"src/main.cpp").read_text()
with tempfile.TemporaryDirectory() as temp:
 root=pathlib.Path(temp);(root/"Poker3D.exe").write_bytes(b"baseline");(root/"caldera.toml").touch()
 try:installer.install(root,overlay,True);assert False
 except ValueError:pass
 (root/"Poker3D.exe").write_bytes(b"fixture "+installer.MARKER)
 assert installer.install(root,overlay)=={"verified_assets":7,"new_files":7,"applied":False}
 assert not any((root/p).exists() for p in pins)
 assert installer.install(root,overlay,True)["new_files"]==7
 assert installer.install(root,overlay,True)["new_files"]==0
 # Verify a staged ZIP proof of seven exact pins; baseline intentionally has none.
 with zipfile.ZipFile(root/"baseline.zip","w") as z:z.writestr("Poker3D/Poker3D.exe",b"baseline")
 with zipfile.ZipFile(root/"baseline.zip") as z:assert not any("hud-map-" in p for p in z.namelist())
 with zipfile.ZipFile(root/"candidate.zip","w") as z:
  for p in pins:z.write(root/p,"Poker3D/"+p)
 with zipfile.ZipFile(root/"candidate.zip") as z:
  assert len(z.namelist())==7
  for p,h in pins.items():assert hashlib.sha256(z.read("Poker3D/"+p)).hexdigest()==h
 bad=root/"bad.zip"
 with zipfile.ZipFile(bad,"w") as z:z.writestr(next(iter(pins)),b"bad")
 try:installer.install(root,bad,True);assert False
 except ValueError:pass
 bad2=root/"wrong.zip"
 with zipfile.ZipFile(overlay) as a,zipfile.ZipFile(bad2,"w") as z:
  for p in pins:z.writestr(p,b"bad" if p==next(iter(pins)) else a.read(p))
 try:installer.install(root,bad2,True);assert False
 except ValueError:pass
 badfile=root/next(iter(pins));badfile.write_bytes(b"existing conflict")
 try:installer.install(root,overlay,True);assert False
 except ValueError:assert badfile.read_bytes()==b"existing conflict"
print("Map exact seven-PNG installer/manifest/ZIP proof PASS: baseline exclusion, marker check, dry-run, complete SHA match, idempotence, reject partial/same-path bad/conflicting content; PS pre/post guards statically verified.")
