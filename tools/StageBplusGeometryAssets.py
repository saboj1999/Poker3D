"""Stage only the exact approved runtime assets; never extract private source/previews."""
import argparse, hashlib, json, pathlib, zipfile, struct, posixpath

def sha(data): return hashlib.sha256(data).hexdigest()
def main():
    p=argparse.ArgumentParser()
    p.add_argument('archive_dir',type=pathlib.Path)
    p.add_argument('output',type=pathlib.Path)
    args=p.parse_args()
    m=json.loads(pathlib.Path(__file__).with_name('BplusRuntimeAssets.json').read_text())
    if args.output.exists(): raise SystemExit('Output must not exist')
    files={}
    for name,expected in m['source_archives'].items():
        path=args.archive_dir/name
        if sha(path.read_bytes())!=expected: raise SystemExit('Archive SHA mismatch: '+name)
        with zipfile.ZipFile(path) as z:
            for rel,digest in m['required_assets'].items():
                entry='caldera/'+rel
                if m.get('asset_sources',{}).get(rel,name)!=name: continue
                if entry not in z.namelist(): continue
                if z.namelist().count(entry)!=1: raise SystemExit('Duplicate asset: '+entry)
                blob=z.read(entry)
                if sha(blob)!=digest: raise SystemExit('Asset SHA mismatch: '+entry)
                if rel in files and files[rel]!=blob: raise SystemExit('Asset conflict: '+entry)
                files[rel]=blob
    if set(files)!=set(m['required_assets']): raise SystemExit('Incomplete exact manifest: '+str(set(m['required_assets'])-set(files)))
    for rel,blob in files.items():
        if not rel.endswith('.glb'): continue
        length=struct.unpack_from('<I',blob,12)[0]
        doc=json.loads(blob[20:20+length])
        for image in doc.get('images',[]):
            if 'uri' in image and not image['uri'].startswith('data:'):
                uri=posixpath.normpath(posixpath.join(posixpath.dirname(rel), image['uri']))
                if uri not in files: raise SystemExit('Missing GLB texture: '+uri)
    for rel,blob in files.items():
        dst=args.output/rel;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(blob)
    print(f'{len(files)} exact assets and all external GLB textures verified')
if __name__=='__main__':main()
