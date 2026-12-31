"""Standalone developer lab: actual C++ simulation drives every pose and score."""
import tkinter as tk,subprocess,sys,json,time
from PIL import ImageTk
from render import frame
if len(sys.argv)<3:raise SystemExit("python play.py PATH_TO_SINK_BALL_LAB --pipe-profile | --pipe-test ABSOLUTE_DIR")
proc=subprocess.Popen(sys.argv[1:],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
root=tk.Tk();root.title('White House • Sink-a-Ball offline developer lab');label=tk.Label(root);label.pack();keys=set();focused=True
root.bind('<KeyPress>',lambda e:keys.add(e.keysym.lower()));root.bind('<KeyRelease>',lambda e:keys.discard(e.keysym.lower()))
def lost(e):
 global focused;focused=False;keys.clear()
def gained(e):
 global focused;focused=True;keys.clear()
root.bind('<FocusOut>',lost);root.bind('<FocusIn>',gained)
last=time.monotonic();state=json.loads(proc.stdout.readline())
def tick():
 global last,state
 now=time.monotonic();dt=min(.10,max(0,now-last));last=now
 flags=(1 if focused else 0)
 for names,b in [(("space",),2),(("shift_l","z"),4),(("shift_r","slash","/"),8),(("r",),16),(("e",),32),(("return",),64),(("escape",),128),(("h",),256),(("left",),512),(("right",),1024),(("up",),2048),(("down",),4096)]:
  if any(k in keys for k in names):flags|=b
 letters=sum(1<<(ord(k)-97) for k in keys if len(k)==1 and 'a'<=k<='z')
 proc.stdin.write(f'step {dt} {flags} {letters}\n');proc.stdin.flush();state=json.loads(proc.stdout.readline())
 img=frame(state);photo=ImageTk.PhotoImage(img);label.configure(image=photo);label.image=photo;root.after(16,tick)
def close():
 proc.stdin.write('quit\n');proc.stdin.flush();proc.wait(timeout=5);root.destroy()
root.protocol('WM_DELETE_WINDOW',close);root.after(1,tick);root.mainloop()
