import hashlib,json,posixpath,struct,subprocess,sys,tempfile,zipfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
archive=Path(sys.argv[1]).resolve()
manifest=(root/'tools/PinballMidnightV002Assets.json').read_bytes()
assert hashlib.sha256(manifest).hexdigest()=="8b236d6f07764de86581a544d6dcaf6a3741f125019db59039e54e4b4133d3da"
rows={r['path']:r for r in json.loads(manifest)}
models={p for p in rows if p.endswith('.glb')}
assert len(rows)==67 and len(models)==34
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    refs=set()
    for p,r in rows.items():
        b=z.read(p)
        assert len(b)==r['bytes'] and hashlib.sha256(b).hexdigest()==r['sha256']
        if p in models:
            size=struct.unpack_from('<I',b,12)[0];data=json.loads(b[20:20+size])
            refs.update(posixpath.normpath(posixpath.join(posixpath.dirname(p),i['uri'])) for i in data.get('images',[]))
    assert refs==set(rows)-models
with tempfile.TemporaryDirectory() as tmp:
    runtime=Path(tmp)/'runtime';runtime.mkdir();(runtime/'caldera.toml').touch()
    command=[sys.executable,'-B',str(root/'tools/Install-PinballV002.py'),'--overlay',str(archive),'--game-root',str(runtime)]
    subprocess.run(command,check=True)
    marker=runtime/'assets/models/pinball-midnight-express-v002/runtime-installed.sha256'
    assert marker.read_text().strip()==hashlib.sha256(manifest).hexdigest()
    assert all(hashlib.sha256((runtime/p).read_bytes()).hexdigest()==r['sha256'] for p,r in rows.items())
    subprocess.run(command,check=True) # complete rerun unchanged
    bad=Path(tmp)/'bad.zip';bad.write_bytes(archive.read_bytes()[:-1]+b'x')
    bad_cmd=command.copy();bad_cmd[4]=str(bad)
    assert subprocess.run(bad_cmd,capture_output=True).returncode!=0
    assert marker.read_text().strip()==hashlib.sha256(manifest).hexdigest()
    (runtime/'.git').mkdir()
    assert subprocess.run(command,capture_output=True).returncode!=0
ps=(root/'tools/New-PlaytestZip.ps1').read_text()
assert 'Pinball ZIP hash mismatch' in ps and 'Pinball ZIP marker mismatch' in ps and 'Pinball catalogue digest mismatch' in ps
print('Pinball runtime PASS: exact 67 paths (34 GLBs/33 textures), full URI closure, approved archive/manifest SHA, complete installer readback/rerun, altered archive and source checkout refusal; package guards static')
