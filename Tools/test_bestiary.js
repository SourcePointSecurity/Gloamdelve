// node Tools/test_bestiary.js Saved/VigilBeastsPreview/BESTIARY.html [--weapon-match] [--browser]
// Emulates a keyboard, a standard Xbox pad, denied APIs and file storage.
"use strict";
const assert=require("node:assert/strict"), fs=require("node:fs"),vm=require("node:vm");
const html=fs.readFileSync(process.argv[2],"utf8").replaceAll("\r","");
const script=html.split("<script>\n")[1].split("</script>")[0];
const read=id=>html.split('id="'+id+'">')[1].split("</script>")[0];
const data=JSON.parse(read("source")),images=JSON.parse(read("art"));
const want=process.argv.includes("--weapon-match");
for(const page of ["ATLAS.html","FIELD_GUIDE.html","HOW%20TO%20PLAY.html"]) assert(html.includes('href="'+page+'"'));
assert(!/@@\w+@@|\bhttps?:|[A-Z]:\\|\/Saved\/|fetch\(/.test(html));
const all=data.entries;
assert.equal(new Set(all.map(x=>x.id)).size,193);
assert.equal(new Set(all.map(x=>JSON.stringify(x.emblem))).size,193);
assert.equal(new Set(all.filter(x=>x.boss).map(x=>x.token)).size,96);
assert.equal(all.filter(x=>x.opening).length,88);
assert.equal(all.filter(x=>x.role==="Return visit").length,30);
assert.equal(all.filter(x=>x.heavy).length,21);
assert.equal(Object.keys(data.regions).length,72);
assert.equal(Object.keys(images).length,179);
assert.equal(data.moods.length,8);
for(const [key,url] of Object.entries(images)){
  const bytes=Buffer.from(url.split(",")[1],"base64");
  assert.equal(bytes.toString("ascii",8,12),"WEBP",key);
  assert.equal(bytes.readUInt32LE(4)+8,bytes.length,key);
}
for(const c of all){
  assert(images["T_Talk_"+c.author]&&images["T_Icon_Part_"+c.token]&&c.regions.every(r=>images[r]));
  assert(c.observation&&c.quote&&c.counter);
  assert.equal(!!c.weapon,want);
  if(want)assert.deepEqual([c.weapon.strong,c.weapon.weak],
    {Soft:["Edge","Point"],Hard:["Weight","Edge"],Wrapped:["Point","Weight"]}[c.weapon.hide]);
  if(c.boss)assert(c.tell&&c.moves.length>c.drawn&&c.drawn>=5);
  if(c.opening)assert([1.85,2.6].includes(c.opening)&&all.some(x=>!x.boss&&x.id===c.guard));
}
class Node{
  constructor(id){
    this.id=id;this.children=[];this.value="";this.attrs={};this.offsetTop=0;this.offsetHeight=60;
    this.clientHeight=300;this.scrollTop=0;this.hidden=false;this.open=false;
  }
  set innerHTML(v){this.html=v;if(this.id==="list")this.children=[...v.matchAll(/data-i="(\d+)"/g)].map(x=>{let n=new Node();n.offsetTop=+x[1]*60;return n})}
  get innerHTML(){return this.html}
  showModal(){this.open=true} close(){this.open=false} setAttribute(k,v){this.attrs[k]=String(v)}
  blur(){} add(){} select(){} focus(){} scrollIntoView(){} scrollBy(x,y){this.scrollTop+=y}
}
let store="";
for(const mode of ["standard","denied","missing"]){
  let frame,clock=0;
  const map=Object.fromEntries([...html.matchAll(/ id="(\w+)"/g)].map(m=>[m[1],new Node(m[1])]));
  for(const id of ["source","art"])map[id].textContent=read(id);
  const document={getElementById:id=>map[id],addEventListener(k,fn){this[k]=fn}};
  const pad={mapping:"standard",buttons:[],axes:[0,0,0,0]};
  const denied=()=>{throw Error("Denied")};
  const ctx=vm.createContext({document,Option:Node,location:{hash:""},matchMedia:()=>({matches:mode==="missing"}),
    requestAnimationFrame(fn){frame=fn;return 1},cancelAnimationFrame(){frame=null},localStorage:{getItem:mode==="denied"?denied:()=>store,setItem:(k,v)=>store=v},
    navigator:{getGamepads:mode==="standard"?()=>[null,pad]:mode==="denied"?denied:undefined}});
  const run=s=>vm.runInContext(s,ctx);
  run(script);assert(!frame);
  if(mode!=="missing"){map.pad.onclick();frame(clock)}
  if(mode!=="standard")assert(map.pad.disabled);
  const press=key=>document.keydown({key,target:map.entry,preventDefault(){}});
  assert.equal(map.name.textContent,"Siltling");
  assert.equal(map.list.children.length,97);
  assert(!map.answers.innerHTML&&map.answers.hidden);
  press("e");assert.equal(map.list.children.length,96);
  press("a");assert(!map.answers.hidden);
  for(const deck of [1,0]){
    run("change("+deck+")");
    for(const c of all.filter(c=>+c.boss===deck)){
      assert.equal(map.name.textContent,c.name);
      assert(map.answers.innerHTML.includes(c.part.replaceAll("&","&amp;")));
      assert.equal(map.answers.innerHTML.includes("direct basic attacks"),want);
      assert(!/\b(?:undefined|NaN)\b/.test(map.answers.innerHTML.replace(/src="[^"]+"/g,"")));
      press("ArrowDown");
    }
  }
  press("Escape");assert(map.answers.hidden&&!map.answers.innerHTML);
  press("ArrowRight");press("ArrowRight");assert.equal(map.list.children.length,15);
  press("Escape");
  map.region.value="WhaleRoad";map.region.onchange();assert(map.list.children.length>0);
  press("Escape");
  map.find.value="xyzzy";map.find.oninput();assert(map.sheet.hidden);
  map.find.value="siltling";map.find.oninput();assert.equal(map.list.children.length,1);
  press("Escape");
  if(mode==="standard"){
    const tap=n=>{pad.buttons[n]={pressed:true};frame(clock+=16);frame(clock+=17);pad.buttons[n]={pressed:false};frame(clock+=16)};
    tap(1);tap(5);assert.equal(map.list.children.length,96);
    tap(0);assert(!map.answers.hidden);
    tap(2);assert(store.includes("OldMeridian"));tap(5);assert.equal(map.list.children.length,1);
    tap(2);assert(map.sheet.hidden);tap(5);assert.equal(map.list.children.length,97);
    tap(3);assert(map.keyboard.open);tap(0);tap(2);tap(13);tap(0);tap(3);
    assert.equal(map.find.value,"G");assert(!map.keyboard.open);
    tap(1);tap(1);tap(7);assert.equal(map.number.textContent,"9 / 97");
    tap(6);assert.equal(map.number.textContent,"1 / 97");
    tap(13);assert.equal(map.number.textContent,"2 / 97");
    tap(12);tap(2);assert(store.includes("Siltling"));map.pad.onclick();assert(!frame);
  }
  if(mode==="missing")assert.equal(map.pin.attrs["aria-pressed"],"true");
}
console.log("193 entries, 179 embedded images, 3 browser capability profiles, all filters, gamepad and keyboard checks passed.");

if(process.argv.includes("--browser")){
  // Isolated headless Chromium. Reuse the atlas's simulated gamepad.
  const args=["-B","-c",String.raw`
from pathlib import Path
import sys,os
sys.path.insert(0,str(Path.cwd()/"Tools"))
from test_vigil_atlas import SIMULATED,CHROME,sync_playwright
source=Path(sys.argv[1]).resolve()
errors=[]
with sync_playwright() as play:
 browser=play.chromium.launch(headless=True,executable_path=str(CHROME) if CHROME.exists() else None,args=["--disable-gpu","--disable-background-networking"])
 for w,h in ((1920,1080),(1280,720),(1024,768),(390,844),(320,568)):
  context=browser.new_context(offline=True,viewport={"width":w,"height":h})
  page=context.new_page()
  page.add_init_script(SIMULATED)
  page.on("pageerror",lambda e:errors.append(str(e)))
  page.set_default_timeout(4500)
  page.goto(source.as_uri())
  def fit(label):
   page.wait_for_function("Array.from(document.images).every(p=>!p.src||p.complete)")
   misses=page.evaluate("""()=>[...document.querySelectorAll('body, header,nav,aside,button,.row,h1,h2,h3,p,article,footer,img,.cover,.heading,.grid,.place')].filter(e=>e.scrollWidth>e.clientWidth+2||(e.tagName==='IMG'&&e.src&&!e.naturalWidth)).map(e=>e.id||e.textContent.slice(0,16)||e.tagName)""")
   if misses: errors.append((w,label,misses[:8]))
  fit("start")
  assert page.locator("#name").inner_text()=="Siltling"
  assert not page.evaluate("reads")
  page.click("#pad")
  page.wait_for_function("document.getElementById('padstatus').textContent==='Xbox connected'")
  def tap(n):page.evaluate("i=>tapButton(i)",n)
  tap(5);tap(0)
  assert page.locator("#answers").is_visible()
  tap(7);fit("boss")
  page.evaluate("()=>window.scrollTo(0,0)")

  page.keyboard.press("/");page.locator('#find').fill("Skiff of Mirrors");page.keyboard.press('Enter')
  assert "Skiff" in page.locator('#name').inner_text()
  fit("long")
  tap(3);fit("letters");tap(1)
  tap(2);tap(5)
  assert page.locator("#list button").count()==1
  context.close()
  print(w,h,'passed' if not errors else errors[-2:],flush=True)
 browser.close()
assert not errors,errors[:12]
`,require("node:path").resolve(process.argv[2])];
  require("node:child_process").execFileSync("python",args,{
      cwd:require("node:path").resolve(__dirname,".."),stdio:"inherit",windowsHide:true});
}
