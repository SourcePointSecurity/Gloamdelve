"""Turn the completed Unreal loot regression into a local class comparison.

    python -B Tools/vigil_pacing.py Saved/VigilTests10.log
"""
import argparse
from collections import defaultdict
import json
from pathlib import Path
import re
from statistics import mean

ROOT=Path(__file__).resolve().parents[1]


def parse(log):
    body=log.read_text(encoding="utf8",errors="replace")
    if not re.search(r'Test Completed\. Result=\{Success\} Name=\{HundredFloors\}',body):
        raise ValueError("Missing successful HundredFloors test")
    pattern=r'LogAutomationController: (.+?), floors (\d+) to (\d+): ([\d.]+) finds a floor, (\d+)% of them worn \(([\d.]+) a floor, at most (\d+) floors without\), worn things ([\d.]+) floors old, a foe falls in ([\d.]+) s, he stands ([\d.]+) blows, finds: Plain ([\d.]+)% Etched ([\d.]+)% Gilded ([\d.]+)% Storied ([\d.]+)% Matched ([\d.]+)% Moonlit ([\d.]+)% Abyssal ([\d.]+)%'
    groups=defaultdict(list)
    for row in re.findall(pattern,body):
        values=list(map(float,row[1:]))
        assert abs(sum(values[-7:])-100)<.4 and values[5]<=4
        groups[row[0].removeprefix("The ")].append(values)
    assert len(groups)==60
    assert all([r[0] for r in rows]==list(range(1,101,10)) for rows in groups.values())
    db=json.loads((ROOT/"Docs/FIELD_GUIDE.html").read_text(encoding="utf8").split('<script id="tables" type="application/json">')[1].split("</script>")[0])
    gear={g["id"]:g["name"] for g in db["gear"]}
    by_name={h["name"].removeprefix("The "):h for h in db["heroes"]}
    assert set(groups)==set(by_name)
    reports=[]
    for name,rows in sorted(groups.items()):
        h=by_name[name]
        assert (ROOT/"Art"/"Export"/("T_Figure_"+h["id"]+".png")).is_file()
        reports.append(dict(name=name,portrait=h["id"],gear=gear[h["weapon"]],role=h["role"],rows=rows))
    overall=[]
    for band in range(10):
        rows=[r["rows"][band] for r in reports]
        overall.append([round((max if i==5 else mean)(cells),4) for i,cells in enumerate(zip(*rows))])
    print("60 classes, 600 ten-floor summaries, 96,000 simulated floor visits")
    print("Floors, finds, upgrades, longest gap, seconds per standard foe, hits to fall, Plain and Abyssal shares")
    for row in overall:
        print(*(round(row[i],2) for i in (0,1,2,4,5,7,8,9,15)))
    return [dict(name="All 60 classes",portrait="",rows=overall,gear="",
                 role="Averages across all classes. The longest gap shows the worst result across all 960 heroes."),*reports]


