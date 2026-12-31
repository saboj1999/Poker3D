import subprocess,json,sys,tempfile,os
from pathlib import Path
root=Path(sys.argv[2]).absolute();root.mkdir(exist_ok=True)
p=subprocess.Popen([sys.argv[1],'--pipe-test',str(root)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
s=json.loads(p.stdout.readline())
def cmd(dt=0,mask=1,letters=0):
 global s
 p.stdin.write(f'step {dt} {mask} {letters}\n');p.stdin.flush();s=json.loads(p.stdout.readline());return s
p.stdin.write('step nan 1 0\n');p.stdin.flush();assert json.loads(p.stdout.readline())['error']
cmd();cmd(mask=65);cmd();assert s['remaining']==3
frames=[];clock=0;last_s=s['s'];holds=[0,0]
for n in range(16000):
 if s['phase'] in (1,5):
  cmd();body=s['activeBody']
  for _ in range(40):cmd(1/60,3)
  cmd();assert s['activeBody']==body
 elif s['phase']==7:break
 elif s['phase']==6:raise RuntimeError(s)
 else:
  vel=(s['s']-last_s)*60;last_s=s['s'];mask=1
  if .205<s['s']<.44 and vel<-.075:
   if s['x']<.035:holds[0]=max(holds[0],9)
   if s['x']>-.035:holds[1]=max(holds[1],9)
  for i in range(2):
   if holds[i]>0:mask|=4<<i;holds[i]-=1
  cmd(1/60,mask);clock+=1/60
 if n%8==0:frames.append(s.copy())
assert s['phase']==7 and s['remaining']==0
score=s['score'];assert s['entry']
cmd()
for c in 'LAB':cmd(letters=1<<(ord(c)-65));cmd()
cmd(mask=65);cmd();assert not s['entry'] and 'SAVED' in s['panel'];final=s.copy()
cmd(mask=17);cmd();assert s['score']==0 and s['remaining']==3
p.stdin.write('quit\n');p.stdin.flush();assert p.wait(timeout=10)==0
(root/'frames.json').write_text(json.dumps(frames));print('PASS actual external pipe game, final',score,'initials saved, immediate restart, invalid input rejected')
