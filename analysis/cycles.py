from pathlib import Path
import pandas as pd
import numpy as np
from PIL import Image, ImageDraw, ImageFont
root = Path.cwd()
r=pd.read_csv(root/"runs.csv")
e=pd.read_csv(root/"events.csv")
keys=["prob","overlap","period","capacity","policy"]
assert len(r)==1720 and not r.duplicated(keys+["seed"]).any()
assert (r.hits+r.misses==1000000).all()
assert (r.evictions==(r.misses-r.capacity).clip(lower=0)).all()
assert (r.changes==np.where(r.period>0,999999/r.period.clip(lower=1)//1,0)).all()
assert not e.duplicated(keys+["seed","change"]).any()
assert (e.change%e.period==0).all() and (e.change<1000000).all()
assert ((e.recovery==-1)|e.recovery.between(300,e.period)).all()
assert (e.first_hits<=e.period.clip(upper=1000)).all()
agg=e.groupby(keys+["seed"]).agg(n=("change","size"),recovered=("recovery",lambda a:(a>0).sum()),first=("first_hits","sum")).reset_index()
chk=r[r.period>0].merge(agg,on=keys+["seed"],suffixes=("_r","_e"),validate="one_to_one")
assert len(chk)==len(agg)==len(r[r.period>0])
assert (chk.n==chk.changes).all() and (chk.recovered_r==chk.recovered_e).all() and (chk["first"]==chk.first_hits).all()
r["hit_pct"]=r.hits/10000
r["recovery_pct"]=100*r.recovered/r.changes.replace(0,np.nan)
r["first_pct"]=100*r.first_hits/(r.changes*r.period.clip(upper=1000)).replace(0,np.nan)
g=r.groupby(keys).agg(hit=("hit_pct","mean"),first=("first_pct","mean"),extra=("extra_misses","mean"),rec=("recovery_pct","mean"),miss=("misses","mean"),evict=("evictions","mean")).reset_index()
g["median_recovery"]=g.set_index(keys).index.map(e[e.recovery>0].groupby(keys).recovery.median())
g.to_csv(root/"summary.csv",index=False,float_format="%.5f")
paired=r.pivot(index=keys[:-1]+["seed"],columns="policy",values="hit_pct")
delta=paired.LRU-paired.FIFO
diff=delta.groupby(level=keys[:-1]).agg(["mean","min","max",lambda a:(a>0).sum()])
diff.columns=["gap","low","high","lru_wins"]
diff.to_csv(root/"paired.csv",float_format="%.5f")
assert (r[r.capacity==2000].misses==2000).all()
print("Verified",len(r),"runs and",len(e),"changes.")
print(g.query("prob==80 and overlap==0 and capacity==500").round(2).to_string(index=False))
print(diff.reset_index().query("prob==80 and overlap==0 and period==1000").round(3).to_string(index=False))
print(diff.reset_index().query("capacity==500 and period==1000").round(3).to_string(index=False))
print("min gap",delta.min(),"max gap",delta.max())
def plot(name,title,xlabels,series,lo,hi,step,ylabel):
    im=Image.new("RGB",(1400,580),"white")
    d=ImageDraw.Draw(im)
    def text(x,y,s,size=24,anchor="mm"):
        d.text((x,y),s,fill="black",font=ImageFont.truetype("C:/Windows/Fonts/arial.ttf",size),anchor=anchor)
    text(700,30,title,30)
    text(90,78,ylabel,20,"lm")
    def xy(i,val):
        return 100+i*1190/(len(xlabels)-1),440-(val-lo)*325/(hi-lo)
    for val in range(lo,hi+1,step):
        _,y=xy(0,val)
        d.line((90,y,1300,y),fill="#bbbbbb" if val else "#555555",width=2)
        text(75,y,str(val),21,"rm")
    for i,label in enumerate(xlabels):
        x,y=xy(i,lo)
        text(x,y+26,label,21)
    for j,(label,vals) in enumerate(series):
        pts=[xy(i,v) for i,v in enumerate(vals)]
        d.line(pts,fill="black",width=3)
        for x,y in pts:
            if j==0: d.ellipse((x-8,y-8,x+8,y+8),fill="white",outline="black",width=3)
            else: d.rectangle((x-6,y-6,x+6,y+6),fill="black")
        text(460+j*425,534,("○ " if j==0 else "■ ")+label,25)
    im.save(root/name)
def vals(c,p,periods,metric):
    return [g.query("prob==80 and overlap==0 and capacity==@c and policy==@p and period==@t")[metric].iloc[0] for t in periods]
periods=[0,500000,100000,10000,5000,2000,1000,500]
labels=["Cố định","500.000","100.000","10.000","5.000","2.000","1.000","500"]
plot("hit.png","Tỷ lệ hit theo số yêu cầu giữa hai lần đổi nhóm",labels,[(p,vals(500,p,periods,"hit")) for p in ("FIFO","LRU")],40,75,5,"Hit (%)")
plot("recovery.png","Tỷ lệ hoàn thành phục hồi trước lần đổi tiếp theo",labels[1:],[(p,vals(500,p,periods[1:],"rec")) for p in ("FIFO","LRU")],0,100,20,"Tỷ lệ (%)")
cs=[50,100,200,400,500,1000,2000]
plot("capacity.png","Lợi thế tỷ lệ hit của LRU theo dung lượng cache",[str(c) for c in cs],[(label,[diff.loc[80,0,t,c]["gap"] for c in cs]) for label,t in [("Cố định",0),("Đổi sau 1.000 yêu cầu",1000)]],0,12,2,"Điểm phần trăm")

assert (e.rec90.where(e.rec90>0,1000000)<=e.recovery.where(e.recovery>0,1000000)).all()
assert (e.recovery.where(e.recovery>0,1000000)<=e.rec99.where(e.rec99>0,1000000)).all()
assert (r.groupby(keys).size()==10).all()
base=r[r.period==0][["seed","prob","capacity","policy","hits"]]
check=r.merge(base,on=["seed","prob","capacity","policy"],suffixes=("","_base"),validate="many_to_one")
assert (check.hits_base-check.hits==check.extra_misses).all()
s=e.query("prob==80 and overlap==0 and capacity==500 and period==1000")
print(s.groupby("policy")[["rec90","recovery","rec99"]].agg(lambda x:round(100*(x>0).mean(),2)))
print(diff.reset_index().query("capacity==500 and period==1000").round(3).to_string(index=False))
print(diff.reset_index().query("prob==80 and overlap==0 and period==0").round(3).to_string(index=False))
plot("overlap.png","Ảnh hưởng của phần khóa chung giữa hai nhóm",["0%","25%","50%","75%"],[(p,[g.query("prob==80 and overlap==@o and capacity==500 and policy==@p and period==1000").hit.iloc[0] for o in [0,25,50,75]]) for p in ("FIFO","LRU")],40,75,5,"Hit (%)")
