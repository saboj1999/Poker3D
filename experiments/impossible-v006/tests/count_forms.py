# Host-only independent combinatorial coverage audit; does not print any prompt, key, note text, or answer.
import json,itertools,collections,hashlib,sys
raw=open(sys.argv[1],'rb').read()
assert hashlib.sha256(raw).hexdigest()=='1c7a5c56a7ee84de8469b8028e333391a70dde3196ce09b6db73481bc21a27fd'
r=json.loads(raw)
facts={f:i for i,f in enumerate(sorted({f for q in r for f in ['family:'+q['family'],*q['fact_keys']]}))}
def mask(q):return sum(1<<facts[f] for f in set(['family:'+q['family'],*q['fact_keys']]))
def disjoint(qs):
 m=0
 for q in qs:
  n=mask(q)
  if m&n:return None
  m|=n
 return m
mcs={g:[q for q in r if q['kind']=='mc' and q['group']==g] for g in ('wh','practical','history')}
ty=[q for q in r if q['kind']=='typed'];pairs={k:[] for k in (0,1)}
for a,b in itertools.combinations(ty,2):
 if 'wh' not in (a['group'],b['group']):continue
 n=int(a['group']=='history')+int(b['group']=='history')
 if n>1:continue
 m=disjoint((a,b))
 if m is not None:pairs[n].append(m)
count=collections.Counter();mcforms=collections.Counter()
for h in (0,1):
 for hh in itertools.combinations(mcs['history'],h):
  for ww in itertools.combinations(mcs['wh'],6-h):
   for pp in itertools.combinations(mcs['practical'],2):
    m=disjoint(ww+pp+hh)
    if m is None:continue
    mcforms[h]+=1
    count[h]+=sum(not (m&n) for n in pairs[0])
    if h==0:count[h]+=sum(not (m&n) for n in pairs[1])
print('disjoint MC selections',dict(mcforms),'valid full forms by MC history',dict(count),'total',sum(count.values()))
assert sum(count.values())==7571662
