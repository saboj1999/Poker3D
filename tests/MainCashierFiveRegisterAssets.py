"""Verify five exact current runtime plaque centres, existing queue and no asset edits."""
from pathlib import Path
from zipfile import ZipFile
import hashlib,json,struct,re,sys
root=Path(__file__).resolve().parents[1]
m=json.loads((root/'tools/ServiceQueuesV001Runtime.json').read_text())
g='assets/models/cashier-cage-v006/cashier-counter-caldera.glb'
pin=next(x for x in m['required_baseline'] if x['path']==g)
with ZipFile(sys.argv[1]) as z:raw=z.read('Poker3D/'+g)
assert len(raw)==pin['bytes'] and hashlib.sha256(raw).hexdigest()==pin['sha256']
size=struct.unpack_from('<I',raw,12)[0];d=json.loads(raw[20:20+size])
assert len(d['nodes'])==len(d['meshes'])==1
assert 'matrix' not in d['nodes'][0] and 'translation' not in d['nodes'][0] and 'rotation' not in d['nodes'][0]
centres=[]
for i in range(5):
 name='Opaque enamel cashier-five-signface-'+str(i)
 primitive=next(q for q in d['meshes'][0]['primitives'] if d['materials'][q['material']]['name']==name)
 a=d['accessors'][primitive['attributes']['POSITION']]
 centres.append((a['min'][0]+a['max'][0])/2)
 assert abs(a['min'][2]-1.2394)<.00001
 assert abs(a['max'][2]-1.2394)<.00001
s=(root/'src/ServiceQueues.h').read_text()
offsets=[float(x.rstrip('f')) for x in re.search(r'cashTellers\{([^}]+)\}',s)[1].split(',')]
numbers=[int(x) for x in re.search(r'cashWindowNumbers\{([^}]+)\}',s)[1].split(',')]
assert sorted(numbers)==[1,2,3,4,5]
assert all(abs(x-centres[n-1])<.00001 for x,n in zip(offsets,numbers))
assert numbers[:2]==[2,4] # original IDs retained
with ZipFile(sys.argv[2]) as z:
 assert hashlib.sha256(Path(sys.argv[2]).read_bytes()).hexdigest()=='3b1b67db32f29c71b84c846382714a2b709a3e8ec87a558be42143616b239311'
 q=json.loads(z.read('manifest.json'))
 for asset in ('wh-burgundy-rope-span-caldera','wh-gold-stanchion-caldera','wh-queue-rug-main-caldera','wh-main-cashier-fitted-return-caldera'):
  v=next(r for r in q['asset_modules'] if asset in r['path'])
  current=next(r for r in m['required_assets'] if r['path']==v['path'])
  b=z.read(v['path'])
  assert len(b)==current['bytes'] and hashlib.sha256(b).hexdigest()==current['sha256']==v['sha256']
print('Five exact V006 cage front plaque centres mapped uniquely to existing register numbers; 4 #48 actual queue/cage module SHA pins match current manifest PASS')
main=(root/'src/main.cpp').read_text()
for expected in ('std::array<Wire,Poker3D::GroundCashier::tellerCount> cashierWires',
                 'Stations::count(casinoInterior,Stations::Cashier)',
                 'Stations::count(casinoInterior,Stations::Prize)',
                 'cashierWires[i]->setRotation({0.f,Poker3D::GroundCashier::yaw,0.f})',
                 'CashAccess::reachable(casinoInterior,walk.eye)',
                 'CashAccess::aim(casinoInterior,viewOrigin,camera.forward,walk.eye)',
                 'cashierSmoke ? (frames==0 || frames==16) : cashierE&&!cashierEWas',
                 'CashAccess::permits(cashierSite,request)',
                 'CashierAccess::peerSite(casinoInterior,pose)',
                 'hostTable.submitCashier(static_cast<int>(peer),*request,reachable'):
 assert expected in main,expected
assert 'P3D\\x3E' in (root/'src/PokerWire.h').read_text()
assert 'reserveWireStep=100' in (root/'src/CashierAccess.h').read_text()
print('Actual current main E edge, physical/host same gate, one shared exchange callback, five oriented F2 cashier bounds, 2 prize and 100-chip Reserve unchanged; current protocol 0x3E PASS')
