from pathlib import Path
import math, random, struct, wave
D = Path.cwd()
SR = 24000
TAU=math.tau
def tone(f, a, t, decay, slide=0):
    return a * math.sin(TAU*(f*t+.5*slide*t*t)) * math.exp(-t/decay)
def nseq(seed, ratio):
    rng=random.Random(seed)
    low=0.
    while True:
        raw=rng.uniform(-1,1); low+=ratio*(raw-low)
        yield low,raw-low
def tick(seed, freqs, decay, noise, base=0.):
    seq=nseq(seed,.18)
    def fun(t):
        lo,hi=next(seq)
        return sum(tone(f,.60/(i+1),t,decay*(.85+.12*i)) for i,f in enumerate(freqs)) + noise*(.85*hi+.15*lo)*math.exp(-t/(decay*.60)) + tone(101,base,t,decay*.87,-60)
    return fun
def drag(seed, decay, amp):
    seq=nseq(seed,.29)
    def fun(t):
        lo,hi=next(seq)
        rub=.72*hi+.65*lo
        return amp*rub*math.exp(-t/decay)*(1-math.exp(-t/.018))*(.63+.37*math.sin(TAU*26*t)**2)
    return fun
def foot(seed,weight=1,short=False):
    seq=nseq(seed,.045)
    def fun(t):
        lo,hi=next(seq)
        e=math.exp(-t/(.023 if short else .036))
        return weight*(tone(95,.57,t,.041,-195)+tone(187,.22,t,.022,-90)+(.77*lo+.18*hi)*e)
    return fun
def chime(f,gain=1):
    def fun(t):
        return gain*(tone(f,.75,t,.115)+tone(f*2,.17,t,.070)+tone(f*2.72,.11,t,.046))
    return fun
def chip(seed, f=2850):
    return tick(seed,(f, f*1.39, f*.57),.024,.59,.14)
def render(name,dur,events,peak):
    total=int(dur*SR)
    y=[0.]*total
    for offset,fun,amp in events:
        start=round(offset*SR)
        for i in range(start,total):
            t=(i-start)/SR
            y[i]+=amp*fun(t)*min(1.,t/.002)
    for i in range(total):
        y[i]*=min(1., (total-1-i)/(SR*.013))
    m=max(abs(v) for v in y)
    assert m>.001
    v=[round(32767*peak*x/m) for x in y]
    with wave.open(str(D/(name+'.wav')),'wb') as w:
        w.setparams((1,2,SR,0,'NONE','not compressed'))
        w.writeframes(struct.pack('<'+'h'*total,*v))
    with wave.open(str(D/(name+'.wav')),'rb') as w:
        assert w.getnchannels()==1 and w.getsampwidth()==2 and w.getframerate()==SR
        assert w.getnframes()==total
        assert 0<max(abs(x) for x in struct.unpack('<'+'h'*total,w.readframes(total)))<32767
    print(f'{name}.wav {dur:.2f}s peak {peak:.2f}')
render('check',.18,[(0,tick(1,(370,612,1170),.034,.35,.18),1),(.050,tick(2,(388,650,1080),.025,.23,.15),.58)], .48)
render('bet',.22,[(0,chip(10,2510),.81),(.021,chip(11,2900),.48),(.072,chip(12,2240),.83),(.106,foot(13,.43),.43)], .58)
render('raise',.32,[(0,chip(20,1980),.84),(.041,chip(21,2500),.86),(.081,chip(22,2900),.84),(.125,chip(23,3270),.75),(.146,chip(24,3480),.64)], .64)
render('call',.23,[(0,drag(31,.036,.67),1),(.041,chip(32,1980),.75),(.093,chip(33,1860),.68)], .54)
render('fold',.23,[(0,drag(41,.04,1.15),1),(.08,tick(42,(1760,830),.024,1.08),.35)],.50)
render('deal',.18,[(0,drag(51,.034,1.14),1),(.057,tick(52,(2580,1760),.016,.85),.42)],.49)
render('win',.52,[(0,chime(440),1),(.083,chime(554.37),.93),(.166,chime(659.25),1.05)],.63)
render('step-1',.18,[(0,foot(61),1),(.032,foot(62,.40,True),1)],.46)
render('step-2',.17,[(0,foot(63,.94,True),1),(.026,foot(64,.45),1)],.46)
render('sit',.26,[(0,drag(71,.049,.82),.75),(.061,foot(72,.68),1),(.098,tick(73,(510,722,993),.037,.32),.32)],.50)
render('stand',.23,[(0,foot(74,.45),1),(.025,drag(75,.048,.78),1),(.105,tick(76,(450,690),.028,.51),.46)],.47)
render('land',.23,[(0,foot(81),1),(.027,foot(82,.78),1)],.57)
render('booth-open',.27,[(0,tick(91,(1160,2840),.025,.32),.46),(.043,chime(523.25),.64)],.50)
render('booth-ok',.43,[(0,chime(659.25),.86),(.075,chime(880),.73),(.145,chime(1046.5),.80)],.55)
render('booth-denied',.26,[(0,chime(392,.77),1),(.088,chime(293.66,.72),1)],.49)
