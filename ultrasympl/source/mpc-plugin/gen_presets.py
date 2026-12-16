# Génère 100 presets usine pour ULTRASYMPL (recettes par famille + variations déterministes).
import random,json,sys
R=random.Random(86)
vol=json.load(open('vol.json')) if len(sys.argv)>1 else {}
# indices (noms d'enum du plugin)
SRC={'-':0,'lfo1':1,'lfo2':2,'env2':3,'vel':4,'wheel':5,'key':6}
DST={'o1w':1,'o2w':2,'o1p':3,'o2p':4,'m1':5,'m2':6,'cut':7,'res':8,'f2c':9,'amp':10,'drv':11}
def U(a,b):return a+(b-a)*R.random()
def L(a,b):
    import math;return math.exp(U(math.log(a),math.log(b)))
def C(l):return R.choice(l)
fams=[]
def add(name,fam,p,mx):fams.append((name,fam,p,mx))
def base(**k):
    d=dict(O1Wave=0,O1Semi=0,O1Fine=0,O1Level=70,O1Mut=0,O1MutAmt=30,O1MutRatio=2,O2Wave=30,O2Semi=0,O2Fine=0,O2Level=50,O2Mut=0,O2MutAmt=30,O2MutRatio=2,
      O3Wave=2,O3Semi=-12,O3Level=0,Noise=0,Ring=0,F1Type=1,F1Cut=2500,F1Res=20,F1Drive=10,F1Env=0,F1Key=40,F2Type=0,F2Cut=8000,F2Res=0,Route=0,Balance=50,
      AmpA=10,AmpD=400,AmpS=70,AmpR=300,ModA=10,ModD=500,ModS=30,ModR=300,L1Shape=0,L1Rate=.5,L2Shape=1,L2Rate=4,DlyTime=280,DlyFb=35,DlyMix=15,RevSize=2,RevMix=20,Bend=2)
    d.update(k);return d
# --- les 9 d'origine, identiques à la 1re version ---
add('Init','Init',base(),[])
add('Glass Pad','Pad',base(O1Wave=25,O2Wave=60,O2Fine=9,F1Type=0,F1Cut=3500,F1Res=15,AmpA=900,AmpS=85,AmpR=1800,L1Rate=.15,L2Rate=.23,DlyMix=25,RevMix=45),[('lfo1','o1w',50),('lfo2','o2w',45),('env2','cut',20)])
add('FM Bass','Bass',base(O1Wave=15,O2Level=0,O3Level=50,O3Wave=3,O1Mut=1,O1MutAmt=55,F1Type=1,F1Cut=350,F1Res=30,F1Env=3,ModD=250,ModS=0,AmpD=300,AmpS=60,AmpR=120,DlyMix=0,RevMix=5),[('env2','m1',40)])
add('Sync Lead','Lead',base(O1Wave=5,O2Wave=10,O2Level=40,O1Mut=2,O1MutAmt=50,F1Type=0,F1Cut=4500,F1Res=25,AmpA=5,AmpS=80,AmpR=250,L1Rate=5.5,DlyMix=30,RevMix=20),[('env2','m1',70),('wheel','cut',60),('lfo1','o1p',3)])
add('Pulse Wob','Bass',base(O1Wave=45,O2Wave=40,O2Fine=-7,O1Mut=3,O1MutAmt=60,F1Type=1,F1Cut=900,F1Res=50,AmpS=90,L1Rate=2,L1Shape=1),[('lfo1','cut',60),('lfo2','m1',30)])
add('Digital Choir','Pad',base(O1Wave=75,O2Wave=80,O2Fine=11,O2Semi=12,O2Level=35,F1Type=0,F1Cut=2200,F1Res=35,AmpA=500,AmpS=80,AmpR=1200,L1Rate=.3,L2Rate=.17,RevMix=50,DlyMix=20),[('lfo1','o1w',30),('lfo2','o2w',40),('lfo1','cut',20)])
add('Stack Saw','Lead',base(O1Wave=40,O2Wave=40,O2Fine=-12,O1Mut=4,O1MutAmt=80,O2Mut=4,O2MutAmt=50,F1Type=1,F1Cut=2800,F1Res=15,F1Env=1.5,ModD=600,ModS=20,AmpS=80,DlyMix=20,RevMix=25),[('vel','cut',50)])
add('Mutant Pluck','Pluck',base(O1Wave=20,O2Wave=50,O2Semi=7,O2Mut=1,O2MutAmt=40,O2MutRatio=3,F1Type=1,F1Cut=600,F1Res=30,F1Env=3.5,ModD=180,ModS=0,AmpD=280,AmpS=0,AmpR=200,DlyMix=35,DlyFb=45,RevMix=30),[('env2','m2',60)])
add('Ring Drone','Drone',base(O1Wave=60,O2Wave=20,O2Semi=5,Ring=70,O1Level=30,O2Level=30,F1Type=2,F1Cut=300,F1Res=50,AmpA=2000,AmpS=100,AmpR=3000,L1Rate=.08,L2Rate=.13,RevMix=55),[('lfo1','cut',40),('lfo2','o2w',70),('lfo1','o1p',1)])
# --- familles générées ---
def mk(fam,names,fn):
    for n in names:add(n,fam,*fn())
