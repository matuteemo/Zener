import subprocess,csv,math
W="build/release/apps/zener-spice-worker/zener-spice-worker"
def run(name,lines):
    open(name+".cir","w").write("\n".join(["Zener",".options method=gear"]+lines+[".end",""]))
    p=subprocess.run([W,"--netlist",name+".cir","--output",name+".csv"],capture_output=True,text=True)
    if p.returncode: print(name,"FAIL",p.stderr[-200:]);return None
    r=list(csv.reader(open(name+".csv")));h=[x.lower() for x in r[0]]
    return {k:[float(x[i]) for x in r[1:]] for i,k in enumerate(h)}
def op(ref,p,n,o,vp,vn,ro=100):
    return [f"R{ref}i {p} {n} 1e9",f"B{ref}i 0 {ref}_p I=5e5*1e-9*tanh(6.283185307*1e6*(V({p},{n})+0.002)/5e5)",
    f"R{ref}pp {ref}_p 0 '1e5/(6.283185307*1e6*1e-9)'",f"C{ref}pp {ref}_p 0 1e-9",
    f"B{ref}l {ref}_p 0 I=5e5*1e-6*(max(V({ref}_p)-V({vp}),0)-max(V({vn})-V({ref}_p),0))",
    f"B{ref}o {ref}_o 0 V=min(max(V({ref}_p),V({vn})),max(V({vp}),V({vn})))",f"R{ref}o {ref}_o {ref}_k {ro}",f"V{ref}s {ref}_k {o} 0"]
QN=".model QN NPN(IS=6.734e-15 BF=200 VAF=74.03 IKF=0.06678 RB=10 RC=1 BR=0.7371 CJE=4.493e-12 MJE=0.2593 CJC=3.638e-12 MJC=0.3085 TF=3.012e-10 TR=2.395e-7)"
def tail(d,k,t0): return [v for t,v in zip(d["time"],d[k]) if t>=t0]
print("op-amp: single 5V, follower Vin=4.8 load 1k ; shorted output")
d=run("rail",["VP vp 0 5","VI in 0 4.8"]+op("a","in","out","out","vp","0")+["RL out 0 1k"]+op("b","in","o2","o2","vp","0")+["RL2 o2 0 1m",".tran 20u 5m 0 20u"])
if d: print(" out",d["out"][-1]," short current A",d["vbs#branch"][-1])
for cl in("10n","100n","1u"):
  for st in("20u","0.2u"):
    d=run("cap",["VP vp 0 9","VN vn 0 -9","VI in 0 PULSE(0 1 1m 1u 1u 1 2)"]+op("a","in","out","out","vp","vn")+[f"CL out 0 {cl}",f".tran {st} 3m 0 {st}"])
    if d:
      o=d["out"];a=[v for t,v in zip(d["time"],o) if t>1e-3]; cr=sum(1 for x,y in zip(a,a[1:]) if (x-1.002)*(y-1.002)<0)
      print(" capload",cl,"step",st,"peak",round(max(a),3),"crossings",cr)
print("LC ring 1mH 10nF 100ohm-free (R=1): amplitude after 1 ms, theory exp(-R t/2L)=",math.exp(-1*1e-3/2e-3))
for f,c in(("1k",25.33e-6),("5k",1.0132e-6),("10k",.2533e-6)):
  for st in("20u","0.5u"):
    d=run("lc",["I1 0 a PWL(0 1m 1n 0)" ,"L1 a b 1m IC=0","R1 b 0 1",f"C1 a 0 {c} IC=1",f".tran {st} 1.2m 0 {st} uic"])
    if d: 
      t=tail(d,"a",1e-3-2e-4 if f!="1k" else 0); T=1/{"1k":1e3,"5k":5e3,"10k":1e4}[f]
      w=[abs(v) for tt,v in zip(d["time"],d["a"]) if 1e-3-T/2<=tt<=1e-3+T/2]; print(" LC",f,"step",st,"amp",round(max(w),3))
print("astable vs supply, without and with 7 V base-emitter breakdown")
for v in(5,9,12):
  for z in(0,1):
    n=[f"V1 v 0 PWL(0 0 1e-4 {v})",QN,".model DZ D(IS=1e-15 BV=7 IBV=1e-5 RS=5)","R1 v c1 1k","R4 v c2 1k","R2 v b1 47k","R3 v b2 47.5k","C1 c1 b2 1u","C2 c2 b1 1u","Q1 c1 b1 0 QN","Q2 c2 b2 0 QN"]
    if z:n+=["DZ1 0 b1 DZ","DZ2 0 b2 DZ"]
    d=run("ast",n+[".tran 20u 0.8 0 20u"])
    if d:
      r=[t2 for t1,t2,a,b in zip(d["time"],d["time"][1:],d["c1"],d["c1"][1:]) if a<v/2<=b and t2>.2]
      r=[x for i,x in enumerate(r) if i==0 or x-r[i-1]>5e-3]
      print(f" {v} V breakdown={z} f={(len(r)-1)/(r[-1]-r[0]):.2f} Hz  min vb={min(tail(d,'b1',.2)):.2f}" if len(r)>2 else (v,z,"no osc"))
print("LED current 5V/220ohm + 3.3V/100: shipped LED vs red/blue fits")
def isat(vf,i=.02,n=2,rs=2,vt=.025852): return i/(math.exp((vf-i*rs)/(n*vt)))
for nm,I in(("shipped",1e-20),("vf1.9",isat(1.9)),("vf3.2",isat(3.2))):
    d=run("led",[f".model L D(IS={I:.4e} N=2 RS=2)","V1 a 0 5","R1 a b 220","D1 b 0 L","V2 c 0 3.3","R2 c e 100","D2 e 0 L",".op"])
    if d: print(" ",nm,"5V/220:",round(-d["v1#branch"][0]*1e3,2),"mA  3.3V/100:",round(-d["v2#branch"][0]*1e3,2),"mA")
print("MCU 3.3V gate, 12V 60ohm load on nmos: Vth 0.8/2.1/3.0")
for vt in(.8,2.1,3.0):
    d=run("mos",[f".model M NMOS(LEVEL=1 VTO={vt} KP=0.256 RD=1 LAMBDA=0.01)","V1 a 0 12","R1 a d 60","VG g 0 3.3","M1 d g 0 0 M L=1u W=1u",".op"])
    if d: i=-d["v1#branch"][0]; print(f"  Vth {vt}: I={i*1e3:.0f} mA Vds={d['d'][0]:.2f} P={i*d['d'][0]*1e3:.0f} mW")
