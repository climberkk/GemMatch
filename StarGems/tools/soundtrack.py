"""可选的音频源文件。仅依赖 Python 标准库，游戏运行不需要 Python。"""
import math, array, wave
from pathlib import Path
out = Path(__file__).resolve().parents[1] / "resources"
rate = 24000

def render(name, duration, notes):
    buffer = [0.0] * int(rate*duration)
    for t, midi, length, amp in notes:
        omega = math.tau*440*2**((midi-69)/12)/rate
        begin = int(rate*t)
        size = int(rate*length)
        for i in range(size):
            a = i/size
            env = min(1, i/(rate*.012))*(1-a)**3
            tone = math.sin(i*omega)+.22*math.sin(i*omega*2.003)+.09*math.sin(i*omega*3)
            buffer[(begin+i)%len(buffer)] += env*amp*tone
    with wave.open(str(out / (name+'.wav')), 'wb') as f:
        f.setparams((1,2,rate,0,'NONE','NONE'))
        f.writeframes(array.array('h',(int(29000*max(-1,min(1,x))) for x in buffer)).tobytes())

chords = [(50,57,62,66,69),(45,52,61,64,69),(47,54,62,66,73),(43,50,59,62,69),
          (50,57,62,66,73),(42,49,57,61,66),(43,50,59,66,69),(45,52,59,64,73)]
music = []
for i, chord in enumerate(chords):
    for j in [0,1]:
        music.append((i*4+j*.055, chord[j], 5, .145))
    for j,n in enumerate([2,3,4,3,2,4]):
        music.append((i*4+j*.5,chord[n],2.65,.14 if j%2==0 else .09))
    for j,n in enumerate([(78,81),(76,73),(78,74),(71,69),(81,85),(81,78),(76,74),(73,76)][i]):
        music.append((i*4+.75+j*1.65,n,2.9,.085))
render('lake',32,music)
for name,notes,gap,decay in [('tap',[81],.04,.15),('swap',[69,76],.07,.21),
                           ('back',[67,62],.09,.25),('clear',[78,81,85],.062,.42),
                           ('chain',[81,85,88,93],.07,.5),('land',[62],0,.13),
                           ('win',[74,78,81,86,90],.145,1.2),('lose',[71,69,66,62],.2,1)]:
    render(name,len(notes)*gap+decay,[(i*gap,n,decay,.48) for i,n in enumerate(notes)])
