// Verify both generated pages with a simulated browser and Xbox controller.
// Run with node Tools/release/atlas_test.js Saved/AtlasQA/ATLAS.html
// or node Tools/release/atlas_test.js Saved/Atlas.html --developer
"use strict";
const fs=require("node:fs");
const file=process.argv[2];
const isDev=process.argv.includes("--developer");
if(!file) throw Error("Specify the locally generated atlas file");
{
let html=fs.readFileSync(file,"utf8").replaceAll("\r",""), script=html.split("<script>\n")[1].split("</script>")[0]
const ids=[...html.matchAll(/\bid="([^"]+)"/g)].map(x=>x[1])
let rows=JSON.parse(html.split('id="source">')[1].split('</script>')[0]);
function assert(c,m){if(!c)throw Error(m)}
let emulated=0,ran=0
for(let mode of ['missing','denied','standard']){
  class Node{
    constructor(type='NODE'){this.textContent='';this.children=[];this.value='';this.parentElement={};this.att={};this.hidden=false;this.open=false;this.type=type}
    append(...nodes){this.children.push(...nodes)}
    replaceChildren(...nodes){this.children=[...nodes]}
    getBoundingClientRect(){return {top:10,left:10,right:800,bottom:900,height:890,width:790}}
    setAttribute(k,v){this.att[k]=v}
    select(){this.selected=true} focus(){} blur(){} close(){this.open=false}
    showModal(){this.open=true} scrollIntoView(){} querySelectorAll(name){return this.allnotes||[]}
  }
  let map=Object.fromEntries(ids.map(k=>[k,new Node()]))
  map.source.textContent=JSON.stringify(rows);map.group.value="all"
  map.soundtrack.hidden=true
  map.player.paused=true
  map.player.currentTime=0
  let plays=0
  map.player.play=()=>{map.player.paused=false;plays++;return Promise.resolve()}
  map.player.pause=()=>{map.player.paused=true}
  let categories=["all","first","last","vigils"];map.group.options=categories;
  Object.defineProperty(map.group,"selectedIndex",{get:()=>categories.indexOf(map.group.value),set:i=>map.group.value=categories[i]})
  let focused=true;
  let document={getElementById(id){return map[id]||null},createElement(name){return new Node(name)},hasFocus(){return focused},hidden:false}
  let keys={};let top=0;let window={addEventListener(t,fn){keys[t]=fn},scrollTo(x,y){top=y},scrollBy(x,y){top+=y}},location={hash:'',replace(hash){this.hash=hash}}
  let poll=0,nav={}
  let pad={connected:true,mapping:"standard",buttons:Array.from({length:17},()=>({pressed:false})),axes:[0,0,0,0]}
  if(mode!=="missing")nav.getGamepads=()=>{poll++;if(mode==="denied")throw Error("GAMEPAD BLOCKED");return [null,pad]}
  let cb,seq=0,now=0;
  function frame(fn){cb=fn;return ++seq}
  function cancel(){cb=null}
  function pump(ms=16){now+=ms;if(cb){let fn=cb;cb=null;fn(now);ran++}}
  function tap(index){pad.buttons[index].pressed=true;pump();pad.buttons[index].pressed=false;pump();emulated++}
  new Function("document","window","location","navigator","requestAnimationFrame","cancelAnimationFrame",script)(document,window,location,nav,frame,cancel)
  assert(!poll&&!cb,"disabled by default")
  if(mode==="missing"){assert(map.pad.disabled,"API unavailable");continue;}
  map.pad.onclick()
  pump()
  if(mode==="denied"){assert(map.pad.disabled&&!cb,"API permission");continue}
  tap(9)
  assert(map.soundtrack.hidden&&!plays,"menu alone never starts audio")
  tap(8)
  assert(!map.soundtrack.hidden&&map.player.paused&&!plays&&map.chapters.children.length===5,"no autoplay")
  const marks=[0,12.038,20.595,31.649,44.112]
  for(const t of [...marks.slice(1),0]){
    tap(11);assert(map.player.currentTime===t&&map.player.paused,"chapter position")
  }
  tap(10);assert(map.player.currentTime===marks[4],"previous wraps")
  tap(9);assert(plays===1&&!map.player.paused,"explicit play")
  tap(9);assert(plays===1&&map.player.paused,"explicit pause")
  map.player.currentTime=24;map.player.ontimeupdate()
  assert(map.chapters.selectedIndex===2,"chapter tracking")
  tap(9);tap(1)
  assert(map.player.paused&&map.soundtrack.hidden,"closing player pauses")
  for(let i=0;i<rows.length;i++){
    const row=rows[i]
    assert(map.title.textContent===row.name,"selected "+row.id)
    assert(map.view.src===row.src,"image "+row.code)
    assert(map.rail.children[i].att["aria-current"]==="true","selected")
    assert(map.instruments.children.length===2,"tools")
    assert(map.conditions.children.length===3&&map.conditions.children.filter(x=>x.open).length===(row.state?1:0),"weather")
    assert(map.rival.children.length===row.returning.length&&map.boss.children.length===1,"keepers")
    if(isDev)assert(map.seed.value===row.replay,"replay seed")
    else assert(!map.seed&&!("replay" in row),"dev commands")
    tap(7)
    assert(map.enlarged.open&&!map.album.hidden&&map.largephoto.src===row.emblem,"material on RT")
    for(const keeper of [...row.first,...row.returning]){
      tap(7)
      assert(map.largephoto.src===keeper.src&&map.largephoto.alt===keeper.part,"keeper "+keeper.name)
    }
    tap(7)
    assert(map.largephoto.src===row.emblem,"loot wrap")
    tap(6)
    assert(map.largephoto.src===[...row.first,...row.returning].at(-1).src,"LT wraps back")
    tap(1)
    tap(15)
  }
  assert(map.title.textContent===rows[0].name,"wrapped")
  tap(14);assert(map.title.textContent===rows.at(-1).name,"back")
  tap(5);assert(map.title.textContent===rows[11].name,"RB")
  tap(4);assert(map.title.textContent===rows.at(-1).name,"LB")
  tap(0);assert(map.enlarged.open&&map.largephoto.src===rows.at(-1).src,"full frame")
  tap(15);assert(map.enlarged.open&&map.largephoto.src===rows[0].src,"next in dialog")
  tap(1);assert(!map.enlarged.open,"close")
  map.material.onclick()
  assert(map.enlarged.open&&map.largephoto.src===rows[0].emblem,"enlarge item by button")
  map.newer.onclick()
  assert(map.largephoto.src===rows[0].first[0].src,"browse trophy")
  map.dismiss.onclick()
  map.rival.children[0].children[0].onclick()
  assert(map.largephoto.src===rows[0].returning[0].src,"enlarge rival trophy by button")
  map.dismiss.onclick()
  map.details.allnotes=[...map.conditions.children,...map.instruments.children]
  tap(2);assert(map.details.allnotes.every(x=>x.open),"open notes")
  tap(2);assert(!map.details.allnotes.some(x=>x.open),"close notes")
  for(const n of [36,36,rows.filter(x=>x.vigil).length,72]){tap(3);assert(map.rail.children.length===n,"group")}
  map.search.value=rows.find(x=>x.first.length===1).first[0].part;map.search.oninput();assert(map.rail.children.length===1,"loot filter")
  tap(4);tap(5);assert(map.rail.children.length===1&&map.title.textContent,"single item wrap")
  map.search.value="NOT-IN-THIS-GAME";map.search.oninput()
  assert(map.current.hidden&&map.rail.children.length===0,"empty")
  tap(1);assert(map.rail.children.length===72,"restore")
  tap(13);assert(top>0,"scroll")
  const before=map.title.textContent
  document.hidden=true;tap(14);document.hidden=false
  assert(map.title.textContent===before,"hidden")
  focused=false;tap(0);focused=true
  assert(!map.enlarged.open,"background")
  pad.connected=false;pump();pad.connected=true;tap(15)
  assert(map.title.textContent===before,"wake")
  pad.axes[0]=.51;pump();assert(map.title.textContent===before,"stick drift")
  pad.axes[0]=.81;pump();const after=map.title.textContent;assert(after!==before,"stick")
  pump(400);assert(map.title.textContent===after,"initial repeat delay")
  pump(45);assert(map.title.textContent!==after,"repeat")
  pad.axes[0]=0;pump()
  keys.blur();tap(15)
  assert(!map.enlarged.open,"resume")
  let count=poll
  map.pad.onclick();tap(15);assert(!cb&&poll===count,"stop")
  map.pad.onclick();pump();keys.pagehide();assert(!cb,"deactivate on pagehide")
  const actions=[],button=new Node()
  const stop=window.GloamGamepad({button,panel:new Node(),status:new Node(),vertical:true,
    action:(name,value)=>actions.push([name,value])})
  button.onclick();pump()
  for(let i=0;i<16;i++)tap(i)
  assert(actions.map(a=>a[0]).join(" ")==="A B X Y LB RB LT RT View Menu LS RS vertical vertical move move","shared bindings")
  assert(actions.slice(12).map(a=>a[1]).join(" ")==="-1 1 -1 1","grid directions")
  pad.axes[0]=-.62;pad.axes[1]=.91;pump()
  assert(actions.at(-1).join(" ")==="vertical 1","dominant axis")
  pad.axes[0]=pad.axes[1]=0;pad.axes[3]=-.7;pump()
  assert(actions.at(-1)[0]==="scroll"&&actions.at(-1)[1]<0,"right stick scroll")
  stop();assert(!cb,"stop external")
}
console.log([file,rows.length,"all regions and notes verified",emulated,"simulated button taps",ran,"frames, disconnected, hidden, blocked, analog drift, repeat and stop"])
}
