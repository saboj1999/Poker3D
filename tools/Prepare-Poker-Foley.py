import aud,array,math,sys,wave
from pathlib import Path
d=Path(sys.argv[sys.argv.index('--')+1])
out=d/'audio'
out.mkdir(exist_ok=True)
rate=24000

def decode(n):
    sound=aud.Sound(str(d/(n+'.ogg'))).rechannel(aud.CHANNELS_MONO).resample(rate)
    floats=sound.data()
    print(n,'decoded shape',floats.shape)
    return array.array('h',(round(min(1,max(-1,float(v)))*32767) for v in floats.reshape(-1)))

def blocks(samples):
    width=rate//100
    return [math.sqrt(sum(s*s for s in samples[i:i+width])/width) for i in range(0,len(samples),width)]

def events(samples, threshold, min_gap=29):
    rms=blocks(samples); candidates=[]
    for j,r in enumerate(rms):
        if r>=threshold and r==max(rms[max(0,j-6):j+7]):
            if not candidates or j-candidates[-1]>min_gap:
                candidates.append(j)
            elif r>rms[candidates[-1]]:
                candidates[-1]=j
    return candidates,rms

def single(samples,peak,span,lead=.055):
    begin=max(0,int((peak/100.-lead)*rate))
    return samples[begin:begin+int(rate*span)]

def write(name,samples,peak):
    assert len(samples)>0
    peak_actual=max(abs(s) for s in samples);assert peak_actual>200,(name,peak_actual)
    samples=array.array('h',(round(s*(32767*peak/peak_actual)*
               min(1,i/(rate*.010),(len(samples)-1-i)/(rate*.055))) for i,s in enumerate(samples)))
    with wave.open(str(out/(name+'.wav')),'wb') as w:
        w.setnchannels(1);w.setsampwidth(2);w.setframerate(rate);w.writeframes(samples.tobytes())
    print(name,len(samples),max(abs(s) for s in samples))

for runtime,src,level,duration in [
    ('check','cardPlace3',.17,.18),('bet','chipLay2',.25,.24),
    ('raise','chipsCollide2',.31,.40),('call','chipsStack3',.22,.25),
    ('fold','cardSlide2',.21,.28),('deal','cardFan1',.23,.45),
    ('win','chipsHandle3',.26,.40)]:
    s=decode(src)
    rms=blocks(s); first=next(j for j,r in enumerate(rms) if r>=max(rms)*.14)
    write(runtime,single(s,first,duration,.025),level)
s=decode('tile')
e,rms=events(s,500,35)
print('Tile impacts',[(i,round(rms[i])) for i in e])
assert len(e)>=2
strong=sorted(e,key=lambda i:rms[i],reverse=True)
write('step-1',single(s,strong[min(2,len(strong)-1)],.20,.05),.15)
write('step-2',single(s,strong[min(3,len(strong)-1)] if len(strong)>3 else strong[0],.20,.05),.13)
write('land',single(s,strong[0],.23,.047),.23)
s=decode('chair')
e,rms=events(s,400,45)
print('Chair bumps',[(i,round(rms[i])) for i in e[:24]])
assert len(e)>=2
strong=sorted(e,key=lambda i:rms[i],reverse=True)
write('sit',single(s,strong[min(2,len(strong)-1)],.32,.065),.17)
write('stand',single(s,strong[min(3,len(strong)-1)] if len(strong)>3 else strong[0],.295,.06),.15)
