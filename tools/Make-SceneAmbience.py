from pathlib import Path
from collections import deque
import math, random, struct, wave

ROOT=Path(__file__).resolve().parents[1]
RATE=24000

def smooth(signal, span):
    # Wrap the averaging window at both ends; no DC transient at the wrap.
    n=len(signal)
    history=deque(signal[-span:])
    rolling=sum(history)
    output=[]
    for next_sample in signal:
        rolling+=next_sample-history.popleft()
        history.append(next_sample)
        output.append(rolling/span)
    return output

def bed(name, seed, duration, exterior):
    rng=random.Random(seed)
    count=round(duration*RATE)
    white=[rng.uniform(-1,1) for _ in range(count)]
    mid=smooth(white,27 if exterior else 65)
    low=smooth(white,650 if exterior else 410)
    swells=smooth([rng.uniform(.5,1.5) for _ in range(count)],2400)
    texture=[]
    for i in range(count):
        cycle=i/count*2*math.pi
        # Slow, non-tonal air movement; no people, street recordings, or music.
        dynamic=(.82+.17*math.cos(cycle+.7)+.09*math.cos(2*cycle-1.3))*swells[i]
        if exterior:
            s=dynamic*(.47*low[i]+.19*(mid[i]-low[i])+.012*(white[i]-mid[i]))
        else:
            s=(.94+.05*math.cos(cycle))*(.85*low[i]+.095*(mid[i]-low[i])+.004*(white[i]-mid[i]))
        texture.append(s)
    # Match the join exactly using a very soft endpoint correction. The
    # bed retains its air noise; there is no full fade/dip each time it loops.
    end_correction=texture[0]-texture[-1]
    join=round(RATE*.035)
    for j in range(join):
        u=j/(join-1)
        texture[-join+j]+=end_correction*u*u*(3-2*u)
    dc=sum(texture)/len(texture)
    peak=max(abs(s-dc) for s in texture)
    amplitude=.28 if exterior else .23
    data=[round((s-dc)/peak*amplitude*32767) for s in texture]
    with wave.open(str(ROOT/'assets'/'audio'/f'ambience-{name}.wav'),'wb') as out:
        out.setparams((1,2,RATE,0,'NONE','not compressed'))
        out.writeframes(struct.pack(f'<{len(data)}h',*data))

bed('hall',111712,2.63,False)
bed('night',481168,2.47,True)
