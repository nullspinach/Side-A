"""Render Neon Run to a 33-second stereo WAV in the current directory."""
import numpy as np,wave
sr=44100
rng=np.random.default_rng(7)
mix=np.zeros((sr*33,2))
def put(at,v,pan=0):
 i=int(at*sr);m=min(len(v),len(mix)-i)
 if m>0:mix[i:i+m]+=v[:m,None]*np.array([1-pan,1+pan])
def keys(at,key,dur,amp,pan=0,kind=0):
 t=np.arange(int((dur+.22)*sr))/sr
 f=440*2**((key-69)/12)
 p=t*f*2*np.pi
 env=np.minimum(1,t/(.003 if kind!=2 else .08))*np.exp(-np.maximum(t-dur,0)*24)
 if kind==0:v=(np.sin(p+.5*np.sin(2*p)*np.exp(-11*t))+.32*np.sin(2*p)+.14*np.sin(3*p))*np.exp(-3*t)
 if kind==1:v=(np.sin(p)+.57*np.sin(2*p)+.27*np.sin(3*p)+.18*np.sin(4*p))*np.exp(-1.6*t)
 if kind==2:v=(np.sin(p)+np.sin(p*1.004)+.35*np.sin(p*2))*np.minimum(1,.34+4*t)
 put(at,v*amp*env,pan)
 if kind==0:
  for j in [1,2]:put(at+.375*j,v*amp*env*.29**j,-pan)
chords=[(42,[57,61,64,68]),(38,[54,57,61,64]),(45,[52,57,61,64]),(40,[56,59,62,66])]
mel=[[73,76,78,81,80,76],[73,69,76,73,71,69],[69,73,76,80,81,76],[71,74,76,78,76,68]]
for bar in range(16):
 x=bar*2;root,ch=chords[bar%4]
 for i,k in enumerate(ch):keys(x,k,1.79,.026,-.47+.28*i,2)
 for i,d in enumerate([0,.375,.75,1,1.25,1.625]):keys(x+d,root+[0,12,7,0,12,7][i],.19,.112 if bar>=2 else .075,0,1)
 for i,k in enumerate(mel[bar%4]):
  if bar not in (8,9) or i in (1,4): keys(x+[0,.25,.625,1,1.375,1.625][i],k+(12 if bar in (7,14) and i<2 else 0),.19 if i!=3 else .28,.085 if bar<4 else .112,.22*(-1)**i)
 if bar>=4:
  for i in range(8):keys(x+.125+.25*i,ch[(i*3)%4]+12,.075,.024,.58*(-1)**i)
 for j in range(4):
  y=x+j*.5;t=np.arange(int(sr*.37))/sr
  if bar!=8 and (bar>=2 or j%2==0):put(y,.44*np.sin(2*np.pi*(54*t+2.9*(1-np.exp(-43*t))))*np.exp(-13*t))
  if j%2 and bar>=1:
   v=rng.normal(size=t.size);put(y,.096*(v-.6*np.roll(v,1))*np.exp(-21*t)+.12*np.sin(2*np.pi*t*188)*np.exp(-27*t))
  for d in [.25,.375] if bar>=3 else [.25]:
   h=np.diff(rng.normal(size=t.size+1));put(y+d,h*(.027 if d==.25 else .015)*np.exp(-58*t),-.3 if j%2 else .3)
mix*=np.minimum(1,np.arange(len(mix))[::-1,None]/(sr*1.15))
with wave.open('neon.wav','wb') as f:
 f.setparams((2,2,sr,0,'NONE','NONE'));f.writeframes((np.tanh(mix*1.45)*30000).astype('<i2').tobytes())
