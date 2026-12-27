"""Test exact old -> corrected atlas migration and pixel confinement using authorized overlays."""
import hashlib,importlib.util,io,json,pathlib,sys,tempfile,zipfile
from PIL import Image
import numpy as np
p=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("installer",p/"tools/Install-CardDecksV004.py")
installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
old,new=map(pathlib.Path,sys.argv[1:])
def sha(b):return hashlib.sha256(b).hexdigest()
with zipfile.ZipFile(old) as before,zipfile.ZipFile(new) as after,tempfile.TemporaryDirectory() as tmp:
    prev={x['path']:x for x in json.loads(before.read("CardDecksV004RuntimeAssets.json"))}
    next_={x['path']:x for x in json.loads(after.read("CardDecksV004RuntimeAssets.json"))}
    assert list(prev)==list(next_) and len(prev)==48
    changed={name for name in prev if prev[name]!=next_[name]}
    assert changed==set(installer.OLD_QUEEN_ATLASES)
    root=pathlib.Path(tmp)/"runtime"
    for name in prev:
        b,a=before.read(name),after.read(name)
        for row,data in [(prev[name],b),(next_[name],a)]:
            assert sha(data)==row['sha256'] and len(data)==row['bytes']
        if name not in changed:assert a==b
        else:
            assert sha(b)==installer.OLD_QUEEN_ATLASES[name]
            src=np.asarray(Image.open(io.BytesIO(b)).convert("RGBA"))
            dst=np.asarray(Image.open(io.BytesIO(a)).convert("RGBA"))
            allowed=np.zeros(src.shape[:2],dtype=bool)
            assert src.shape==dst.shape==(1024,2048,4)
            for suit in range(4):
                region=np.s_[212*suit+83:212*suit+130,1520+59:1520+93]
                allowed[region]=True
                assert np.any(src[region]!=dst[region])
            assert np.array_equal(src[:,:,3],dst[:,:,3])
            assert not np.any(np.any(src!=dst,axis=2)&~allowed)
        dest=root/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(b)
    assert installer.install(new,root)==48
    assert all(sha((root/name).read_bytes())==r['sha256'] for name,r in prev.items())
    # Unknown replacement must fail before mutation, even if other atlas is exact v004.
    bad=root/sorted(changed)[0];bad.write_bytes(b"unknown")
    try:installer.install(new,root,True)
    except ValueError:pass
    else:raise AssertionError("Unknown atlas replacement accepted")
    assert bad.read_bytes()==b"unknown"
    assert all(sha((root/name).read_bytes())==r['sha256'] for name,r in prev.items() if root/name!=bad)
    bad.write_bytes(before.read(sorted(changed)[0]))
    assert installer.install(new,root,True)==48
    assert all(sha((root/name).read_bytes())==r['sha256'] for name,r in next_.items())
    assert installer.install(new,root,True)==48
print("Queen upgrade PASS: 48 exact catalogue entries, only 2 prior hashes migrated, eight central Q zones/alpha isolation, all other files/pixels exact, unknown old atlas rejected before any writes, dry-run and idempotent retry")
