"""Compare actual compiled placement witness CSV with the immutable art manifest."""
import csv,json,math,pathlib,sys
m=json.loads((pathlib.Path(__file__).resolve().parents[1]/'tools/ServiceQueuesV001Runtime.json').read_text())
rows=list(csv.reader(open(sys.argv[1])));want=m['placements'];assert len(rows)==len(want)==67;maxpos=maxang=0.
for p,x,y,z,yaw in rows:
 v=tuple(map(float,(x,y,z)));i=min((i for i,a in enumerate(want) if a['module']==p),key=lambda i:math.dist(v,want[i]['world_xyz']));a=want.pop(i);d=math.dist(v,a['world_xyz']);r=abs(math.remainder(float(yaw)-a['yaw_rad'],math.tau));maxpos=max(maxpos,d);maxang=max(maxang,min(r,abs(r-math.pi)) if 'rope-span' in p else r)
assert not want and maxpos<.0001 and maxang<.0001,(maxpos,maxang)
print('67 exact source model transforms PASS: max position',maxpos,'m; max yaw (symmetric span)',maxang)
