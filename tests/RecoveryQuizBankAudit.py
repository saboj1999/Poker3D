"""Independent printed-stem solve sheet and exact source parity audit.
Read the 150 stems in order, solve them, then compare this answer list
against authored explanations, options and source bank. Not game content.
"""
from pathlib import Path
import ast,json,operator,re
R=Path(__file__).resolve().parent.parent
rows=json.loads((R/'tests/RecoveryQuizBankAnswerKey.json').read_text())
# Separately solved from stems 001..150, not inferred from authored option index.
solved='''8|7|8|6|4|8|7|9|2|2|15|60|10|6|6|10|12|4|8|9|3|7|4|3|12|3|4|25|3|10|6|2|B|A|2|Quack|Meow|Red|Triangle|Four|Chess|Hearts|White|Cube|Clock|GO|Round|A mammal|Zero|7|
59|45|43|40|10|8|16|6|210|50|50|33|145|11|33|36|43|21|43|84|18|33|56|128|4|23|48|22|56|22|65|83|54|1|24|Turn|Knight|29|13|D|A|Blue|14|64|Queen|Rook|Hexagon|38|Dice|5|
72|81|145|41|120|29|1849|168|60|16|3|6|77|245|90|3|80|44|48|104|12|32|63|125|29|8|11|75|24|29|64|7|48|60|35|62|36|72|205|100|107|90 degrees|64|91|0 degrees|D|4|one|15|7,253'''.replace('\n','').split('|')
assert len(rows)==len(solved)==150
ops={ast.Add:operator.add,ast.Sub:operator.sub,ast.Mult:operator.mul,ast.FloorDiv:operator.floordiv,ast.Pow:operator.pow}
def eval_math(n):
 if isinstance(n,ast.Expression):return eval_math(n.body)
 if isinstance(n,ast.Constant) and type(n.value)==int:return n.value
 if isinstance(n,ast.BinOp) and type(n.op) in ops:return ops[type(n.op)](eval_math(n.left),eval_math(n.right))
 raise ValueError(ast.dump(n))
source=(R/'src/RecoveryQuizBank.inl').read_text().splitlines();assert len(source)==150
counts=[0,0,0];mercy=rare=math_checks=0;seen=set()
for i,(row,answer,line) in enumerate(zip(rows,solved,source),1):
 m=re.fullmatch(r' Question\{"((?:[^"\\]|\\.)*)",\{(.*)\},(\d+),(\d+),(true|false),(true|false)\},',line);assert m,(i,line)
 stem=json.loads('"'+m[1]+'"');opts=json.loads('['+m[2]+']');correct,level=int(m[3]),int(m[4]);flags=[m[5]=='true',m[6]=='true']
 assert (stem,opts,correct,level,flags)==(row['question'],row['choices'],row['correct'],row['level'],[row['mercy'],row['rare']]),i
 assert stem not in seen and len(opts)==len(set(opts))==6 and opts.count(answer)==1 and opts[correct]==answer,(i,stem,answer,opts);seen.add(stem);counts[level]+=1;mercy+=flags[0];rare+=flags[1]
 if 'expression' in row:
  assert str(eval_math(ast.parse(row['expression'],mode='eval')))==answer,(i,stem,row['expression'],answer);math_checks+=1
 if flags[0]:assert level==0
 if flags[1]:assert level==2 and answer=='7,253' and set(opts)=={'7,250','7,251','7,252','7,253','7,254','7,256'}
assert counts==[50,50,50] and mercy==12 and rare==1 and math_checks==108
# Semantic trap checks (not merely six distinct strings): every numeric option
# in the dice/prime/square questions is independently classified.
for row in rows:
 stem=row['question'];values=row['choices']
 if stem.startswith('Two six-sided dice:'):
  assert [x for x in values if not 2<=int(x)<=12]==['13']
 if stem=='Which one is a prime number?':
  assert [x for x in values if all(int(x)%d for d in range(2,int(int(x)**.5)+1))]==['29']
 if stem=='Choose the only perfect square.':
  assert [x for x in values if int(int(x)**.5)**2==int(x)]==['64']
 if stem.startswith('Which listed integer is divisible by 7?'):
  assert [x for x in values if int(x)%7==0]==['91']
print('150 individually solved printed stems match exact C++ source, six unique candidate answers and one true chosen answer; 108 expressions independently recomputed; 12 mercy / one rare exact triangle; semantic trap classifiers PASS')
