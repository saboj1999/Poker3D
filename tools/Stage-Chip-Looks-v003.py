from pathlib import Path, PurePosixPath as P
import hashlib,re,sys,zipfile
source,target=Path(sys.argv[1]),Path(sys.argv[2])
z=zipfile.ZipFile(source)
rows=[]
for n in sorted(z.namelist()):
 if not re.fullmatch(r'v003/(A-heritage|B-deco|C-reserve)/poker3d-chip-(ivory|red|blue|emerald|violet|charcoal|plum|amber|rose|porcelain)-(face|side)\.png',n):continue
 out=target/'assets/textures/chip-looks'/Path(*P(n).parts[1:])
 data=z.read(n)
 assert data[:8]==b'\x89PNG\r\n\x1a\n'
 assert int.from_bytes(data[16:20],'big')==512 and int.from_bytes(data[20:24],'big')==(512 if '-face' in n else 32)
 out.parent.mkdir(parents=True,exist_ok=True);out.write_bytes(data)
 rows.append((hashlib.sha256(data).hexdigest(),out.relative_to(target).as_posix()))
assert len(rows)==60 and len({x[0] for x in rows})==60
(target/'white-house-chips-v003.sha256').write_text(''.join(f'{sha}  {name}\n' for sha,name in rows))
print('60 original asset PNGs staged from',hashlib.sha256(source.read_bytes()).hexdigest())
