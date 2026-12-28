"""All 12 approved prose chapters plus cover are retained in runtime study pages."""
from pathlib import Path
import json,re,unicodedata,hashlib
R=Path(__file__).resolve().parent.parent
source=(R/'docs/RecoveryStudyNotesVolI.md').read_bytes()
assert hashlib.sha256(source).hexdigest()=='2cce7058c9e13ce0ddfd7cb240acca92521c10197a44a48f219f2c6a56e8c9fd'
s=source.decode().translate(str.maketrans({'—':'-','–':'-','’':"'",'‘':"'",'“':'"','”':'"','×':'x','−':'-','÷':'/','°':' degrees','…':'...'}))
s=unicodedata.normalize('NFKD',s).encode('ascii','ignore').decode()
exact=[]
for part in re.split(r'\n---\n',s):
 lines=part.strip().splitlines();head=lines[0].lstrip('# ').strip();body=' '.join(l.strip()for l in lines[1:] if l.strip());words=body.split()
 for i in range(0,len(words),43):exact.append(head+('  (continued)'if i else '')+'\n\n'+' '.join(words[i:i+43]))
actual=[]
for line in (R/'src/RecoveryStudyNotes.inl').read_text().splitlines():
 m=re.fullmatch(r' std::string_view\{(.*)\},',line);assert m;actual.append(json.loads(m[1]))
assert len(actual)==48 and actual==exact
print('All exact 12 chapters + cover, 48 source-rendered reading leaves; all prose retained with ASCII typography only PASS')
