"""Verify the two U-only visual finish assets against the exact composed original pair.
Usage: python tests/UpperWallFinishV002.py ORIGINAL_PAIR_ZIP REVIEW_PAIR_ZIP
Original prefix assets/ (actual archived subset) and candidate prefix caldera/assets/.
No install or runtime writes.
"""
import argparse, hashlib, json, struct, zipfile
from pathlib import Path
from importlib.util import spec_from_file_location,module_from_spec
import numpy as np
root=Path(__file__).resolve().parents[1]
contract=json.loads((root/'tools/UpperPortalSeamRuntimeAssets.json').read_text())
source=json.loads((root/'tools/LocalCasinoAssets-v0.1.0.json').read_text())
deco=json.loads((root/'tools/LocalCasinoAssets-Deco.json').read_text())
spec=spec_from_file_location('support',root/'tools/Rebuild-UpperDeckSupport.py');support=module_from_spec(spec);spec.loader.exec_module(support)
sha=lambda b:hashlib.sha256(b).hexdigest()
def verify(zold,znew):
    old_pair=[];new_pair=[]
    for path,req in contract['required_assets'].items():
        before=zold.read(path);after=znew.read('caldera/'+path)
        assert sha(before)==contract['visual_finish']['previous_composed_sha256'][path]
        historic=contract.get('west_reserve_bar',{}).get('previous_composed_west',req) if path.endswith('upper-west-caldera.glb') else contract.get('east_reserve_portal',{}).get('previous_composed_east',req)
        assert sha(after)==historic['sha256'] and len(after)==historic['bytes']==len(before)
        for rows in (source,deco):
            assert [r['sha256'] for r in rows if r['path']==path]==[req['sha256']]
        n=struct.unpack_from('<I',before,12)[0]
        assert before[:28+n]==after[:28+n]
        j=json.loads(before[20:20+n]);p=j['meshes'][0]['primitives']
        assert [(j['materials'][q['material']]['name']) for q in p[-3:]]==[
            'WH walnut Art Deco wainscot','WH warm brass architectural trim','WH warm ivory Deco wall']
        permitted=set()
        for q in (p[-3],p[-1]):
            a=j['accessors'][q['attributes']['TEXCOORD_0']];v=j['bufferViews'][a['bufferView']]
            assert a['componentType']==5126 and a['type']=='VEC2'
            start=28+n+v.get('byteOffset',0)+a.get('byteOffset',0)
            for i in range(a['count']):
                permitted.update(range(start+v.get('byteStride',8)*i,start+v.get('byteStride',8)*i+4))
        diff={i for i,(a,b) in enumerate(zip(before,after)) if a!=b}
        assert diff and diff<=permitted
        print(path, len(diff),'changed U-only bytes; all other bytes exact')
        old_pair.append(before);new_pair.append(after)
    for eps in (5e-7,support.EPS,1e-6):
        b=support.bake(old_pair,eps);a=support.bake(new_pair,eps)
        assert np.array_equal(a,b)
        print(f'Upper wing floor support {a.sum()} identical cells across 1250x800 at tol {eps}')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('original',type=Path);p.add_argument('candidate',type=Path);a=p.parse_args()
    with zipfile.ZipFile(a.original) as old,zipfile.ZipFile(a.candidate) as new:verify(old,new)
