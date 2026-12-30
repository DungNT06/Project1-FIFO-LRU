from pathlib import Path
import csv
import os
from collections import defaultdict
from statistics import mean
from PIL import Image, ImageDraw, ImageFont

root = Path.cwd()
with (root / "windows.csv").open(newline="") as stream:
    runs = defaultdict(dict)
    for r in csv.DictReader(stream):
        key = (r["scenario"],int(r["seed"]),int(r["capacity"]),r["policy"])
        end = int(r["end_offset"])
        values = tuple(int(r[k]) for k in ("hits","misses","evictions"))
        assert end not in runs[key] and sum(values[:2]) == 1000
        assert 0 <= values[2] <= values[1]
        runs[key][end] = values
assert len(runs) == 24
assert all(set(v) == set(range(-499000,500001,1000)) for v in runs.values())
summary = {}
for case in ("fixed","shift"):
    for c in (100,500):
        for p in ("FIFO","LRU"):
            data = [runs[case,s,c,p] for s in (42,43,44)]
            for seed, rows in zip((42,43,44),data):
                assert all(rows[i] == runs["fixed",seed,c,p][i] for i in range(-499000,1,1000))
            summary[case,c,p] = [
                mean(sum(row[i][0] for i in range(-9000,1,1000))/100 for row in data),
                mean(row[1000][0]/10 for row in data),
                mean(sum(row[i][1] for i in range(1000,10001,1000)) for row in data),
                mean(sum(row[i][2] for i in range(1000,10001,1000)) for row in data),
                mean(sum(row[i][0] for i in range(41000,50001,1000))/100 for row in data),
            ]
with (root/"summary.csv").open("w",newline="") as stream:
    writer=csv.writer(stream)
    writer.writerow(["scenario","capacity","policy","before_pct","first_pct","miss_10k","evict_10k","late_pct"])
    for key, values in summary.items():
        writer.writerow([*key,*[f"{x:.4f}" for x in values]])
        print(*key,*[f"{x:.2f}" for x in values])

fonts=Path(os.environ.get("WINDIR","C:/Windows"))/"Fonts"
def font(size,name="arial.ttf"):
    return ImageFont.truetype(str(fonts/name),size)
for c in (100,500):
    im=Image.new("RGB",(1360,555),"white")
    d=ImageDraw.Draw(im)
    d.text((50,16),f"Tỷ lệ hit quanh mốc chuyển nhóm ưu tiên · Cache {c} ô",fill="black",font=font(30))
    scale=35 if c==100 else 80
    for j, case in enumerate(("fixed","shift")):
        left=95+665*j
        d.text((left+260,90),["Nhóm nóng cố định","Đổi nhóm ưu tiên"][j],anchor="mm",fill="black",font=font(25))
        def xy(x,y):
            return left+(x+10)*520/30,420-290*y/scale
        for y in range(0,scale+1,5 if c==100 else 10):
            xx,yy=xy(-10,y)
            d.line((xx,yy,xx+520,yy),fill="#dddddd")
            d.text((xx-10,yy),str(y),anchor="rm",fill="black",font=font(18))
        for x in (-10,-5,0,5,10,15,20):
            xx,yy=xy(x,0)
            d.text((xx,yy+16),str(x),anchor="mt",fill="black",font=font(18))
        xx,_=xy(0,0)
        d.line((xx,130,xx,420),fill="#777777",width=2)
        for p in ("FIFO","LRU"):
            pts=[xy(i/1000,mean(runs[case,s,c,p][i][0] for s in (42,43,44))/10)
                 for i in range(-10000,20001,1000)]
            d.line(pts,fill="black" if p=="LRU" else "#555555",width=3)
            for x,y in pts:
                if p=="FIFO":
                    d.ellipse((x-4,y-4,x+4,y+4),fill="white",outline="#444444",width=2)
                else:
                    d.rectangle((x-3,y-3,x+3,y+3),fill="black")
    d.text((680,469),"Điểm cuối cửa sổ (nghìn yêu cầu so với mốc chuyển)",anchor="mm",fill="black",font=font(22))
    d.text((680,513),"○ FIFO     ■ LRU     |     Trục tung: tỷ lệ hit (%)",anchor="mm",fill="black",font=font(22))
    im.save(root/f"chart_{c}.png")

lines=["shift.exe",*(root/"run.txt").read_text().splitlines()]
im=Image.new("RGB",(1250,45+len(lines)*36),"black")
d=ImageDraw.Draw(im)
for i,line in enumerate(lines):
    d.text((23,16+i*36),line,font=font(27,"consola.ttf"),fill="white")
im.save(root/"terminal.png")
print("Verified 24 configurations and 24000 windows.")
