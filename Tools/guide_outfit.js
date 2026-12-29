const Outfits=(()=>{
  const body=document.createElement('dialog')
  body.id='kit'
  body.setAttribute('aria-labelledby','kitTitle')
  body.innerHTML=`
    <div class="kitHead">
      <h2 id="kitTitle">Plan your gear</h2>
      <label>Class <select id="kitHero"></select></label>
      <button id="kitRoll"><kbd>Y</kbd> Roll outfit</button>
      <button id="kitUndo"><kbd>L3</kbd> Undo</button>
      <button id="kitNote"><kbd>View</kbd> Save note</button>
      <button id="kitClose"><kbd>B</kbd> Back</button>
    </div>
    <div class="kitWork">
      <div id="kitSlots" role="group" aria-label="Planned gear"></div>
      <section class="kitPiece">
        <div class="kitRow">
          <button aria-label="Previous item" id="kitPrev">‹</button>
          <select aria-label="Preview an item" id="kitItem"></select>
          <button aria-label="Next item" id="kitNext">›</button>
        </div>
        <div id="kitView" aria-live="polite"></div>
        <div class="kitRow">
          <button id="kitWear"><kbd>A</kbd> Add to plan</button>
          <button id="kitMatch"><kbd>X</kbd> Complete set</button>
        </div>
      </section>
      <section class="kitNotes">
        <div id="kitWorn"></div>
        <div id="kitSets"></div>
        <p id="kitMsg" role="status"></p>
      </section>
    </div>
    <div class="kitFoot"><b>LB / RB</b> Slot &nbsp; <b>← / →</b> Item &nbsp; <b>LT / RT</b> Class &nbsp; <b>Right stick</b> Scroll
      <span>Base gear before levels and rolls. Your save stays unchanged.</span></div>`
  document.body.append(body)
  const slots=[...Object.keys(slotNames),'RingRight']
  const labels={...slotNames,RingLeft:'Left ring',RingRight:'Right ring'}
  const armour=['Helmet','Chest','Gloves','Boots']
  const base=key=>key==='RingRight'?'RingLeft':key
  const choice=xs=>xs[Math.floor(Math.random()*xs.length)]
  const ids=item=>item.wearers.split('|')
  const drafts=new Map(),history=new Map()
  const picture=(row,cls="",alt="")=>art("Item_"+row.id,cls,alt).replace('decoding="async"','decoding="sync"')
  const makeOpts=rows=>rows.map(r=>'<option value="'+e(r.id)+'">'+e(r.name)+'</option>').join('')
  const classList=db.heroes.map(h=>({id:h.id,name:heroName(h)}))
  el('kitHero').innerHTML=makeOpts(classList)
  let hero,plan,available,key='Weapon',piece,focus,origin

  function selectHero(id){
    hero=db.heroes.find(h=>h.id===id)||db.heroes[0]
    el('kitHero').value=hero.id
    const wearable=db.gear.filter(g=>ids(g).includes(hero.id)).sort((a,b)=>a.name.localeCompare(b.name,'en'))
    available=Object.fromEntries(slots.map(s=>[s,wearable.filter(g=>g.slot===base(s))]))
    if(!drafts.has(hero.id))drafts.set(hero.id,{Weapon:gear.get(hero.weapon)})
    plan=drafts.get(hero.id)
    if(!history.has(hero.id))history.set(hero.id,[])
  }
  function open(id,itemId=''){
    if(body.open)return
    focus=document.activeElement
    const item=gear.get(itemId)
    // Keep an unfinished outfit while browsing this class's item catalogue.
    if(!id&&origin===current.id)id=hero?.id
    origin=current.id
    id=id||current.id
    if(item&&!ids(item).includes(id))id=ids(item)[0]
    selectHero(id)
    const target=item?(item.slot==='RingLeft'&&plan.RingLeft&&!plan.RingRight?'RingRight':item.slot):'Weapon'
    takeSlot(target,item)
    body.showModal()
    body.scrollTop=0
    el('kitItem').focus({preventScroll:true})
  }
  function takeSlot(s,candidate){
    key=s
    el('kitItem').innerHTML=makeOpts(available[key])
    renderSlots()
    compare(candidate||plan[key]||available[key][0])
  }
  function renderSlots(){
    el('kitSlots').innerHTML=slots.map(s=>{
      const row=plan[s]
      return btn('data-kit',s,(row?picture(row,'kitIcon'):'<span class="kitEmpty" aria-hidden="true">+</span>')+
        '<span><small>'+labels[s]+'</small><strong>'+(row?e(row.name):'Empty')+'</strong></span>',key===s)
    }).join('')
  }
  function inSet(name){
    return armour.filter(s=>plan[s]?.set===name).length
  }
  function setPieces(candidate){
    return armour.map(s=>s===key?candidate:plan[s]?.set===candidate.set?plan[s]:available[s].find(g=>g.set===candidate.set))
  }
  function lines(item){
    const detail=(heading,info)=>info?'<p>'+(heading?'<b>'+heading+'</b> &nbsp; ':'')+e(info)+'</p>':''
    return '<div class="kitStats">'+item.stats.split('  /  ').map(e).join('<br>')+'</div>'+
      detail('',item.match.replace(/ {3,}/g,'  ·  '))+
      detail(item.set?'One piece':'',item.trait)+detail(item.set?'Four pieces':'Hold attack',item.ability)
  }
  function compare(item,message=''){
    piece=item
    el('kitItem').value=piece.id
    const old=plan[key],same=old===piece
    const ordinal=el('kitItem').selectedIndex+1
    el('kitView').innerHTML='<div class="kitArt">'+picture(piece,'',piece.name)+'</div>'+
      '<div class="tag">'+labels[key]+' · '+ordinal+' / '+available[key].length+(piece.set?' · '+e(piece.set):'')+'</div>'+
      '<h3>'+e(piece.name)+'</h3>'+lines(piece)
    el('kitWear').disabled=same
    el('kitWear').innerHTML='<kbd>A</kbd> '+(same?'In plan':old?'Replace':'Add to plan')
    el('kitMatch').hidden=!piece.set
    el('kitMatch').disabled=!piece.set||!setPieces(piece).every(Boolean)||(same&&inSet(piece.set)===4)
    const display=old||plan.Weapon
    const label=old?'In your plan':'Empty slot · main weapon'
    el('kitWorn').innerHTML='<div class="tag">'+label+'</div><div class="kitPair">'+
      picture(display,'kitIcon')+'<h3>'+e(display.name)+'</h3></div>'+
      (same?'<p>This item is in your plan. Browse to compare another.</p>':lines(display))
    const sets=[...new Set(armour.map(s=>plan[s]?.set).filter(Boolean))]
    const equipped=Object.values(plan).length
    el('kitSets').innerHTML='<div class="tag">'+e(heroName(hero))+' · '+equipped+' of 9 slots</div>'+
      (sets.map(name=>{
        const n=inSet(name)
        const bonus=armour.map(s=>plan[s]).find(g=>g?.set===name).ability
        return '<div class="kitTotal"><strong>'+e(name)+'</strong><span>'+n+' / 4</span></div>'+
          (n===4?'<p class="kitBonus">Complete · '+e(bonus)+'</p>':'')
      }).join('')||'<p>Choose a head, body, hands or feet piece. Complete its set to see the four-piece bonus.</p>')
    el('kitMsg').textContent=message
    el('kitUndo').disabled=!history.get(hero.id).length
  }
  function remember(){
    const stack=history.get(hero.id)
    stack.push({...plan})
    if(stack.length>20)stack.shift()
  }
  function undo(){
    if(!history.get(hero.id).length)return
    plan=history.get(hero.id).pop()
    drafts.set(hero.id,plan)
    takeSlot(key)
    el('kitMsg').textContent='Previous outfit restored.'
  }
  function wear(set){
    if(set?el('kitMatch').disabled:el('kitWear').disabled)return
    remember()
    if(set)for(const g of setPieces(piece))plan[g.slot]=g
    else plan[key]=piece
    renderSlots()
    compare(piece,set?piece.set+' filled the four armor slots.':piece.name+' added to the plan.')
  }
  function roll(){
    remember()
    for(const s of slots)plan[s]=choice(s==='RingRight'?available[s].filter(g=>g!==plan.RingLeft):available[s])
    // Roll a usable matching set. Keep the two rings as independent finds.
    const anchor=plan.Chest.set?plan.Chest:choice(available.Chest.filter(g=>g.set))
    for(const s of armour)plan[s]=s==='Chest'?anchor:choice(available[s].filter(g=>g.set===anchor.set))||plan[s]
    renderSlots()
    compare(plan[key],'Rolled nine pieces for the '+heroName(hero)+'.')
  }
  function note(){
    const lines=['Gloamdelve 2.0   /   '+heroName(hero),'Gear plan before item levels, rarity and random rolls.']
    for(const s of slots){
      const item=plan[s]
      lines.push('',labels[s]+'   /   '+(item?item.name:'Empty'))
      if(!item)continue
      lines.push(item.stats)
      if(item.match)lines.push(item.match)
      if(item.trait)lines.push(item.trait)
      if(item.set)lines.push(item.set+'   '+inSet(item.set)+' / 4')
      else if(item.ability)lines.push('Hold attack   '+item.ability)
    }
    if(plan.Chest?.set&&inSet(plan.Chest.set)===4)lines.push('','Four pieces   /   '+plan.Chest.set, plan.Chest.ability)
    const link=document.createElement('a')
    link.href=URL.createObjectURL(new Blob([lines.join('\r\n')+'\r\n'],{type:'text/plain;charset=utf-8'}))
    link.download='Gloamdelve-'+hero.id+'-gear.txt'
    link.click()
    setTimeout(()=>URL.revokeObjectURL(link.href),60000)
    el('kitMsg').textContent='Gear note prepared. Check your downloads.'
  }
  function cycle(field,amount){
    field.selectedIndex=(field.selectedIndex+amount+field.length)%field.length
    field.dispatchEvent(new Event('change'))
  }
  function pad(code,amount){
    if(code==='scroll')return body.scrollBy(0,amount)
    if(code==='RS'||code==='B')return body.close()
    if(code==='View')return note()
    if(code==='LS')return undo()
    if(code==='Y')roll()
    else if(code==='X'||code==='A')wear(code==='X')
    else if(code==='move')cycle(el('kitItem'),amount)
    else if(code==='LT'||code==='RT')cycle(el('kitHero'),code==='LT'?-1:1)
    else if(['LB','RB','vertical'].includes(code)){
      const delta=code==='vertical'?amount:code==='LB'?-1:1
      takeSlot(slots[(slots.indexOf(key)+delta+slots.length)%slots.length])
    }
    if(innerWidth<=750)el('kitItem').scrollIntoView({block:'nearest'})
  }
  body.addEventListener('close',()=>focus?.focus({preventScroll:true}))
  body.addEventListener('click',ev=>{
    const b=ev.target.closest('[data-kit]')
    if(!b)return
    takeSlot(b.dataset.kit)
    el('kitSlots').querySelector('.on').focus({preventScroll:true})
    if(innerWidth<=750)el('kitItem').scrollIntoView({block:'nearest'})
  })
  el('kitHero').onchange=v=>{selectHero(v.target.value);takeSlot(key)}
  el('kitItem').onchange=v=>compare(gear.get(v.target.value))
  el('kitPrev').onclick=()=>cycle(el('kitItem'),-1)
  el('kitNext').onclick=()=>cycle(el('kitItem'),1)
  el('kitWear').onclick=()=>wear(false)
  el('kitMatch').onclick=()=>wear(true)
  el('kitRoll').onclick=roll
  el('kitNote').onclick=note
  el('kitUndo').onclick=undo
  el('kitClose').onclick=()=>body.close()
  return {active:()=>body.open,open,pad}
})()
