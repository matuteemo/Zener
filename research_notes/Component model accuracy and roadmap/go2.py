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
print("astable vs supply, without and with 7 V base-emitter breakdown")
for v in(5,9,12):
  for z in(0,1):
    n=[f"V1 v 0 PWL(0 0 1e-4 {v})",QN,".model DZ D(IS=1e-20 BV=7 IBV=1e-5 RS=5)","R1 v c1 1k","R4 v c2 1k","R2 v b1 47k","R3 v b2 47.5k","C1 c1 b2 1u","C2 c2 b1 1u","Q1 c1 b1 0 QN","Q2 c2 b2 0 QN"]
    if z:n+=["DZ1 b1 0 DZ","DZ2 b2 0 DZ"]
    d=run("ast",n+[".tran 20u 0.8 0 20u"])
    if d:
      r=[t2 for t1,t2,a,b in zip(d["time"],d["time"][1:],d["c1"],d["c1"][1:]) if a<v/2<=b and t2>.2]
      r=[x for i,x in enumerate(r) if i==0 or x-r[i-1]>5e-3]
      print(f" {v} V breakdown={z} f={(len(r)-1)/(r[-1]-r[0]):.2f} Hz  min vb={min(tail(d,'b1',.2)):.2f}" if len(r)>2 else (v,z,"no osc"))

print("LC decay: measured Q loss per step, R=1 L=1mH, start 1V, envelope at 1 ms, theory .607")
for f in(500,1e3,2e3,3e3,5e3,10e3):
  c=1/((2*math.pi*f)**2*1e-3); out=[]
  for st in("20u","5u","1u"):
    n=round(1e-3*f); T=1/f
    d=run("lc",["L1 a b 1m IC=0","R1 b 0 1",f"C1 a 0 {c} IC=1",f".tran {st} {n*T+T} 0 {st} uic"])
    out.append(round(max(v for t,v in zip(d["time"],d["a"]) if abs(t-max(n,1)*T)<T/3),3))
  print(" ",f,"Hz at t=",max(n,1)/f*1e3,"ms theory",round(math.exp(-500*max(n,1)/f),3),"20u/5u/1u:",out)
print("coil 100mH/100ohm at 12V switched off by nmos: drain peak")
for bv in(0,1):
  l=["V1 v 0 12","L1 v x 100m","R1 x d 100","VG g 0 PULSE(5 0 10m 1u 1u 1 2)","M1 d g 0 0 M L=1u W=1u",".model M NMOS(LEVEL=1 VTO=2.1 KP=0.256 RD=1 LAMBDA=0.01 IS=1e-14 CGSO=2e-5 CGDO=5e-6)"]
  if bv:l+=["DB 0 d DZ",".model DZ D(IS=1e-14 BV=60 IBV=1e-5)"]
  d=run("coil",l+[".tran 20u 15m 0 20u"])
  if d: print("  breakdown",bv,"peak",round(max(d["d"]),1),"V")
