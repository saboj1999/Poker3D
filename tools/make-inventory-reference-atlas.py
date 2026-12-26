"""Generate plain UI primitives for the Inventory reference skin (no screenshots used)."""
import math
import struct
import zlib
from pathlib import Path

N = 64
W, H = N * 4, N * 2
# fill, border, design radius; four-times oversampling for rounded corners
P = [
    ((34, 30, 27, 250), (107, 94, 74, 255), 16),
    ((41, 37, 32, 250), (101, 87, 66, 255), 9),
    ((51, 43, 34, 255), (239, 193, 112, 255), 9),
    ((46, 42, 37, 255), (139, 119, 88, 255), 9),
    ((35, 32, 29, 255), (74, 65, 54, 255), 9),
    ((63, 56, 45, 255), None, 0),
    ((224, 115, 119, 255), None, 0),
    ((119, 169, 209, 255), None, 0),
]

def sample(x, y, fill, border, radius, edge):
    d = radius - math.hypot(max(radius-x, x-(N-radius), 0),
                            max(radius-y, y-(N-radius), 0))
    return (*fill[:3], 0) if d < 0 else (border if d < edge and border else fill)

rows = bytearray()
for y in range(H):
    rows.append(0)
    for x in range(W):
        idx = (y // N)*4 + x // N
        fill, border, radius = P[idx]
        vals = [sample(x%N+(a+.5)/4, y%N+(b+.5)/4, fill, border, radius,
                       2 if idx == 2 else 1) for a in range(4) for b in range(4)]
        alpha = sum(p[3] for p in vals)
        rows.extend([round(sum(p[c]*p[3] for p in vals)/alpha) if alpha else fill[c]
                     for c in range(3)] + [round(alpha/16)])

def chunk(tag, data):
    return struct.pack(">I", len(data))+tag+data+struct.pack(">I", zlib.crc32(tag+data))

out = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">2I5B", W,H,8,6,0,0,0))
out += chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b"")
(Path(__file__).resolve().parents[1]/"assets/textures/hud-inventory-reference.png").write_bytes(out)
