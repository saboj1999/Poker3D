from pathlib import Path
import math, random, wave, struct

ROOT=Path(__file__).resolve().parents[1]
R=24000
def output(name, n, fn):
    file=ROOT/'assets'/'audio'/f'roulette-wheel-{name}.wav'
    data=[max(-32768,min(32767,round(fn(i)*(2**15-1)))) for i in range(n)]
    with wave.open(str(file),'wb') as dest:
        dest.setparams((1,2,R,0,'NONE','not compressed'))
        dest.writeframes(struct.pack(f'<{n}h',*data))
def impact(name, duration, seed, bands, noise):
    rng=random.Random(seed)
    tail=0.0
    def sample(i):
        nonlocal tail
        t=i/R
        tail=.46*tail+.54*rng.uniform(-1,1)
        env=min(1,t/.0018)*min(1,max(0,duration-t)/.006)
        tone=sum(gain*math.sin(2*math.pi*f*t)*math.exp(-t*k) for f,gain,k in bands)
        return env*(tone + noise*tail*math.exp(-t*62))
    output(name,round(R*duration),sample)
def roll(name, duration, seed, brightness):
    rng=random.Random(seed)
    n=round(R*duration)
    raw=[rng.uniform(-1,1) for _ in range(n)]
    # A circular filter yields a seamless texture at the loop seam; no notes.
    def texture(i):
        lo=sum(raw[(i-d)%n]*w for d,w in enumerate((.23,.19,.16,.13,.11,.08,.06,.04)))
        high=raw[i]-lo
        rough=(.86+.09*math.cos(2*math.pi*i*11/n)+.05*math.cos(2*math.pi*i*31/n))
        return rough*(.18*lo+brightness*high)
    output(name,n,texture)
impact('release',.115,77,((320,.24,38),(1013,.16,53),(1781,.085,80)),.22)
roll('roll-fast',.43,292,.13)
roll('roll-slow',.47,842,.055)
impact('contact',.078,346,((945,.21,65),(1527,.13,85),(2761,.06,110)),.14)
impact('pocket',.134,973,((241,.37,34),(561,.16,46),(1159,.08,66)),.15)
