"""Make original grayscale patron materials (no external assets)."""
from pathlib import Path
import struct,zlib
root=Path(__file__).resolve().parents[1]/"assets/textures"
def chunk(kind,data):
    return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data))
for i,tone in enumerate((100,151,203),1):
    raw=b"".join(b"\0"+bytes([max(0,tone-y//4)]*3)*64 for y in range(64))
    png=b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">2I5B",64,64,8,2,0,0,0))+chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b"")
    (root/f"avatar-patron-grey-{i}.png").write_bytes(png)
