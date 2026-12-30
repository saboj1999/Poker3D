#!/usr/bin/env python3
import json,hashlib,pathlib,sys
p=pathlib.Path(sys.argv[1]);raw=p.read_bytes()
assert hashlib.sha256(raw).hexdigest()=="1c7a5c56a7ee84de8469b8028e333391a70dde3196ce09b6db73481bc21a27fd"
rows=json.loads(raw); assert len(rows)==42
q=lambda x:json.dumps(x,ensure_ascii=True)
vec=lambda x:'{'+', '.join(map(q,x))+'}'
lines=['#pragma once','#include "RecoveryImpossible.h"','// HOST-ONLY. Do not embed in guest-facing frontend or expose as a review attachment.','namespace Poker3D::RecoveryImpossible {','inline Bank productionBank(){return Bank{','{']
for r in rows:
 if r['kind']!='mc':continue
 category={'wh':'Wh','history':'History','practical':'Practical'}[r['group']]; facts=['family:'+r['family'],*r['fact_keys']]
 assert len(r['choices'])==6 and 0<=r['answerIndex']<6
 lines.append('{'+q(r['stem'])+', '+vec(r['choices'])+', '+str(r['answerIndex'])+', Category::'+category+', '+vec(facts)+', '+('true' if r.get('notes_refs') else 'false')+'},')
lines+=['},','{']
for r in rows:
 if r['kind']!='typed':continue
 category={'wh':'Wh','history':'History','practical':'Practical'}[r['group']]; facts=['family:'+r['family'],*r['fact_keys']]
 match='UniqueWord' if r.get('unique_word') else 'ExactCode' if r['normalization']!='text' else 'Exact'
 lines.append('{'+q(r['stem'])+', '+vec([r['canonical'],*r.get('aliases',[])])+', Match::'+match+', '+vec(r.get('excluded',[]))+', Category::'+category+', '+vec(facts)+', '+('true' if r.get('notes_refs') else 'false')+'},')
lines+=['}};}','}']
pathlib.Path(sys.argv[2]).write_text('\n'.join(lines)+'\n')
