const companionLinks=false
// Keep these pictures in their own folders, separate from the equipment icon set.
const GuideViews=(()=>{
 const labels=new Map(db.regions.map(r=>[r.id,r.name]))
 const src=(r,action=false)=>(r.boss===undefined?'Atlas/':r.portrait&&!action?'Portraits/':'Encounters/')+r.id+'.webp'
 const area=r=>r.regions?.length?r.regions.map(id=>labels.get(id)).join(' · '):r.boss==='1'?'Rotating encounter':'Across the chart'
 const location=r=>'Region '+String(db.regions.indexOf(r)+1).padStart(2,'0')
 const tier=r=>r.boss==='1'?'Boss':r.firstFloor>0?'From floor '+r.firstFloor:'Summoned'
 const modal=document.createElement('dialog')
 modal.id='encounter'
 modal.setAttribute('aria-labelledby','frameTitle')
 document.body.appendChild(modal)
 let list=[],index=0,cover=false,action=false
 function card(r,i){
   const enemy=r.boss!==undefined
   const title=enemy?tier(r):location(r)
   const detail=enemy?r.hide+' &nbsp; / &nbsp; '+r.strong+' +15%':e(r.state||r.style)
   return '<article class="entry museum"><button data-view="'+i+'" aria-label="'+e('Inspect '+r.name)+'">'+
     '<img class="landscape" src="'+e(src(r))+'" alt="" loading="lazy" decoding="async" width="1920" height="1080">'+
     '<span class="label"><span class="key">'+e(title)+'</span><b>'+e(r.name)+'</b><span class="numbers">'+detail+'</span></span>'+
     '</button></article>'
 }
 function set(items){list=items}
 function draw(){
   const r=list[index], enemy=r.boss!==undefined
   const where=enemy?area(r):'Recorded on floor '+r.floor
   const flip=r.portrait?'<button id="swapView">Y &nbsp; '+(action?'Portrait':'Combat')+'</button>':''
   const formula=enemy?r.hide+' hide &nbsp; · &nbsp; '+r.strong+' +15% &nbsp; · &nbsp; '+r.weak+' −10%':
      e([r.state,r.event].filter(Boolean).join(' · ')||r.style)
   const subtitle=enemy?(r.signature||r.role):(r.rooms+' rooms · '+r.objects+' objects')
   const details=enemy?'<h3>What to watch for</h3><p>'+e(r.counter)+'</p><b>Drop</b> &nbsp; '+e(r.part):
     '<h3>On this visit</h3><p>'+e(r.style)+' &nbsp; · &nbsp; '+r.chests+' chests &nbsp; · &nbsp; '+r.traps+' traps &nbsp; · &nbsp; '+r.secrets+' secrets</p><small>Room layouts, events and finds change between runs.</small>'
   const jump=companionLinks?'<a class="jump" href="'+(enemy?'BESTIARY':'ATLAS')+'.html#'+e(r.id)+'" target="_blank" rel="noopener">'+(enemy?'Open bestiary':'Open atlas')+' ↗</a>':''
   modal.innerHTML='<div class="plate'+(cover?' cover':'')+'"><div class="plateHead">'+
     '<span class="tag">'+e(enemy?tier(r):location(r))+' &nbsp; · &nbsp; '+(index+1)+' / '+list.length+'</span>'+
     '<div class="actions">'+flip+'<button id="closeView">Back &nbsp; B</button></div></div>'+
     '<div class="plateBody"><button id="zoomView" aria-pressed="'+cover+'" aria-label="Toggle large image">'+
     '<img class="landscape" width="1920" height="1080" src="'+e(src(r,action))+'" alt="'+e(r.name+(enemy?' encounter':' arrival'))+'"></button>'+
     '<div class="info"><h2 id="frameTitle">'+e(r.name)+'</h2><p>'+e(where)+'</p>'+
     '<b>'+e(subtitle)+'</b><p class="matchup">'+formula+'</p>'+details+jump+'</div></div>'+
     '<div class="plateNav"><button id="prevView">LB &nbsp; Previous</button><button id="fullView">A &nbsp; '+(cover?'Details':'Enlarge')+'</button><button id="nextView">Next &nbsp; RB</button></div></div>'
   el('prevView').onclick=()=>move(-1)
   el('nextView').onclick=()=>move(1)
   el('fullView').onclick=el('zoomView').onclick=toggle
   el('closeView').onclick=close
   if(el('swapView'))el('swapView').onclick=swap
   modal.scrollTop=0
 }
 function open(i){
   index=+i
   cover=false
   action=false
   draw()
   modal.showModal()
   el('closeView').focus({preventScroll:true})
 }
 function move(step){
   index=loop(index+step,list.length)
   draw()
   el(step>0?'nextView':'prevView').focus({preventScroll:true})
 }
 function swap(){
   action=!action
   draw()
   el('swapView')?.focus({preventScroll:true})
 }
 function toggle(){
   cover=!cover
   draw()
   el('fullView').focus({preventScroll:true})
 }
 function close(){
   modal.close()
   row=index
   if(!document.querySelector('[data-view="'+index+'"]')){pageno=Math.floor(index/12)+1;results()}
   const card=document.querySelector('[data-view="'+index+'"]')
   if(card){card.focus({preventScroll:true});markPad(card)}
   modal.innerHTML=''
 }
 function pad(key,v){
   if(key==='B')close()
   else if(key==='Y'&&list[index].portrait)swap()
   else if(['LB','LT'].includes(key))move(-1)
   else if(['RB','RT'].includes(key))move(1)
   else if(['vertical','move'].includes(key))move(v)
   else if(key==='A')toggle()
   else if(key==='scroll')modal.scrollBy(0,v)
 }
 modal.oncancel=ev=>{ev.preventDefault();close()}
 modal.onkeydown=ev=>{
   if(['ArrowRight','ArrowLeft'].includes(ev.key)){
     ev.preventDefault()
     move(ev.key==='ArrowLeft'?-1:1)
   }
 }
 return {card,set,pad,open,visible:()=>modal.open}
})()
