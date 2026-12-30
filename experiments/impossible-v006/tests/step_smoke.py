"""Synthetic interactive pipe applied to actual Authority + Controller + public notes."""
import subprocess,sys,re
p=subprocess.Popen([sys.argv[1]],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
def state():
 lines=[]
 for line in iter(p.stdout.readline,''):
  lines.append(line)
  if line.strip()=='STATE END':return ''.join(lines)
 raise AssertionError('process ended before state')
def cmd(s):
 p.stdin.write(s+'\n');p.stdin.flush();return state()
v=state();assert 'BUTTON BEGIN [enabled]' in v and 'NOTES available' in v
v=cmd('wealth 1000');assert 'BUTTON BEGIN [disabled]' in v and 'NOTES available' in v
v=cmd('notes');assert 'NOTE PAGE 1/' in v;v=cmd('next');assert 'NOTE PAGE 2/' in v
v=cmd('return');assert 'NOTE PAGE' not in v
cmd('wealth 100');v=cmd('begin');assert 'CLOCK 4:00' in v and 'NOTES closed' in v
v=cmd('notes');assert 'NOTE PAGE' not in v and 'NOTES closed' in v
for i in range(8):
 m=re.search(r'^OPTION (\d+) correct$',v,re.M);assert m
 cmd('choose '+m[1]);v=cmd('submit')
for i in range(2):
 assert 'Synthetic practice:' in v
 if i==0:
  v=cmd('type    ');assert 'BUTTON SUBMIT [disabled]' in v
  v=cmd('submit');assert 'Synthetic practice:' in v
 answer='sampleword' if 'SAMPLEWORD' in v else 'Q-42'
 cmd('type '+answer);v=cmd('submit')
assert 'CREDITS 1' in v and 'CHIPS 5100 CASH 100' in v
v=cmd('return');assert '5,000 CHIPS CREDITED' in v
v=cmd('return');assert 'BUTTON BEGIN [disabled]' in v and 'NOTES available' in v
v=cmd('notes');assert 'NOTE PAGE 1/' in v
p.stdin.write('quit\n');p.stdin.flush();assert p.wait(timeout=10)==0
print('PASS synthetic manual-choice/typed interactive host and Controller, high-balance actual note page navigation, closed book active, blank disabled, exact award once, skip and return')
