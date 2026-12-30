"""Convert authorized ignored V006 data to a host-local runtime provision.
Never imports/executes C++ or prints content; output MUST be outside the repo.
"""
import argparse, ast, re, pathlib, sys
S=r'"(?:[^"\\]|\\.)*"'
Q=re.compile(r'Question\{\s*('+S+r')\s*,\s*\{\s*('+S+r'(?:\s*,\s*'+S+r'){5})\s*\}\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(true|false)\s*,\s*(true|false)\s*,\s*Domain::(\w+)\s*\}\s*,?', re.S)
M=re.compile(r'\{\s*(0x[0-9a-fA-F]+|\d+)(?:ull|ULL)?\s*,\s*(0x[0-9a-fA-F]+|\d+)(?:ull|ULL)?\s*\}\s*,?')
N=re.compile(r'std::string_view\{\s*('+S+r')\s*\}\s*,?',re.S)
domains={x:i for i,x in enumerate(('General','Math','Order','Deduction','Transform','Notes','History'))}
def rows(path, pattern):
    raw=path.read_text(encoding='utf-8-sig')
    # Approved mask rows have inline C++ comments. Preserve every quoted
    # literal verbatim, remove comments only outside strings, then still
    # reject any unsupported non-comment syntax.
    raw=re.sub(S+r'|//[^\n]*|/\*.*?\*/',lambda m:m[0] if m[0].startswith('"') else ' ',raw,flags=re.S)
    hits=list(pattern.finditer(raw)); rem=pattern.sub('',raw)
    if rem.strip(): raise ValueError('unsupported provision syntax')
    return hits
def text(x):
    v=ast.literal_eval(x)
    if not isinstance(v,str): raise ValueError('invalid field')
    return v
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--bank',required=True,type=pathlib.Path);ap.add_argument('--masks',required=True,type=pathlib.Path);ap.add_argument('--notes',required=True,type=pathlib.Path);ap.add_argument('--out',required=True,type=pathlib.Path);a=ap.parse_args()
    out=a.out.resolve();repo=pathlib.Path(__file__).resolve().parents[1]
    if repo==out or repo in out.parents or out.exists(): raise ValueError('output must be new and outside the checkout')
    qs=rows(a.bank,Q);ms=rows(a.masks,M);ns=rows(a.notes,N)
    if len(qs)!=150 or len(ms)!=150 or not 1<=len(ns)<=200: raise ValueError('invalid row counts')
    lines=['P3D_RECOVERY_V006\t1']
    for q,m in zip(qs,ms):
        prompt,choices,correct,level,mercy,rare,domain=q.groups();fields=[text(prompt)]+[text(x) for x in re.findall(S,choices)]
        if len(fields)!=7 or any(not 1<=len(x)<=80 or any(not 32<=ord(c)<=126 for c in x) for x in fields): raise ValueError('invalid prompt limits')
        lines.append('\t'.join(['Q',level,correct,str(int(mercy=='true')),str(int(rare=='true')),str(domains[domain]),str(int(m[1],0)),str(int(m[2],0)),*fields]))
    for n in ns:
        note=text(n[1]);
        if not 1<=len(note)<=2048 or any(c!='\n' and not 32<=ord(c)<=126 for c in note): raise ValueError('invalid notes limits')
        lines.append('N\t'+note.encode('ascii').hex())
    content=('\n'.join(lines)+'\n').encode('ascii')
    if len(content)>512*1024: raise ValueError('size limit')
    out.parent.mkdir(parents=True,exist_ok=True)
    with out.open('xb') as f: f.write(content)
    print(f'Converted {len(qs)} question rows and {len(ns)} note pages; host-local data only. Runtime performs semantic validation.')
if __name__=='__main__':
    try: main()
    except (ValueError,KeyError,IOError,SyntaxError): print('Recovery provision rejected (no content shown)',file=sys.stderr);sys.exit(1)
