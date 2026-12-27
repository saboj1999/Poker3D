#!/usr/bin/env python3
"""Stage exact private approved roulette art, without source repository writes."""
import argparse, hashlib, json, pathlib, zipfile

def sha(data): return hashlib.sha256(data).hexdigest()
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--physical',type=pathlib.Path,required=True)
    ap.add_argument('--ui',type=pathlib.Path,required=True)
    ap.add_argument('--output',type=pathlib.Path,required=True)
    ap.add_argument('--check',action='store_true')
    a=ap.parse_args(); repo=pathlib.Path(__file__).resolve().parent.parent
    root=a.output.resolve()
    if root==repo or repo in root.parents or (root/'.git').exists(): ap.error('output must be outside Git')
    m=json.loads((repo/'tools/RouletteSelectorAssets.json').read_text()); data={}
    for key,archive in [('physical',a.physical),('ui',a.ui)]:
        if sha(archive.read_bytes())!=m['archives'][key]: ap.error('wrong archive: '+key)
        with zipfile.ZipFile(archive) as z:
            for row in m['files']:
                if row['archive']!=key: continue
                b=z.read(row['source']); dest=(root/row['path']).resolve()
                if root not in dest.parents or sha(b)!=row['sha256'] or (dest.exists() and sha(dest.read_bytes())!=row['sha256']): ap.error('unsafe/different asset: '+row['path'])
                data[dest]=b
    if not a.check:
        for dest,b in data.items():
            dest.parent.mkdir(parents=True,exist_ok=True)
            if not dest.exists(): dest.write_bytes(b)
    print(('Verified' if a.check else 'Staged')+f' {len(data)} exact PNGs; {sum(map(len,data.values())):,} bytes')
if __name__=='__main__':main()
