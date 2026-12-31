import json, subprocess, sys, time, pathlib
exe=str(pathlib.Path(sys.argv[1]).resolve()); root=pathlib.Path(sys.argv[2]).resolve();root.mkdir(parents=True,exist_ok=True)
P=subprocess.Popen([exe,"--pipe-test",str(root)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
s=json.loads(P.stdout.readline()); trace=[];deadline=time.monotonic();start=deadline;frame=0
def step(mask=1,dt=0.,letters=0):
 global s,deadline,frame
 P.stdin.write(f"step {dt} {mask} {letters}\n");P.stdin.flush();s=json.loads(P.stdout.readline());assert "error" not in s
 if dt:
  frame+=1;deadline+=dt;time.sleep(max(0,deadline-time.monotonic()))
  trace.append(dict(frame=frame,mask=mask,**s))
 return s
def key(mask):step(mask);step()
step();key(65);assert s["phase"]==1 and s["remaining"]==3
prev=None;holds=[0,0];seen=set();retrybody=None;launches=0;paused=False
for _ in range(60*105):
 if s["phase"]==7:break
 assert s["phase"]!=6, s
 if s["phase"] in (1,5):
  step();body=s["activeBody"]
  if s["phase"]==5: assert body==retrybody
  elif body not in seen:seen.add(body)
  retrybody=body
  charge=1 if launches==0 else [38,42,46][launches%3]
  for i in range(charge):step(3,1/60)
  step();launches+=1;prev=None;holds=[0,0];continue
 if not paused and frame>55:
  old=(s["x"],s["s"],s["score"],s["activeBody"])
  for i in range(16):step(0,1/60)
  assert (s["x"],s["s"],s["score"],s["activeBody"])==old
  step();paused=True;prev=None;continue
 mask=1;xy=s["x"],s["s"]
 if prev:
  vx=(xy[0]-prev[0])*60;vs=(xy[1]-prev[1])*60
  if vs<-.08 and .195<xy[1]<.48:
   eta=(xy[1]-.215)/(-vs)
   px=xy[0]+vx*max(0,min(.2,eta))
   if 0<eta<.14:
    if px<.02:holds[0]=max(holds[0],7)
    if px>-.02:holds[1]=max(holds[1],7)
 prev=xy
 for i in range(2):
  if holds[i]:mask|=4<<i;holds[i]-=1
 step(mask,1/60)
assert s["phase"]==7 and s["remaining"]==0 and len(seen)==3,s
final=s.copy();assert final["capture"]==final["eject"];assert final["retry"]>=1
assert s["entry"]
step()
for c in "QAZ":step(1,letters=1<<(ord(c)-65));step()
key(65);assert not s["entry"] and "SAVED" in s["panel"]
key(17);assert s["score"]==0 and s["remaining"]==3 and s["activeBody"] not in seen
P.stdin.write("quit\n");P.stdin.flush();assert P.wait(timeout=10)==0
Q=subprocess.Popen([exe,"--pipe-test",str(root)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
q=json.loads(Q.stdout.readline())
def qcmd(mask=1):
 Q.stdin.write(f"step 0 {mask} 0\n");Q.stdin.flush();return json.loads(Q.stdout.readline())
qcmd();q=qcmd(257);assert "QAZ" in q["panel"] and str(final["score"]) in q["panel"]
Q.stdin.write("quit\n");Q.stdin.flush();assert Q.wait(timeout=10)==0
rec={"result":final,"distinct_bodies":sorted(seen),"launch_attempts":launches,"paused":paused,"frames":frame,"game_seconds":frame/60,"wall_seconds":time.monotonic()-start,"initials":"QAZ"}
(root/"actual-play.json").write_text(json.dumps(rec,indent=2));(root/"trace.json").write_text(json.dumps(trace));print(json.dumps(rec))
