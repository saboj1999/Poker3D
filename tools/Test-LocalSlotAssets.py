#!/usr/bin/env python3
# Small installer fixture; no external assets needed.
import importlib.util, tempfile, hashlib
from pathlib import Path
path=Path(__file__).resolve().with_name('Install-LocalSlotAssets.py')
s=importlib.util.spec_from_file_location('slot_install',path);m=importlib.util.module_from_spec(s);s.loader.exec_module(m)
def manifest(p,b):return {'path':p,'sha256':hashlib.sha256(b).hexdigest(),'bytes':len(b)}
with tempfile.TemporaryDirectory() as d:
    d=Path(d);src=d/'source';dst=d/'runtime';src.mkdir();dst.mkdir();(dst/'caldera.toml').touch()
    a='assets/models/slots-v007-dynamic/first.glb';b='assets/textures/slot-v007-symbol-0.png'
    for p,content in ((a,b'first'),(b,b'second')):
        f=src/p;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(content)
    files=[manifest(a,b'first'),manifest(b,b'second')]
    (src/b).write_bytes(b'bad')
    try:m.install(src,dst,files,'fake');assert False
    except ValueError:pass
    assert not (dst/a).exists()
    (src/b).write_bytes(b'second');assert m.install(src,dst,files,'fake')==2
    assert (dst/a).read_bytes()==b'first' and (dst/b).read_bytes()==b'second'
    assert (dst/'assets/models/slots-v007-dynamic/runtime-installed.sha256').read_text()=='fake\n'
    (dst/'.git').mkdir()
    try:m.install(src,dst,files,'fake');assert False
    except ValueError:pass
print('Slot installer fixture PASS: hash fail before write, verified copy, exact marker, source checkout refusal.')
