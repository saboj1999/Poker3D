
"""Produce approved runtime WAVs from the two exact approval artifacts, not raw footage."""
from hashlib import sha256
from pathlib import Path
import json
import math
import statistics
import struct
import wave
import sys

src=Path(sys.argv[1])
out=Path(sys.argv[2])
out.mkdir(parents=True,exist_ok=True)
source_specs={
 "roul-rim-roll-recorded-proxy.wav":"1899d03cbbbdf6b30a0fcbbacb8052e64c4730546f37835523cc6fcacf133e1f",
 "chip-clacks-recorded.wav":"28891fb300325634da5a22e45a4653bc5f285274016b2b2759219f3d48f64c45",
}
rate=24000
def frames(t):return round(t*rate)
def load(name):
 p=src/name
 assert sha256(p.read_bytes()).hexdigest()==source_specs[name]
 with wave.open(str(p),"rb") as wav:
  assert (wav.getnchannels(),wav.getframerate(),wav.getsampwidth(),wav.getcomptype())==(1,rate,2,"NONE")
  return struct.unpack("<%dh"%wav.getnframes(),wav.readframes(wav.getnframes()))
def ss(x):
 return math.sqrt(sum(s*s for s in x)/len(x))
def write(name,pcm,edit,extra={}):
 path=out/name
 assert 0<max(map(abs,pcm))<=8231
 with wave.open(str(path),"wb") as w:
  w.setparams((1,2,rate,0,"NONE","not compressed"))
  w.writeframes(struct.pack(f"<{len(pcm)}h",*pcm))
 return {"file":name,"frames": len(pcm),"ms":1000*len(pcm)/rate,"peak":max(map(abs,pcm)),
         "rms_dBFS":round(20*math.log10(ss(pcm)/32767),2),"sha256":sha256(path.read_bytes()).hexdigest(),
         "edit":edit,**extra}
roll=load("roul-rim-roll-recorded-proxy.wav")
chips=load("chip-clacks-recorded.wav")
records=[]
for speed,lo,hi,seam in (("fast",.735,1.242,.096),("slow",1.577,2.278,.105)):
 part=list(roll[frames(lo):frames(hi)])
 # Smooth DC center only; neither peak-normalize nor add cues/rises.
 center=statistics.mean(part)
 m=frames(seam)
 n=len(part)
 blend=[]
 for i in range(m):
  u=i/(m-1)
  g=.5-.5*math.cos(math.pi*u)
  blend.append(part[n-m+i]*(1-g)+part[i]*g)
 pcm=[round(v-center) for v in part[m:n-m]+blend]
 ds=[abs(pcm[i+1]-pcm[i]) for i in range(len(pcm)-1)]
 seam_step=abs(pcm[0]-pcm[-1])
 qs=statistics.quantiles(ds,n=20)
 assert seam_step<=qs[-1] and min(ss(pcm[i:i+2400]) for i in range(0,len(pcm)-2400,2400))>290
 records.append(write(f"roulette-wheel-roll-recorded-{speed}.wav",pcm,
   f"Approved proxy {lo:.3f} to {hi:.3f}s; raised-cosine circular equal-gain overlap {seam*1000:.0f}ms; DC center; no gain boost.",
   {"wrap_step_pcm":seam_step,"interior_delta_p95_pcm":round(qs[-1])}))
for i,lo,hi in ((1,.032,.201),(2,.451,.601)):
 part=list(chips[frames(lo):frames(hi)])
 # Separate the first transient and the last transient of the two recorded
 # clips. No concatenation, synthetic overlay, or repeated hit in either cue.
 if i==2:
  for j in range(96):
   part[j]=round(part[j]*(.5-.5*math.cos(math.pi*j/95)))
 part[0]=part[-1]=0
 records.append(write(f"chip-contact-recorded-{i:02d}.wav",part,
   f"Approved chip audition slice {lo:.3f} to {hi:.3f}s; one attack; second slice has a 4ms raised-cosine lead-in."))
print(json.dumps(records,indent=2))
