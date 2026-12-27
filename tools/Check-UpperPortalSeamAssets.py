"""Read-only check of paired physical portal wing assets and source marker."""
import argparse,hashlib,json,zipfile
from pathlib import Path
def verify(z,contract,prefix,require_exe=False):
    files=contract['required_assets'];assert len(files)==2
    for path,a in files.items():
        n=prefix+path
        if z.namelist().count(n)!=1:raise ValueError('Missing or duplicate wing: '+n)
        b=z.read(n)
        if len(b)!=a['bytes'] or hashlib.sha256(b).hexdigest()!=a['sha256']:raise ValueError('Wrong wing bytes: '+n)
    if require_exe:
        n=prefix+'Poker3D.exe'
        if z.namelist().count(n)!=1 or contract['marker'].encode('ascii') not in z.read(n):raise ValueError('Wrong executable seam marker')
def main():
    p=argparse.ArgumentParser();p.add_argument('zip',type=Path);p.add_argument('--playtest',action='store_true');a=p.parse_args()
    c=json.loads(Path(__file__).with_name('UpperPortalSeamRuntimeAssets.json').read_text())
    with zipfile.ZipFile(a.zip) as z:verify(z,c,'Poker3D/' if a.playtest else 'caldera/',a.playtest)
    print('Physical portal exact wing pair PASS')
if __name__=='__main__':main()
