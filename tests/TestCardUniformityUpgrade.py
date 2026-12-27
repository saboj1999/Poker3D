"""Exact v004 / private v005 -> v006 court upgrade, and 624-tile pixel isolation."""
import hashlib,importlib.util,io,json,pathlib,sys,tempfile,zipfile
from PIL import Image
import numpy as np
p=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("installer",p/"tools/Install-CardDecksV004.py")
installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
old,queen,new=map(pathlib.Path,sys.argv[1:])
def sha(b):return hashlib.sha256(b).hexdigest()
def records(z):return {r['path']:r for r in json.loads(z.read("CardDecksV004RuntimeAssets.json"))}
def read(z,n,r):
    b=z.read(n);assert sha(b)==r['sha256'] and len(b)==r['bytes'];return b
def rejects(fn):
    try:fn()
    except (ValueError,zipfile.BadZipFile):return
    raise AssertionError('Unexpected acceptance')
with zipfile.ZipFile(old) as before,zipfile.ZipFile(queen) as v5,zipfile.ZipFile(new) as after,tempfile.TemporaryDirectory() as tmp:
    prev,mid,next_=map(records,(before,v5,after));assert list(prev)==list(mid)==list(next_) and len(prev)==48
    changed={name for name in prev if prev[name]!=next_[name]}
    assert changed==set(installer.PRIOR_COURT_ATLASES)
    faces=corrected=additional=0;spades=set()
    for name in prev:
        b,q,a=[read(z,name,rec[name]) for z,rec in [(before,prev),(v5,mid),(after,next_)]]
        if name not in changed:assert a==b==q
        else:assert [sha(b),sha(q)]==installer.PRIOR_COURT_ATLASES[name]
        if not name.endswith('holdem-atlas.png'):continue
        src,earlier,dst=[np.asarray(Image.open(io.BytesIO(x)).convert("RGBA")) for x in (b,q,a)]
        assert src.shape==dst.shape==(1024,2048,4) and np.array_equal(src[:,:,3],dst[:,:,3])
        allowed=np.zeros(src.shape[:2],dtype=bool)
        for suit in range(4):
            for rank in range(13):
                y,x=212*suit,152*rank;tile=np.s_[y:y+212,x:x+152]
                faces+=1;dif=np.any(src[tile]!=dst[tile]);more=np.any(earlier[tile]!=dst[tile])
                assert dif==(name in changed and rank in (9,10,11))
                assert more==(name in changed and rank in (9,11))
                if dif:
                    corrected+=1;region=np.s_[y+83:y+130,x+59:x+93];allowed[region]=True
                    assert np.any(src[region]!=dst[region])
                additional+=int(more)
                if suit==3 and rank==12:spades.add(sha(dst[tile].tobytes()))
        assert not np.any(np.any(src!=dst,axis=2)&~allowed)
    assert (faces,corrected,additional,len(spades))==(624,24,16,12)
    # Full fresh install and v004/v005 backfills, including mixed exact known prior pair.
    base=pathlib.Path(tmp)
    for k,initial in enumerate([None,before,v5,'mixed']):
        root=base/str(k);(root/'assets/textures').mkdir(parents=True)
        for name in prev:
            if initial is None:continue
            z=(before if name==sorted(changed)[0] else v5) if initial=='mixed' else initial
            dest=root/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(z.read(name))
        assert installer.install(new,root)==48
        if initial is None:assert not any((root/name).exists() for name in prev)
        else:assert all((root/name).read_bytes()==((before if name==sorted(changed)[0] else v5) if initial=='mixed' else initial).read(name) for name in prev)
        assert installer.install(new,root,True)==48
        assert all(sha((root/name).read_bytes())==r['sha256'] for name,r in next_.items())
        assert installer.install(new,root,True)==48
    # Unknown earlier texture rejected before otherwise valid prior file is changed.
    root=base/'bad';(root/'assets/textures').mkdir(parents=True)
    for name in prev:
        d=root/name;d.parent.mkdir(parents=True,exist_ok=True);d.write_bytes(before.read(name))
    bad=root/sorted(changed)[0];bad.write_bytes(b"unknown")
    rejects(lambda:installer.install(new,root,True))
    assert bad.read_bytes()==b"unknown"
    assert all(sha((root/name).read_bytes())==r['sha256'] for name,r in prev.items() if root/name!=bad)
    bad.write_bytes(before.read(sorted(changed)[0]))
    # Missing, duplicate, wrong manifest and tampered content, and wrong earlier archives.
    for kind in ('missing','duplicate','manifest','tamper'):
        file=base/(kind+'.zip')
        with zipfile.ZipFile(file,'w') as z:
            for n in after.namelist():
                if kind=='missing' and n==sorted(changed)[0]:continue
                data=after.read(n)
                if kind=='manifest' and n=='CardDecksV004RuntimeAssets.json':data=b'[]'
                if kind=='tamper' and n==sorted(changed)[0]:data=b'wrong'
                z.writestr(n,data)
            if kind=='duplicate':z.writestr(sorted(changed)[0].upper(),after.read(sorted(changed)[0]))
        rejects(lambda:installer.install(file,root,True))
        assert all(sha((root/name).read_bytes())==r['sha256'] for name,r in prev.items())
    rejects(lambda:installer.install(old,root,True));rejects(lambda:installer.install(queen,root,True))
print('Card uniformity upgrade PASS: 624 face tiles, 24 court regions (16 new), 12 unique spades, 48 exact assets; fresh/v004/v005/mixed known migration, dry-run/repeat, fail closed unknown or malformed archive, untouched alpha/marks/other cards.')
