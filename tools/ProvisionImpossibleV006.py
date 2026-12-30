#!/usr/bin/env python3
"""Host-only conversion. Input is exact approved editorial JSON; output is a
bounded binary runtime file outside the repository/guest build. No questions or
answers are printed. Run on the authorized host, not in CI or packaging."""
import argparse, hashlib, json, struct, pathlib, os
PIN='1c7a5c56a7ee84de8469b8028e333391a70dde3196ce09b6db73481bc21a27fd'
def convert(raw):
    if hashlib.sha256(raw).hexdigest()!=PIN: raise ValueError('incorrect editorial bank pin')
    rows=json.loads(raw)
    if len(rows)!=42: raise ValueError('wrong bank count')
    out=bytearray(b'WHIQ6\0'+bytes.fromhex(PIN))
    mc=[r for r in rows if r['kind']=='mc']; typed=[r for r in rows if r['kind']=='typed']
    if (len(mc),len(typed))!=(24,18): raise ValueError('wrong bank count')
    out.extend(bytes((24,18)))
    def txt(s,limit):
        b=s.encode('ascii');
        if not b or len(b)>limit or any(c<32 or c>126 for c in b): raise ValueError('invalid bounded text')
        out.extend(struct.pack('<H',len(b)));out.extend(b)
    def seq(xs,limit,chars):
        if len(xs)>limit: raise ValueError('invalid bounded list')
        out.append(len(xs))
        for s in xs: txt(s,chars)
    for r in mc+typed:
        txt(r['stem'],360)
        out.extend(bytes(({'wh':1,'history':2,'practical':3}[r['group']],bool(r.get('notes_refs')))))
        seq(['family:'+r['family'],*r['fact_keys']],32,120)
        if r['kind']=='mc':
            if len(r['choices'])!=6 or not 0<=r['answerIndex']<6: raise ValueError('invalid choice count')
            out.append(r['answerIndex']);seq(r['choices'],6,120)
        else:
            out.append(2 if r.get('unique_word') else 1 if r['normalization']!='text' else 0)
            seq([r['canonical'],*r.get('aliases',[])],12,96);seq(r.get('excluded',[]),30,96)
    if len(out)>128*1024: raise ValueError('runtime exceeds limit')
    return bytes(out)
def main():
    p=argparse.ArgumentParser();p.add_argument('editorial',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args()
    target=a.output.resolve(); repo=pathlib.Path(__file__).resolve().parents[1]
    if target.is_relative_to(repo) or not a.output.is_absolute() or target.exists(): raise ValueError('output must be a fresh absolute external file')
    data=convert(a.editorial.read_bytes())
    # Exclusive create: never overwrite a previous authorized provision.
    with os.fdopen(os.open(target,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600),'wb') as f:f.write(data);f.flush();os.fsync(f.fileno())
    print('Host-only Impossible V006 runtime provisioned; do not distribute.')
if __name__=='__main__':
    try: main()
    except Exception: raise SystemExit('Impossible provision failed; verify approved bank and bounded ASCII schema.')
