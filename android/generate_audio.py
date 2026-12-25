import math, wave, array
from pathlib import Path
out=Path(__file__).parent/'app/src/main/assets'
out.mkdir(parents=True,exist_ok=True)
def save(name,rate,samples):
    with wave.open(str(out/name),'wb') as w:
        w.setparams((1,2,rate,0,'NONE','not compressed'))
        w.writeframes(array.array('h',samples).tobytes())
chords=((130.75,196,261.5,329.5),(110,164.75,220,261.5),(87.25,130.75,174.5,220),(98,147,196,246.75))
def ambient():
    for i in range(22050*16):
        t=i/22050
        v=sum(math.sin(6.2831853*f*t)*.7+math.sin(6.2831853*f*2*t)*.12 for f in chords[int(t/4)])
        yield int(v*650*math.sin(3.14159265*(t%4)/4)**2)
save('ambient.wav',22050,ambient())
for k in range(5):
    n=55125 if k==4 else 44100 if k==0 else 7500 if k==2 else 4000
    def tone():
        for i in range(n):
            t=i/44100; u=i/n; f=(220,880,660,330,330)[k]
            a=math.sin(math.pi*u)*math.exp(-2*u)
            s=math.sin(6.2831853*f*t)+.35*math.sin(6.2831853*f*1.5*t)
            if k==4:
                s=sum(math.sin(6.2831853*f*d)*(1-math.exp(-d*35))*math.exp(-d*4)*.65 for j,f in enumerate((440,554.365,659.255,880)) if (d:=t-j*.12)>=0)
                a=1-u
            yield int(10000*a*s)
    save(f'tone{k}.wav',44100,tone())
