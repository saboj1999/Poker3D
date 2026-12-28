"""Independent audit of printed stems, exact C++ source and option semantics."""
import ast, json, operator, re
from pathlib import Path
from itertools import permutations
from collections import Counter
R=Path(__file__).resolve().parent.parent
rows=json.loads((R/'tests/RecoveryQuizBankAnswerKey.json').read_text())
# Independently read the manual stems (zero-based indices) and solve without using the key.
manual={
3:'B',4:'A',5:'2',6:'Quack',7:'Meow',8:'Red',9:'Chess',10:'Hearts',11:'White',12:'Cube',13:'Clock',14:'GO',15:'Round',16:'A mammal',17:'Zero',18:'7',
39:'Wait outside',40:'Green',41:'Red key',42:'Nobody',43:'Bar',44:'Off',45:'CASHIER',46:'Cup',47:'No',48:'Handle gently',49:'Inside',
53:'Turn',54:'Knight',55:'D',56:'A',57:'Blue',58:'Queen',59:'Rook',60:'Dice',
87:'22',88:'Stake returned',89:'Split pot',90:'Do not admit',91:'Cannot tell',92:'Cashier',93:'No',94:'Reject',95:'C',96:'Card back',97:'Amy',98:'No',99:'Valid',
104:'D',105:'4',106:'one',107:'7,253',138:'One statement true',139:'X is not red',140:'Some chairs reserved',141:'All locked',142:'No',143:'No',144:'Red',145:'A only',146:'X is closed',147:'Admit',148:'Keep hidden',149:'Result'}
ops={ast.Add:operator.add,ast.Sub:operator.sub,ast.Mult:operator.mul,ast.FloorDiv:operator.floordiv,ast.Pow:operator.pow}
def evaluate(node):
 if isinstance(node,ast.Expression): return evaluate(node.body)
 if isinstance(node,ast.Constant) and type(node.value)==int:return node.value
 if isinstance(node,ast.BinOp) and type(node.op) in ops:return ops[type(node.op)](evaluate(node.left),evaluate(node.right))
 raise ValueError(ast.dump(node))
def order_ok(p,conditions):
 for op,a,b in conditions:
  if op=='before': ok=p.index(a)<p.index(b)
  elif op=='adj': ok=p.index(a)+1==p.index(b)
  elif op=='at': ok=p[b-1]==a
  elif op=='notat': ok=p[b-1]!=a
  else:raise ValueError(op)
  if not ok:return False
 return True
def transform(s,steps):
 for op,k in steps:
  if op=='reverse':s=''.join(reversed(s))
  elif op=='left':s=s[k:]+s[:k]
  elif op=='right':s=s[-k:]+s[:-k]
  elif op=='swap':
   a=list(s);i,j=k;a[i],a[j]=a[j],a[i];s=''.join(a)
  elif op=='drop':s=s[:k]+s[k+1:]
  elif op=='append':s+=k
  else:raise ValueError(op)
 return s
def word_ok(s,rules):
 for op,a,b in rules:
  if op=='count':ok=s.count(a)==b
  elif op=='start':ok=s.startswith(a)
  elif op=='end':ok=s.endswith(a)
  elif op=='len':ok=len(s)==b
  elif op=='has':ok=a in s
  elif op=='not':ok=a not in s
  elif op=='at':ok=len(s)>b and s[b]==a
  else:raise ValueError(op)
  if not ok:return False
 return True
source=(R/'src/RecoveryQuizBank.inl').read_text().splitlines()
assert len(rows)==len(source)==150
seen=set(); tiers=Counter(); kinds=Counter(); mercy=rare=0
for i,(row,line) in enumerate(zip(rows,source)):
 m=re.fullmatch(r' Question\{"((?:[^"\\]|\\.)*)",\{(.*)\},(\d+),(\d+),(true|false),(true|false)\},',line);assert m,(i,line)
 stem=json.loads('"'+m[1]+'"');opts=json.loads('['+m[2]+']');correct,level=int(m[3]),int(m[4]); flags=[m[5]=='true',m[6]=='true']
 assert (stem,opts,correct,level,flags)==(row['question'],row['choices'],row['correct'],row['level'],[row['mercy'],row['rare']]),i
 assert stem not in seen and len(opts)==len(set(opts))==6
 seen.add(stem);tiers[level]+=1;mercy+=flags[0];rare+=flags[1]
 if 'expression' in row: ans=str(evaluate(ast.parse(row['expression'],mode='eval')));kinds['math']+=1
 elif 'solver' in row:
  s=row['solver'];kind=s['kind'];kinds[kind]+=1
  if kind=='order':
   valid=[' '.join(p) for p in permutations(s['items']) if order_ok(p,s['conditions'])]
   assert len(valid)==1,(i,valid);ans=valid[0]
  elif kind=='transform':ans=transform(s['base'],s['ops'])
  elif kind=='word':
   valid=[x for x in opts if word_ok(x,s['rules'])];assert len(valid)==1,(i,valid);ans=valid[0]
  else:raise ValueError(kind)
 else:ans=manual[i];kinds['manual']+=1
 assert opts.count(ans)==1 and opts[correct]==ans,(i,stem,ans,opts)
 if flags[0]:assert level==0
 if flags[1]:assert level==2 and ans=='7,253' and set(opts)=={'7,250','7,251','7,252','7,253','7,254','7,256'}
assert tiers=={0:50,1:50,2:50} and mercy==29 and rare==1 and kinds=={'math':10,'order':30,'transform':24,'word':22,'manual':64},kinds
print('150 independently solved exact stems; 10 math, 30 uniquely constrained orders, 24 transforms, 22 unique word predicates, 64 manually solved premises/facts; 29 mercy eligible, one rare pinned triangle; source parity PASS')