def bass():
    m=C([0,1,2,3,4]);return base(O1Wave=U(0,40),O2Wave=U(0,60),O2Semi=C([0,0,-12,7]),O2Fine=U(-10,10),O1Mut=m,O1MutAmt=U(25,70),O1MutRatio=C([1,2,3,.5]),
      O3Level=C([0,30,50]),O3Wave=C([0,2,3]),O3Semi=-12,F1Type=C([1,1,0]),F1Cut=L(180,900),F1Res=U(15,50),F1Env=U(1,4),ModD=U(120,400),ModS=U(0,25),AmpA=C([2,5,8]),AmpD=U(150,500),AmpS=U(50,90),AmpR=U(60,200),
      DlyMix=C([0,0,10]),RevMix=U(0,12),F1Key=U(30,70),F1Drive=U(15,45)),C([[('env2','m1',U(20,55))],[('lfo1','cut',U(15,45))],[('vel','cut',U(20,50))]])
def lead():
    return base(O1Wave=U(0,60),O2Wave=U(20,80),O2Fine=U(-14,14),O2Semi=C([0,0,12,7]),O1Mut=C([1,2,3,4]),O1MutAmt=U(25,70),O1MutRatio=C([1,2,3]),O2Mut=C([0,0,2,4]),O2MutAmt=U(20,50),
      F1Type=C([0,1,1]),F1Cut=L(1800,6500),F1Res=U(15,45),F1Env=U(0,2.5),ModD=U(200,700),ModS=U(10,50),AmpA=C([3,6,12]),AmpD=U(200,600),AmpS=U(65,95),AmpR=U(150,500),L1Rate=U(4.5,6.5),L1Shape=0,
      DlyMix=U(15,40),DlyFb=U(25,50),RevMix=U(10,30)),C([[('wheel','cut',U(30,70)),('lfo1','o1p',U(1,3))],[('env2','m1',U(30,60)),('wheel','m1',30)],[('vel','cut',U(30,60)),('lfo1','o1p',2)]])
def pad():
    return base(O1Wave=U(5,85),O2Wave=U(10,90),O2Fine=U(6,14),O2Semi=C([0,12,7,-12]),O2Level=U(35,60),O1Mut=C([0,0,4,1]),O1MutAmt=U(10,40),O1MutRatio=2,F1Type=C([0,0,1]),F1Cut=L(1400,5000),F1Res=U(8,30),F1Env=U(-0.5,1),ModA=U(300,1500),
      ModD=U(800,2500),ModS=U(30,70),AmpA=U(350,1800),AmpD=U(800,2500),AmpS=U(75,100),AmpR=U(1100,3500),L1Rate=U(.08,.4),L2Rate=U(.1,.35),DlyMix=U(15,35),DlyFb=U(30,50),RevMix=U(35,60),RevSize=U(2.5,4.5),Balance=U(30,60)),C([[('lfo1','o1w',U(20,50)),('lfo2','o2w',U(25,50))],[('lfo1','cut',U(15,35)),('lfo2','o2w',U(30,60)),('env2','o1w',20)]])
def pluck():
    return base(O1Wave=U(0,55),O2Wave=U(20,75),O2Semi=C([0,7,12,0]),O2Fine=U(-8,8),O1Mut=C([0,1,3,4]),O1MutAmt=U(15,55),O2Mut=C([0,1,2]),O2MutAmt=U(20,50),O2MutRatio=C([2,3,4]),F1Type=C([1,0,1]),F1Cut=L(350,1400),F1Res=U(12,40),F1Env=U(2,4.5),
      ModD=U(100,320),ModS=0,AmpA=2,AmpD=U(160,420),AmpS=C([0,0,10]),AmpR=U(120,360),DlyMix=U(15,40),DlyFb=U(30,50),RevMix=U(15,40)),C([[('env2','m2',U(30,70))],[('env2','o2w',U(30,60))],[('vel','cut',U(35,70))]])
