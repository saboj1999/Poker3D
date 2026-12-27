"""Generate/verify public-derived HUD-only card atlas. World atlas stays exact."""
import argparse, hashlib, json
from pathlib import Path
from PIL import Image, ImageChops
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'assets/textures/poker3d-holdem-atlas.png'
OUT=ROOT/'assets/textures/hud-poker-card-atlas.png'
MAN=ROOT/'tools/PokerHudCardAtlas.json'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
EXPECTED='eff046b02fe61978a24b4ed9d59902afdcb7c8b886b25e488d6cdfd6b7b27236'
def verify(src,out):
    assert src.size==out.size==(2048,1024) and src.mode==out.mode=='RGBA'
    assert ImageChops.difference(src.convert('RGB'),out.convert('RGB')).getbbox() is None
    # Exact 52 source cells and used UV rectangles. Do not modify badges or padding.
    for suit in range(4):
        for rank in range(13):
            x,y=rank*152,suit*212
            assert out.getchannel('A').crop((x,y,x+152,y+212)).getextrema()==(255,255)
    assert src.crop((0,848,2048,1024)).tobytes()==out.crop((0,848,2048,1024)).tobytes()
    assert src.crop((1976,0,2048,848)).tobytes()==out.crop((1976,0,2048,848)).tobytes()
    return 52*152*212
parser=argparse.ArgumentParser();parser.add_argument('--verify',action='store_true');args=parser.parse_args()
assert sha(SRC)==EXPECTED,'World card atlas does not match authorized source.'
src=Image.open(SRC);assert src.mode=='RGBA' and src.size==(2048,1024)
if not args.verify:
    out=src.copy();alpha=out.getchannel('A')
    for suit in range(4):
        for rank in range(13):
            x,y=rank*152,suit*212;alpha.paste(255,(x,y,x+152,y+212))
    out.putalpha(alpha);out.save(OUT,optimize=True)
n=verify(src,Image.open(OUT))
record={'source':'assets/textures/poker3d-holdem-atlas.png','sourceSha256':sha(SRC),'output':'assets/textures/hud-poker-card-atlas.png','outputSha256':sha(OUT),'size':[2048,1024],'faceCells':52,'opaqueFacePixels':n,'rule':'RGB unchanged globally; alpha=255 only within the 52 152x212 face cells; all other RGBA pixels retained. World atlas stays unchanged; only HUD samples derivative.'}
if args.verify:assert json.loads(MAN.read_text())==record
else:MAN.write_text(json.dumps(record,indent=2)+'\n')
print(json.dumps(record,indent=2))
