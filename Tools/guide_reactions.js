// Plan the six actual attack bindings without writing to a save or a browser profile.
// Upgrades and fitted lenses belong to the skill. Swapping buttons keeps them intact.
const ReactionBar=(()=>{
 const books=new Map(), controls=['RT','X','Y','RB','LB','LT']
 const hero=()=>el('reactClass').value
 const title=id=>heroName(db.heroes.find(h=>h.id===id))
 const home=()=>spellMap.get(hero())
 function state(){
   if(!books.has(hero())) books.set(hero(),{order:[0,1,2,3,4,5],second:false,high:false,ranks:new Map(),lenses:new Map()})
   return books.get(hero())
 }
 const advanced=(b,s)=>b.ranks.get(s.id)??b.high
 function kit(){
   const b=state(), plan=plans.get(hero())
   const active=b.order.map(i=>home()[i])
   if(b.second&&plan)plan.picks.forEach((pick,i)=>{active[i+1]=spellMap.get(plan.second)[pick]})
   return active.map((s,i)=>{
     const high=advanced(b,s), native=high?s.ranked:s.opening, lens=b.lenses.get(s.id)||''
     return {...s,button:controls[i],high,native,lens,opening:lens||native}
   })
 }
 const choices=(pairs,v)=>pairs.map(([value,name])=>'<option value="'+e(value)+'"'+(String(v)===String(value)?' selected':'')+'>'+e(name)+'</option>').join('')
 const fields=()=>'<select id="costFilter" aria-label="Lenses to change">'+opts([["0","No changes"],["1","One lens"],["2","Two lenses"]],"Any lens cost","")+'</select>'+
   '<select aria-label="Skill ranks" id="barRanks"><option value="1">Rank 1–4</option><option value="5">Rank 5+</option><option value="mix" disabled>Mixed ranks</option></select>'+
   '<button id="editBar">Plan skill bar &nbsp; R3</button>'
 function options(){
   return '<div id="reagentBar"></div><dialog id="toolBar" aria-labelledby="barHeading"><div class="barTop">'+
     '<div><div class="tag">Reaction planner</div><h2 id="barHeading"></h2></div><button id="barDone">Done &nbsp; A</button></div>'+
     '<p id="barHint">Swap a skill to move it between buttons. RT stays fixed. With two elemental lenses, the second sets the element.</p>'+
     '<div id="switchHands"></div><div id="barCells"></div><strong role="status" id="barInfo"></strong>'+
     '<div class="barTop"><small>D-pad chooses a button. LT / RT change the skill, LB / RB change its lens and X toggles rank. View resets this class.</small>'+
     '<button id="barSave">Save note &nbsp; L3</button><button id="barReset">Reset class</button></div></dialog>'
 }
 function describe(a){
   const kinds=new Set(a.filter(s=>s.hits==='1').map(s=>s.opening))
   const n=kinds.size*(kinds.size-1)/2
   return n+' reaction'+(n===1?'':'s')+' ready without changing a lens'
 }
 function preview(a){
   el('barRanks').value=a.every(s=>s.high)?'5':a.every(s=>!s.high)?'1':'mix'
   el('reagentBar').innerHTML='<div class="barDeck">'+a.map((s,i)=>
     '<button data-rune="'+i+'" aria-label="'+e('Edit '+s.button+' • '+s.name)+'">'+art('Spell_'+s.id)+
     '<span><b>'+e(s.button)+'</b> '+e(s.hits==='1'?s.opening:'Utility')+'<small>'+e(s.name)+'</small></span></button>').join('')+
     '</div><small>'+e(describe(a))+(state().second?' &nbsp; · &nbsp; Second calling with '+e(title(plans.get(hero()).second)):'')+'</small>'
   for(const t of el('reagentBar').querySelectorAll('button'))t.onclick=()=>open(+t.dataset.rune)
 }
 let cursor=0
 function draw(){
   const a=kit(), b=state(), side=plans.get(hero())
   el('barHeading').textContent=title(hero())+' skills'
   el('switchHands').innerHTML=(side?'<button id="secondBar" aria-pressed="'+b.second+'" class="'+(b.second?'on':'')+'">'+
     (b.second?'Return to first bar':'Use '+e(title(side.second))+' • Level 30')+' &nbsp; Y</button>':'')+
     '<button id="barPair">'+(side?'Edit':'Plan')+' a second calling</button>'
   if(side)el('secondBar').onclick=()=>{b.second=!b.second;draw()}
   el('barPair').onclick=()=>{
     const id=hero()
     el('toolBar').close()
     current=db.heroes.find(h=>h.id===id)
     sub='Second calling';query=element='';selected=0
     switchTab('Classes');row=binding=-1
     markPad(el('secondHero'))
   }
   el('barCells').innerHTML=a.map((s,i)=>{
     const canEdit=i>0&&s.hero===hero()
     const options=canEdit?home().map((v,slot)=>[slot,v.name+(+v.level>1?' • Lv '+v.level:'')]).slice(1):[[0,s.name]]
     const label=e(s.button)
     return '<div class="barCell" data-bind="'+i+'"><div class="slotIcon">'+art('Spell_'+s.id)+'<b>'+label+'</b></div>'+
     '<select aria-label="'+label+' skill" id="move'+i+'"'+(canEdit?'':' disabled')+'>'+choices(options,canEdit?b.order[i]:0)+'</select>'+
     '<select aria-label="'+label+' rank" id="power'+i+'">'+choices([[1,'Rank 1–4'],[5,'Rank 5+']],s.high?5:1)+'</select>'+
     '<select aria-label="'+label+' element" id="gem'+i+'"'+(s.hits==='1'?'':' disabled')+'>'+
      (s.hits==='1'?opts(kinds.map(k=>[k,k+' lens']),s.native+' • Natural',s.lens):'<option>Utility</option>')+'</select>'+
     (s.lens?art('Lens_'+s.lens,'gemIcon',s.lens+' lens'):'<span class="gemIcon"></span>')+'</div>'
   }).join('')
   el('barInfo').textContent=describe(a)+'. These changes stay in this guide.'
   a.forEach((s,i)=>{
     for(const field of ['move','power','gem']){
       const node=el(field+i)
       node.onfocus=()=>select(i)
       node.onchange=()=>{
         const v=node.value
         if(field==='move'){
           const other=b.order.indexOf(+v)
           if(other>=0)b.order[other]=b.order[i]
           b.order[i]=+v
         }else if(field==='power')b.ranks.set(s.id,v==='5')
         else b.lenses.set(s.id,v)
         draw()
         el(field+i).focus({preventScroll:true})
       }
     }
   })
   select(cursor)
   if(isOpen())el('power'+cursor).focus({preventScroll:true})
 }
 function select(i){
   cursor=i
   for(const cell of el('barCells').children)cell.classList.toggle('chosen',+cell.dataset.bind===i)
   if(isOpen())el('barCells').children[cursor].scrollIntoView({block:'nearest'})
 }
 function open(i=0){
   cursor=i
   draw()
   el('toolBar').showModal()
   el('power'+i).focus({preventScroll:true})
   select(i)
 }
 function close(){
   el('toolBar').close()
   row=-1
   results()
   el('editBar').focus({preventScroll:true})
 }
 function save(){
   const a=kit(), b=state(), other=b.second?plans.get(hero()).second:''
   const note=['GLOAMDELVE    •    '+title(hero())+(other?' + '+title(other):''),'',
     other?'At level 30, choose the three borrowed skills at the Mooring and tap L3 to switch.':'First skill bar',
     'The planned element applies on the first hit. The second elemental lens has priority.','']
   for(const s of a){
     note.push(s.button.padEnd(5)+s.name+'    '+(s.high?'Rank 5+':'Rank 1–4')+'    '+
       (s.hits!=='1'?'Utility':s.lens?s.lens+' lens':s.native+' (natural)')+
       (s.hero===hero()?+s.level>1?'    Unlock at level '+s.level:'':'    Borrowed'))
   }
   note.push('',describe(a),'Hit the same enemy within 3.25 seconds. In the game, press Menu then RB to pin a pair.','')
   for(const pair of db.reactions){
     const route=opening(a,pair)
     if(route&&route.needed===0)note.push(route.strikes.map(x=>x.skill.button).join(' → ').padEnd(11)+pair.name+'    '+pair.effect)
   }
   note.push('','This note is a plan. Set up the skills and lenses in the game.','')
   const url=URL.createObjectURL(new Blob(['\ufeff'+note.join('\r\n')],{type:'text/plain;charset=UTF-8'}))
   const link=document.createElement('a')
   link.download='Gloamdelve-'+hero()+(other?'-'+other:'')+'-skills.txt'
   link.href=url
   link.click()
   setTimeout(()=>URL.revokeObjectURL(url),2000)
   el('barInfo').textContent='Your note lists all six buttons, ranks, lenses and ready reactions.'
 }
 function wire(){
   el('editBar').onclick=()=>open()
   el('barDone').onclick=close
   el('barSave').onclick=save
   el('barReset').onclick=()=>{books.delete(hero());draw()}
   el('toolBar').oncancel=evt=>{evt.preventDefault();close()}
   el('costFilter').onchange=()=>{row=-1;results()}
   el('barRanks').onchange=()=>{
     const b=state()
     b.high=el('barRanks').value==='5'
     b.ranks.clear()
     row=-1;results()
   }
 }
 function isOpen(){return !!el('toolBar')?.open}
 function pad(key,v){
   if(key==='scroll'){el('toolBar').scrollBy(0,v);return}
   if(['A','B','RS'].includes(key)){close();markPad(el('editBar'));return}
   if(key==='View'){el('barReset').click();return}
   if(key==='LS'){save();return}
   if(key==='Y'){el(el('secondBar')?'secondBar':'barPair').click();return}
   if(key==='move'||key==='vertical'){markPad(null);el('power'+loop(cursor+v,6)).focus({preventScroll:true});return}
   const prefix={LB:'gem',RB:'gem',LT:'move',RT:'move',X:'power'}[key]
   if(!prefix)return
   const node=el(prefix+cursor)
   if(!node.disabled)bumpPicker(node,['LB','LT'].includes(key)?-1:1)
 }
 return {fields,options,kit,preview,wire,isOpen,pad}
})()
