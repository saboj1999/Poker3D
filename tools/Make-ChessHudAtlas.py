"""Original tiny chess silhouettes; standard-library-only deterministic atlas generator."""
from pathlib import Path
import math
import struct
import zlib

OUT = Path(__file__).resolve().parents[1] / "assets/textures/hud-chess-pieces.png"
CELL = 64
# Polygon/ellipse coordinates are authored on a 32-unit grid.
BASE = [(7,25),(25,25),(27,29),(5,29)]
STEM = [(12,13),(20,13),(20,17),(23,25),(9,25),(12,17)]
SHAPES = [
    # Pawn: round head, narrow stem.
    ([BASE, STEM], [(16,9,5.5,5.5)], []),
    # Knight: horse's ears, angular muzzle, swept neck, eye.
    ([BASE, [(9,25),(13,19),(8,20),(4,16),(10,10),(12,4),(16,7),
              (20,4),(24,9),(25,15),(22,20),(23,25)]], [], [(11,12,1.3,1.3)]),
    # Bishop: pointed mitre with traditional diagonal slit.
    ([BASE, STEM, [(16,3),(22,9),(22,13),(19,16),(13,16),(10,13),(10,9)]],
     [], [(18.8,8.4,1.2,1.6),(17.5,10.1,1.2,1.6),(16.2,11.8,1.2,1.6)]),
    # Rook: three battlements.
    ([BASE, [(11,14),(21,14),(21,21),(24,25),(8,25),(11,21)],
      [(7,5),(11,5),(11,9),(14,9),(14,5),(18,5),(18,9),(21,9),(21,5),
       (25,5),(25,12),(22,15),(10,15),(7,12)]], [], []),
    # Queen: five crown points (three tall, two lower).
    ([BASE, [(11,17),(21,17),(21,21),(24,25),(8,25),(11,21)],
      [(5,8),(11,14),(10,5),(15,13),(16,3),(17,13),(22,5),(21,14),(27,8),(23,19),(9,19)]],
     [(5,7,1.5,1.5),(10,5,1.5,1.5),(16,3,1.5,1.5),(22,5,1.5,1.5),(27,7,1.5,1.5)], []),
    # King: cross and rounded crown.
    ([BASE, [(11,16),(21,16),(21,21),(24,25),(8,25),(11,21)],
      [(14,3),(18,3),(18,6),(22,6),(22,9),(18,9),(18,13),(14,13),(14,9),(10,9),(10,6),(14,6)]],
     [(11.5,14,5,5),(20.5,14,5,5)], []),
]
def polygon(x,y,pts):
    inside=False
    for (ax,ay),(bx,by) in zip(pts,pts[1:]+pts[:1]):
        if (ay>y)!=(by>y) and x<(bx-ax)*(y-ay)/(by-ay)+ax:
            inside=not inside
    return inside
def ellipse(x,y,e):
    cx,cy,rx,ry=e
    return ((x-cx)/rx)**2+((y-cy)/ry)**2<=1
def silhouette(shape,x,y):
    polys,ellipses,_=shape
    return any(polygon(x,y,p) for p in polys) or any(ellipse(x,y,e) for e in ellipses)
def coverage(shape,x,y):
    if silhouette(shape,x,y):
        return 1 if any(ellipse(x,y,e) for e in shape[2]) else 2
    # Contrasting contour is retained on either square color.
    return 1 if any(silhouette(shape,x+math.cos(i*math.pi/4)*1.15,
                               y+math.sin(i*math.pi/4)*1.15) for i in range(8)) else 0
def icon(shape, dark):
    fill,stroke=((34,37,42),(245,228,191)) if dark else ((255,242,213),(39,35,42))
    pixels=[]
    # Supersample each output pixel. RGB is kept defined at transparent edges.
    for y in range(CELL):
        for x in range(CELL):
            c=[coverage(shape,(x+dx)/2,(y+dy)/2) for dy in (.25,.75) for dx in (.25,.75)]
            a,b=c.count(1),c.count(2)
            rgb=tuple(round((stroke[i]*a+fill[i]*b)/(a+b)) for i in range(3)) if a+b else stroke
            pixels.append(bytes((*rgb,round((a+b)*255/4))))
    return pixels
def chunk(name,data):
    return struct.pack(">I",len(data))+name+data+struct.pack(">I",zlib.crc32(name+data))
def main():
    icons=[[icon(shape,dark) for shape in SHAPES] for dark in (False,True)]
    raw=b"".join(b"\0"+b"".join(b"".join(i[y*CELL:(y+1)*CELL]) for i in row)
                 for row in icons for y in range(CELL))
    OUT.write_bytes(b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">2I5B",CELL*6,CELL*2,8,6,0,0,0))
                    +chunk(b"IDAT",zlib.compress(raw,9))+chunk(b"IEND",b""))
    print(OUT)
if __name__=="__main__":
    main()