def keys():
    return base(O1Wave=U(0,35),O2Wave=U(10,50),O2Semi=C([12,0,7]),O2Fine=U(-6,6),O2Level=U(25,50),O1Mut=C([0,1,0]),O1MutAmt=U(10,40),F1Type=0,F1Cut=L(1800,5000),F1Res=U(5,22),F1Env=U(0.5,2),ModD=U(200,600),ModS=U(10,40),
      AmpA=3,AmpD=U(500,1500),AmpS=U(20,60),AmpR=U(250,700),L1Rate=U(4,6),RevMix=U(18,40),DlyMix=U(0,18),F1Key=U(50,90)),C([[('vel','cut',U(30,60)),('vel','o2w',20)],[('vel','m1',40),('env2','o1w',20)]])
def strings():
    return base(O1Wave=U(35,55),O2Wave=U(35,55),O2Fine=U(-14,-6),O2Level=U(55,75),O1Mut=4,O1MutAmt=U(40,80),O2Mut=4,O2MutAmt=U(30,60),F1Type=0,F1Cut=L(2200,4500),F1Res=U(5,18),AmpA=U(250,700),AmpD=U(600,1200),AmpS=U(80,100),AmpR=U(500,1400),
      L1Rate=U(4.5,6),L2Rate=U(.1,.25),DlyMix=U(10,25),RevMix=U(30,50)),C([[('lfo2','o1w',U(10,25)),('wheel','cut',40)],[('lfo2','cut',U(10,25)),('lfo1','o1p',1)]])
def brass():
    return base(O1Wave=U(35,60),O2Wave=U(30,55),O2Fine=U(-10,10),O1Mut=C([0,1]),O1MutAmt=U(10,35),F1Type=0,F1Cut=L(500,1200),F1Res=U(8,20),F1Env=U(2,3.5),ModA=U(40,120),ModD=U(250,600),ModS=U(40,70),AmpA=U(30,90),AmpD=U(300,600),AmpS=U(70,95),AmpR=U(120,300),
      DlyMix=U(0,15),RevMix=U(15,30)),C([[('vel','cut',U(35,60))],[('wheel','cut',50),('env2','o1w',15)]])
def bell():
    return base(O1Wave=U(0,25),O2Wave=U(60,100),O2Semi=C([12,19,24,7]),O2Fine=U(-6,6),O2Level=U(40,60),O1Mut=1,O1MutAmt=U(35,70),O1MutRatio=C([2,3,4,5.5]),O2Mut=C([1,3]),O2MutAmt=U(25,55),O2MutRatio=C([3,4,5]),Ring=C([0,20,35]),F1Type=0,F1Cut=L(3500,9000),F1Res=U(5,20),
      F1Env=U(0,1.5),ModD=U(300,900),ModS=0,AmpA=1,AmpD=U(700,2200),AmpS=0,AmpR=U(500,2000),DlyMix=U(20,40),DlyFb=U(35,55),RevMix=U(30,55),RevSize=U(3,5)),C([[('env2','m1',U(30,60))],[('vel','m1',U(30,60)),('env2','o2w',25)]])
def fx():
    return base(O1Wave=U(0,100),O2Wave=U(0,100),O2Semi=C([0,5,7,-5,12,-7]),O2Fine=U(-30,30),O1Mut=C([1,2,3,4]),O1MutAmt=U(40,90),O1MutRatio=C([1,3,4,5.5,7]),O2Mut=C([1,2,3]),O2MutAmt=U(30,80),Ring=U(20,70),Noise=U(0,25),F1Type=C([0,2,3]),F1Cut=L(300,5000),F1Res=U(25,70),
      AmpA=U(300,2500),AmpD=U(600,2500),AmpS=U(70,100),AmpR=U(1500,5000),ModA=U(500,2500),L1Rate=U(.05,.5),L2Rate=U(.05,.7),L1Shape=C([0,1,4]),DlyMix=U(25,50),DlyFb=U(45,70),RevMix=U(40,70),RevSize=U(3,5.5)),C([[('lfo1','o1w',U(40,80)),('lfo2','cut',U(30,60)),('lfo1','m1',U(30,70))],[('lfo2','o2p',2),('lfo1','m2',U(40,70)),('lfo2','o1w',60)]])
def rhythm():
    return base(O1Wave=U(0,60),O2Wave=U(0,70),O2Fine=U(-8,8),O2Semi=C([0,7,12]),O1Mut=C([0,1,3]),O1MutAmt=U(20,55),F1Type=C([0,1]),F1Cut=L(500,2500),F1Res=U(25,55),F1Env=U(1,3),AmpA=2,AmpD=U(200,500),AmpS=U(60,95),AmpR=U(100,350),
      L1Shape=C([3,1,3]),L1Rate=C([1,2,3,4,6,8]),L2Shape=C([3,4,1]),L2Rate=C([.5,1,1.5,2,3,6]),DlyTime=C([140,187,250,375]),DlyMix=U(25,45),DlyFb=U(40,60),RevMix=U(10,25)),C([[('lfo1','cut',U(45,80)),('lfo2','amp',U(30,60))],[('lfo1','amp',U(40,70)),('lfo2','m1',U(30,60))],[('lfo1','cut',U(50,80)),('lfo2','o1w',U(30,60))]])
