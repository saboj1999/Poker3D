import importlib.util,tempfile,pathlib,sys,zipfile,warnings
P=pathlib.Path(__file__).resolve().parent.parent
sp=importlib.util.spec_from_file_location('install',P/'tools/Install-DecisionPlaquesV001.py');mod=importlib.util.module_from_spec(sp);sp.loader.exec_module(mod)
assert len(sys.argv)==4
overlay=pathlib.Path(sys.argv[1]);shells=[pathlib.Path(p) for p in sys.argv[2:]]
m=mod.load_manifest();first=m['required_assets'][0]['path']
for s in shells:
 with tempfile.TemporaryDirectory() as tmp:
  root=pathlib.Path(tmp);(root/'Poker3D.exe').touch();(root/'caldera.toml').touch()
  shell=root/m['required_shell']['path'];shell.parent.mkdir(parents=True);shell.write_bytes(s.read_bytes())
  assert mod.provision(root,overlay)['new_files']==6 and not (root/first).exists()
  assert mod.provision(root,overlay,True)['new_files']==6
  assert mod.provision(root,overlay,True)['new_files']==0
  before=(root/first).read_bytes()
  bad=bytearray(before);bad[-1]^=1;(root/first).write_bytes(bad)
  try:mod.provision(root,overlay,True);raise AssertionError('accepted corrupt destination')
  except ValueError:pass
  assert (root/first).read_bytes()==bad;(root/first).write_bytes(before)
  bad=bytearray(shell.read_bytes());bad[-1]^=1;shell.write_bytes(bad)
  try:mod.provision(root,overlay,True);raise AssertionError('accepted unknown shell')
  except ValueError:pass
  shell.write_bytes(s.read_bytes())
  for mode in ('extra','dup','missing','bad'):
   test=root/'bad.zip'
   with warnings.catch_warnings():
    warnings.simplefilter('ignore')
    with zipfile.ZipFile(overlay) as src,zipfile.ZipFile(test,'w') as dst:
     for p in src.namelist():
      if mode=='missing' and p==first:continue
      b=src.read(p)
      dst.writestr(p,b[:-1]+b'X' if mode=='bad' and p==first else b)
     if mode=='extra':dst.writestr('other.glb',b'unknown')
     if mode=='dup':dst.writestr(first,src.read(first))
   try:mod.provision(root,test,True);raise AssertionError('accepted '+mode)
   except ValueError:pass
  print('exact shell',s.stat().st_size,'dry-run, install, repeat, corrupt, missing, extra, duplicate, unknown shell PASS')
