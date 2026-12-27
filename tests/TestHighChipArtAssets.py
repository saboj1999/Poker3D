"""Verify the exact 24-file approved chip overlay without extracting assets."""
import hashlib, json, pathlib, re, sys, zipfile
repo = pathlib.Path(__file__).resolve().parents[1]
manifest = (repo / 'tools/ChipLooksV003HighRuntimeAssets.json').read_bytes()
digest = lambda x: hashlib.sha256(x).hexdigest()
assert digest(manifest) == 'c3332e3d4422907181986d3d510093493cb3068898d1ae6a45ca5c27b8b18a03'
rows = json.loads(manifest)
assert len(rows) == len({x['path'] for x in rows}) == 24
base = json.loads((repo/'tools/LocalCasinoAssets-v0.1.0.json').read_bytes())
lower = [x for x in base if x['path'].startswith('assets/textures/chip-looks/')]
assert len(lower) == 36 and not ({x['path'] for x in lower} & {x['path'] for x in rows})
source, overlay = map(pathlib.Path, sys.argv[1:3])
assert digest(source.read_bytes()) == '200eece84e2be4156a742fa0b6057bdc8ea44a7c83098168c0ecd4aeb4cfaf8d'
assert digest(overlay.read_bytes()) == 'fce39db3efb609d77124aaa58b6bc23cb62ca4beae823ede021911194ae398e1'
with zipfile.ZipFile(source) as original, zipfile.ZipFile(overlay) as delta:
    assert delta.testzip() is None
    assert delta.read('ChipLooksV003HighRuntimeAssets.json') == manifest
    png = [x for x in delta.namelist() if x.endswith('.png')]
    assert len(png) == len(set(png)) == 24 and set(png)=={x['path'] for x in rows}
    for row in rows:
        p = row['path']
        assert re.fullmatch(r'assets/textures/chip-looks/(A-heritage|B-deco|C-reserve)/poker3d-chip-(plum|amber|rose|porcelain)-(face|side)\.png',p)
        data = delta.read(p)
        assert data == original.read(p.replace('assets/textures/chip-looks/','v003/'))
        assert len(data)==row['bytes'] and digest(data)==row['sha256']
    for row in lower:
        data=original.read(row['path'].replace('assets/textures/chip-looks/','v003/'))
        assert digest(data)==row['sha256']
print('60 approved asset bytes verified: 36 existing source SHA, 24 delta SHA + size + exact source, no duplicate/overlap PASS')