def drone():
    return base(O1Wave=U(0,100),O2Wave=U(0,100),O2Semi=C([0,5,7,12,-12]),O2Fine=U(-14,14),O3Level=C([0,30,45]),O3Wave=C([0,2,3,5]),O3Semi=C([-12,-24,-12]),O1Mut=C([0,1,4]),O1MutAmt=U(10,45),F1Type=C([0,2,0,3]),F1Cut=L(180,1800),F1Res=U(15,55),
      AmpA=U(1500,4000),AmpD=U(1000,3000),AmpS=100,AmpR=U(2500,6000),L1Rate=U(.04,.15),L2Rate=U(.05,.2),DlyMix=U(20,40),DlyFb=U(40,60),RevMix=U(45,70),RevSize=U(3.5,5.5)),C([[('lfo1','cut',U(30,60)),('lfo2','o2w',U(40,80))],[('lfo1','o1w',U(40,80)),('lfo2','cut',U(30,55)),('lfo1','o2p',1)]])
mk('Bass',['Sub Tooth','Rubber Stack','Grind Box','Low Mutant','Warm Pulse','Bite Sync','Under Glass','Rolling FM','Mono Cobra','Tar Pit','Dub Square','Reed Bass'],bass)
mk('Lead',['Razor Sync','Silk Saw','Needle FM','Solar Lead','Chrome Stack','Whistle Pulse','Hyper Glide','Cathedral Lead','Neon Bite','Glass Cry','Wire Lead','Comet'],lead)
mk('Pad',['Slow Aurora','Frozen Lake','Morph Cloud','Velvet Fog','Choir Moss','Night Window','Mist Garden','Deep Canopy','Hollow Light','Tide Pad','Opal Drift','Static Dawn'],pad)
mk('Pluck',['Wood Mutant','Kalimba FM','Glass Pluck','Tick Harp','Rubber Pluck','Pizz Stack','Sync Bell Pluck','Soft Spike','Digital Koto','Bamboo','Click Pluck','Toy Harp'][:10],pluck)
mk('Keys',['Soft Tine','Mutant EP','Digital Rhodes','Pulse Organ','Wave Clav','Nylon Keys','Dusty Keys','Morph Piano','Glass Keys','Hollow Keys'][:8],keys)
mk('Strings',['Ensemble Stack','Chamber Saw','Slow Strings','Morph Strings','Tape Strings','Wide Section'][:5],strings)
mk('Brass',['Fat Brass','Soft Horn','Sync Brass','Stab Brass','Analog Brass','Wide Horns'][:5],brass)
mk('Bell',['Crystal Bell','Mallet FM','Ice Chime','Tubular','Glass Harmonics','Music Box','Metal Bloom','Gamelan Sync'][:7],bell)
mk('FX',['Alien Weather','Data Storm','Breath Machine','Ghost Radio','Mutant Swarm','Lava Sweep','Signal Rain','Orbit Noise'][:7],fx)
mk('Rhythm',['Gate Pulse','Chop Wave','Trem Pad','Stutter FM','Pump Square','Hiccup Saw','Sidechain Pad','Bounce Lead'][:7],rhythm)
mk('Drone',['Black Hum','Ring Cathedral','Tape Drone','Fifth Monolith','Wide Subfield','Glass Engine'],drone)
assert len(fams)==100,len(fams)
fams=fams[:100]
# noms uniques
names=[f[0] for f in fams];assert len(set(names))==100,[n for n in names if names.count(n)>1]
# --- sortie C++ ---
IDX=['Volume']
out=[]
def f(v):
    t=('%.3f'%float(v)).rstrip('0').rstrip('.')
    return t if '.' in t else t+'.0'
for i,(name,fam,p,mx) in enumerate(fams):
    items=[]
    for k,v in p.items():
        items.append('{k%s,%sf}'%(k,f(v)))
    cells={}
    for (src,dst,amt) in mx:
        k=(SRC[src]-1)*11+(DST[dst]-1);cells[k]=max(-100.0,min(100.0,cells.get(k,0.0)+float(amt)))
    for k in sorted(cells):items.append('{kMxBase+%d,%sf}'%(k,f(round(cells[k],1))))
    v=vol.get(str(i))
    if v:items.append('{kVolume,%sf}'%f(round(v,1)))
    out.append('    program("%s",{%s});'%(name,','.join(items)))
open('presets.inc','w').write('\n'.join(out)+'\n')
json.dump([[n,fam] for n,fam,_,_ in fams],open('names.json','w'))
print(len(out),'presets')