PAGE=r'''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Gloamdelve 2.0 · Loot progression</title>
<style>
:root{color-scheme:dark;--ink:#edece3;--quiet:#aebebc;--accent:#f4cf90;--teal:#7fd0c2;--edge:#384442;--stone:#151e20}
*{box-sizing:border-box}
body{background:radial-gradient(ellipse farthest-side at 83% 0%,#1d3234,transparent 80%),#0e1417;color:var(--ink);margin:0;font:16px/1.48 "Segoe UI",sans-serif;font-variant-numeric:tabular-nums}
main{max-width:1240px;margin:auto;padding:clamp(16px,3.6vw,58px)}
small,aside,footer,p{color:var(--quiet)}footer,p{max-width:82ch}header{border-top:1px solid #716249;display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap;padding-top:14px}
h1,h2{font-weight:500;line-height:1.1;margin:10px 0 12px;font-family:Georgia,serif}h1{font-size:clamp(32px,4.8vw,62px);margin-top:.55em}h2{font-size:clamp(25px,3vw,36px)}
.name{font-size:14px;letter-spacing:.22em;color:var(--accent)}
a{color:var(--teal)}button,select{font:inherit;color:var(--ink);background:var(--stone);border:1px solid #667069;border-radius:5px;cursor:pointer;padding:8px 14px;min-height:44px}
select{min-width:0;width:240px}button:hover,select:hover{background:#2f423f}:focus-visible{outline:3px solid var(--teal);outline-offset:3px}
.controls{display:grid;grid-template-columns:min-content minmax(0,240px) min-content;gap:7px}.controls select{width:100%}
.ribbon{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:12px;margin:26px 0 16px}.ribbon div{max-width:100%}
#profile{display:flex;gap:22px;align-items:center;padding:6px 0;border-block:1px solid var(--edge);min-height:138px}
#profile img{width:84px;height:124px;object-fit:contain}#profile p{margin:8px 0 12px}#weapon{color:var(--accent);font-family:"Segoe UI",sans-serif;font-size:16px}
.kpis{display:grid;grid-template-columns:repeat(4,1fr);gap:12px;margin:20px 0}.kpis div{background:#152326;border-radius:6px;padding:14px 16px;border-bottom:2px solid #54716d;color:var(--quiet)}
.kpis strong{display:block;color:var(--ink);font-size:clamp(22px,2.8vw,32px);font-weight:600}
.chart{display:grid;gap:3px}button.row{display:grid;grid-template-columns:84px minmax(1px,1fr) 59px;gap:12px;align-items:center;text-align:left;padding:6px 12px;border:1px solid transparent;background:transparent;min-height:34px}
button.row:hover{background:#19272b}button.row[aria-pressed=true]{border-color:#d5ac6b;background:#2c302e}
.track{display:flex;position:relative;height:16px;border-radius:2px;overflow:hidden;min-width:0;background:#333}button.row i{display:block;flex-grow:0;flex-shrink:1}
button.row b{text-align:right;font-weight:600}.split{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:8px;margin:30px 0 7px}
.split h2{font-size:clamp(22px,2.7vw,30px);margin:0}.legend{display:grid;grid-template-columns:repeat(7,1fr);gap:12px;margin:16px 0 30px}
.legend span{padding-top:6px;border-top:4px solid var(--c);font-size:14px;display:block}.legend b{display:block;font-size:18px}
footer{margin:18px 0}aside{font-size:.95rem}.small{color:var(--quiet);font-size:14px}#band{color:var(--accent)}[hidden]{display:none!important}
@media(max-width:780px){.kpis{grid-template-columns:repeat(2,1fr)}.legend{grid-template-columns:repeat(4,1fr)}.ribbon{margin:16px 0}#profile{gap:10px}#profile img{width:64px}.ribbon .small{font-size:13px}.kpis div{padding:12px}}
@media(max-width:480px){button.row{padding:5px 4px;grid-template-columns:60px 1fr 48px;font-size:14px;gap:4px}.legend{grid-template-columns:repeat(3,1fr)}.kpis{gap:7px;font-size:14px}.controls{grid-template-columns:46px minmax(0,1fr) 46px}#profile p{font-size:14px}header{font-size:14px}}
@media print{body{background:white;color:black;print-color-adjust:exact}small,aside,p,footer,.small,#band,.name,#weapon{color:#334}header a,.ribbon,.controls{display:none}.kpis div,.kpis strong,button.row,button.row[aria-pressed=true]{background:white;color:#111}main{padding:5px}}
</style>
<main><header><span class="name">GLOAMDELVE &nbsp; 2.0</span><a href="FIELD_GUIDE.html">Field guide &#8599;</a></header>
<h1>The first hundred floors</h1>
<p>Loot and combat estimates from 96,000 simulated floor visits. Choose a class and a row to compare its finds, upgrades and survival across the descent.</p>
<div class="ribbon"><div class="controls"><button id="prev" aria-label="Previous class">&#8249;</button><select aria-label="Class" id="classes"></select><button id="next" aria-label="Next class">&#8250;</button></div><div class="small">LB / RB or Q / E &nbsp; Class &nbsp; · &nbsp; D-pad or &#8593; &#8595; &nbsp; Floors &nbsp; · &nbsp; A &nbsp; Details &nbsp; · &nbsp; B &nbsp; Top</div></div>
<section id="profile"><img id="hero" hidden alt=""><div><h2 id="title"></h2><span id="weapon"></span><p id="role"></p></div></section>
<div class="split"><h2>Loot by rarity</h2><span class="small">The number on the right is finds per floor</span></div>
<div class="chart" id="chart" aria-label="Floor ranges"></div>
<div class="split"><h2 id="band" aria-live="polite"></h2><span id="count" class="small"></span></div><div id="legend" class="legend"></div><section class="kpis" id="stats"></section>
<aside id="tally"></aside>
<footer>Each class ran 16 seeded trials using starting weapons and drops. The test equips improvements using a score that gives 60% weight to damage and 40% to toughness. Combat estimates use ordinary attacks against a standard foe. Crafting, tides and player timing can change the outcome.</footer>
<footer>Each row covers ten floors. Game logs round each class result before averaging. The shares can therefore add up to slightly more or less than 100%.</footer></main>
<script id="data" type="application/json">__DATA__</script>
<script>
"use strict";
const $=id=>document.getElementById(id);
const data=JSON.parse($("data").textContent);
const labels=["Plain","Etched","Gilded","Storied","Matched","Moonlit","Abyssal"],colors=["#b1b9bf","#54ca8f","#e8ca6a","#fca059","#61b4fa","#b788e2","#ed625f"];
const fmt=x=>x.toFixed(1), pct=x=>fmt(x)+"%", wrap=(i,n)=>(i+n)%n, picker=$("classes");
let active=0,index=0;
data.forEach((c,i)=>picker.add(new Option(c.name,i)));
const rowButtons=Array.from({length:10},(_,i)=>{
  const b=document.createElement("button"); b.className="row";
  b.onclick=()=>select(i); $("chart").appendChild(b); return b;
});
function select(i){
  index=wrap(i,10);
  rowButtons.forEach((b,j)=>b.setAttribute("aria-pressed",String(j===index)));
  const r=data[active].rows[index];
  $("band").textContent=data[active].name+" · Floors "+r[0]+"–"+r[1];
  $("count").textContent=active?"160 simulated floor visits":"9,600 simulated floor visits";
  $("legend").innerHTML=labels.map((label,k)=>'<span style="--c:'+colors[k]+'">'+label+'<b>'+pct(r[k+9])+'</b></span>').join("");
  const stats=[["Upgrades per floor",fmt(r[4])],["Longest gap",r[5]+(r[5]===1?" floor":" floors")],["Time to defeat a foe",fmt(r[7])+" s"],["Hits until defeat",fmt(r[8])]];
  $("stats").innerHTML=stats.map(([label,n])=>"<div>"+label+"<strong>"+n+"</strong></div>").join("");
  $("tally").textContent="The test heroes equipped about "+Math.round(r[3])+"% of finds. Their gear trailed the current floor by "+fmt(r[6])+" levels on average.";
}
function show(i){
  active=wrap(i,data.length);picker.value=String(active);
  const cur=data[active],pic=$("hero");
  $("title").textContent=cur.name;$("role").textContent=cur.role;
  $("weapon").textContent=cur.gear?"Starting weapon · "+cur.gear:"";
  pic.hidden=!cur.portrait;
  if(cur.portrait)pic.src="../Art/Export/T_Figure_"+cur.portrait+".png"; else pic.removeAttribute("src");
  cur.rows.forEach((r,j)=>{
    const b=rowButtons[j],base=r[0]+"–"+r[1];
    b.setAttribute("aria-label","Floors "+base+", "+fmt(r[2])+" finds per floor");
    b.innerHTML="<span>"+base+'</span><span class="track">'+labels.map((s,k)=>'<i title="'+s+' '+pct(r[9+k])+'" style="background:'+colors[k]+';width:'+r[9+k]+'%"></i>').join("")+"</span><b>"+fmt(r[2])+"</b>";
  });
  select(index);
}
$("prev").onclick=()=>show(active-1); $("next").onclick=()=>show(active+1);picker.onchange=()=>show(Number(picker.value));
function step(n){select(index+n);rowButtons[index].focus({preventScroll:true});rowButtons[index].scrollIntoView({block:"nearest"})}
document.addEventListener("keydown",e=>{
  if(e.ctrlKey||e.metaKey||e.altKey)return;
  if(e.target===picker&&e.key.startsWith("Arrow"))return;
  const actions={q:()=>show(active-1),e:()=>show(active+1),arrowup:()=>step(-1),arrowdown:()=>step(1)};
  const f=actions[e.key.toLowerCase()]; if(f){e.preventDefault(); f()}
});
let lock=true;
function gamepad(){
  const p=document.hidden||!document.hasFocus()?null:Array.from(navigator.getGamepads?.()||[]).find(x=>x?.connected&&x.mapping==="standard");
  if(!p)lock=true;
  else{
    const b=[0,1,4,5,12,13,14,15].find(k=>p.buttons[k]?.pressed);
    if(!lock && b!==undefined){
      if(b===0)$("band").scrollIntoView({block:"start"});
      else if(b===1)window.scrollTo(0,0);
      else if(b===12||b===13)step(b===12?-1:1);
      else {show(active+([4,14].includes(b)?-1:1));$("profile").scrollIntoView({block:"nearest"})}
    }
    lock=b!==undefined;
  }
  requestAnimationFrame(gamepad);
}
show(0);
if(navigator.getGamepads)requestAnimationFrame(gamepad);
</script></html>'''


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log",type=Path)
    args=parser.parse_args()
    tables=json.dumps(parse(args.log),ensure_ascii=False,separators=(",",":")).replace("<",r"\u003c")
    dest=ROOT/"Docs"/"LOOT_2_0.html"
    dest.write_text(PAGE.replace("__DATA__",tables),encoding="utf8",newline="\n")
    print("Written",dest)


if __name__=="__main__":main()
