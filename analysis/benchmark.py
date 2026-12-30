from pathlib import Path
import os
import pandas as pd
from PIL import Image, ImageDraw, ImageFont

root = Path.cwd() / "results"
raw = pd.read_csv(root / "results.csv")
keys = ["workload", "N", "capacity", "policy", "seed"]
counter = ["hits", "misses", "evictions", "hit_pct", "miss_pct"]
groups = raw.groupby(keys)
assert len(raw) == 840 and len(groups) == 168
assert groups["repeat"].apply(lambda r: sorted(r) == [1, 2, 3, 4, 5]).all()
assert groups[counter].nunique().eq(1).all().all()
assert (raw.hits + raw.misses == raw.N).all()
assert (raw.evictions == (raw.misses - raw.capacity).clip(lower=0)).all()
summary = groups[counter].first().join(groups.time_ms.agg(["min","median","max"])).reset_index()
baseline = pd.read_csv(root / "layer1_results.csv")
paired = baseline.merge(summary[summary.seed == 42], on=keys[:-1], validate="one_to_one")
assert len(paired) == 72 and all((paired[k+"_x"] == paired[k+"_y"]).all() for k in ["hits","misses"])
summary.to_csv(root / "summary.csv", index=False)
trace = pd.read_csv(root / "belady.csv")
assert trace.groupby(["policy","capacity"]).cumulative_misses.last().to_dict() == {
    ("FIFO",3):9, ("FIFO",4):10, ("LRU",3):10, ("LRU",4):8}
fonts = Path(os.environ.get("WINDIR", "C:/Windows")) / "Fonts"
def font(size):
    for path in [fonts / "arial.ttf", "DejaVuSans.ttf"]:
        try:
            return ImageFont.truetype(str(path),size)
        except OSError:
            pass
    raise RuntimeError("Install Arial or DejaVu Sans")
def plot(metric, label, name):
    subset = summary[(summary.N == 1000000) & (summary.seed == 42)]
    im = Image.new("RGB",(1480,415),"white")
    d = ImageDraw.Draw(im)
    upper = 100 if metric != "median" else max(10, 10 * ((int(subset[metric].max()) // 10) + 1))
    d.text((5,5), label,font=font(25),fill="#102d46")
    for j,(p,color) in enumerate([("FIFO","#176780"),("LRU","#be501f")]):
        x=1180+j*140
        d.line((x,21,x+34,21),fill=color,width=4)
        d.text((x+42,6),p,font=font(22),fill=color)
    for panel, w in enumerate(["uniform","locality","sequential"]):
        left=64+panel*490
        d.text((left+175,65),w.capitalize(),font=font(23),fill="#102d46",anchor="mm")
        for t in range(5):
            y=310-t*50
            d.line((left,y,left+365,y),fill="#dae2e6",width=2)
            d.text((left-8,y),f"{upper*t/4:g}",font=font(17),fill="#344650",anchor="rm")
        for i,c in enumerate([10,50,100,500]):
            d.text((left+12+i*113,338),str(c),font=font(19),fill="#344650",anchor="mm")
        for p,color in [("FIFO","#176780"),("LRU","#be501f")]:
            rows=subset[(subset.workload==w)&(subset.policy==p)].sort_values("capacity")
            pts=[(left+12+i*113,310-200*v/upper) for i,v in enumerate(rows[metric])]
            d.line(pts,fill=color,width=4)
            for x,y in pts:
                if p=="FIFO":
                    d.ellipse((x-8,y-8,x+8,y+8),fill="white",outline=color,width=4)
                else:
                    d.rectangle((x-3,y-3,x+3,y+3),fill=color)
    d.text((740,390),"Dung lượng cache (số khóa)",font=font(22),fill="#344650",anchor="mm")
    im.save(root / name)
for metric,label,name in [("hit_pct","Tỷ lệ hit (%)","hit.png"),("miss_pct","Tỷ lệ miss (%)","miss.png"),("median","Thời gian trung vị (ms)","time.png")]:
    plot(metric,label,name)
print("Verified 840 measurements, 72 baseline configurations and 4 Belady totals.")
