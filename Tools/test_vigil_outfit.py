"""Exercise the portable nine-slot equipment planner with a simulated Xbox controller."""
import argparse
from pathlib import Path
from test_vigil_atlas import sync_playwright, CHROME, SIMULATED, ROOT

FULL = """()=>{
  let wear=0, sets=0, worn=0;
  const assert=(ok,info)=>{if(!ok)throw Error(info)}
  const load=()=>Object.fromEntries(all('[data-kit]').map(b=>[b.dataset.kit,b.querySelector('img')?.getAttribute('src').split('T_Item_')[1].split('.')[0]]))
  const pick=(id,value)=>{el(id).value=value;el(id).dispatchEvent(new Event('change'))}
  const swap=slot=>document.querySelector('[data-kit="'+slot+'"]').click()
  for(const hero of db.heroes){
    pick('kitHero',hero.id)
    el('kitRoll').click()
    const plan=load()
    assert(Object.keys(plan).length===9 && plan.RingLeft!==plan.RingRight,hero.id)
    for(const [slot,item] of Object.entries(plan)){
      const actual=slot==='RingRight'?'RingLeft':slot
      const row=gear.get(item)
      assert(row.slot===actual&&row.wearers.split('|').includes(hero.id),hero.id+' / '+slot+' / '+item)
      swap(slot)
      const options=Array.from(el('kitItem').options,o=>o.value)
      const allowed=db.gear.filter(r=>r.slot===actual&&r.wearers.split('|').includes(hero.id))
      assert(el('kitItem').value===item&&el('kitWear').disabled&&allowed.length===options.length&&
             allowed.every(row=>options.includes(row.id)),hero.id+' / '+slot+' mismatch')
      wear+=allowed.length; worn++
    }
    assert(el('kitSets').querySelector('.kitBonus')&&el('kitSets').textContent.includes('9 of 9'),hero.id)
  }
  pick('kitHero','Wizard')
  const arms=['Helmet','Chest','Gloves','Boots']
  for(const name of new Set(db.gear.map(g=>g.set).filter(Boolean))){
    const slot=arms[sets%4]
    swap(slot)
    const first=db.gear.find(g=>g.set===name&&g.slot===slot)
    pick('kitItem',first.id)
    el('kitMatch').click()
    const plan=load()
    assert(arms.every(s=>gear.get(plan[s]).set===name),name)
    assert(el('kitSets').querySelector('.kitBonus').textContent.includes(first.ability),name+' four-piece text')
    sets++
  }
  assert(sets===159&&worn===540,'missing cases')
  return {sets,worn,wear}
}"""


def exercise(page,source,width,height,full):
    errors=[]
    page.on("pageerror",lambda e:errors.append(str(e)))
    page.on("request",lambda r:errors.append(r.url) if not r.url.startswith("file:") else None)
    page.set_default_timeout(6000)
    page.add_init_script(SIMULATED)
    page.goto(source.as_uri())
    page.bring_to_front()
    loc=page.locator
    tap=lambda i:page.evaluate("i=>window.tapButton(i)",i)
    def fit(step):
        page.wait_for_function("Array.from(document.querySelectorAll('#kit img')).every(img=>img.complete)")
        bad=page.evaluate("""()=>{
          let boxes=all('#kit,.kitWork,.kitNotes,.kitRow,.kitHead,#kitSlots,#kit button,#kit h3,#kit p')
          let overflow=boxes.filter(n=>n.clientWidth&&n.scrollWidth>n.clientWidth+1).map(n=>[n.outerHTML.slice(0,38),n.scrollWidth-n.clientWidth])
          let icons=all('#kit img').filter(x=>Math.min(x.naturalWidth,x.naturalHeight)<1080).map(x=>x.src)
          if (document.documentElement.scrollWidth>innerWidth+1)overflow.push('page')
          return [...overflow,...icons]
        }""")
        assert not bad and not errors,(width,step,bad,errors)
        page.evaluate("""async()=>{
          await Promise.all(all('#kit img').map(img=>img.decode()))
          await new Promise(done=>requestAnimationFrame(()=>requestAnimationFrame(done)))
        }""")
    page.click('[data-tab="Equipment"]')
    page.select_option('#wearer','Harrier')
    page.click('#dress')
    assert loc('#kitHero').input_value()=='Harrier'
    assert loc('#kitItem').input_value()==page.evaluate("db.heroes.find(h=>h.id==='Harrier').weapon")
    assert page.evaluate('reads===0')
    page.click('#kitRoll')
    page.click('[data-kit="Helmet"]')
    page.click('#kitNext')
    page.evaluate("""()=>{
      const current=gear.get(el('kitSlots').querySelector('.on img').src.split('T_Item_')[1].split('.')[0])
      if(gear.get(el('kitItem').value).set===current.set)el('kitNext').click()
    }""")
    fit('compare')
    page.screenshot(path=str(ROOT/f"Saved/Outfit_{width}.png"),animations="disabled")
    page.click('#kitWear')
    assert loc('#kitSets .kitBonus').count()==0
    page.click('#kitMatch')
    assert loc('#kitSets .kitBonus').count()==1
    before=loc('#kitSlots').inner_text()
    page.keyboard.press('Escape')
    assert loc('#kit').is_hidden()
    page.select_option('#wearer','Wizard')
    page.select_option('#slot','Weapon')
    page.fill('#find','Lampstaff')
    page.click('.entry summary')
    page.click('[data-try="Lampstaff"]')
    assert loc('#kitItem').input_value()=='Lampstaff'
    assert loc('#kitView').inner_text().find('Hard +15%')>=0
    page.select_option('#kitHero','Harrier')
    assert loc('#kitSlots').inner_text()==before
    page.click('#kitClose')
    page.click('#padToggle')
    page.wait_for_function("el('padStatus').textContent==='Xbox connected'")
    tap(11)
    assert loc('#kit').is_visible() and loc('#kitHero').input_value()=='Wizard'
    tap(15)
    new=loc('#kitItem').input_value()
    assert new!='Lampstaff'
    tap(0)
    assert loc('#kitWear').is_disabled() and loc('#kitWorn h3').inner_text()==page.evaluate("id=>gear.get(id).name",new)
    tap(5)
    tap(13)
    assert loc('[data-kit].on').get_attribute('data-kit')=='Helmet'
    tap(2)
    assert loc('#kitSets .kitBonus').count()==1
    tap(7)
    assert loc('#kitHero').input_value()=='Bellwarden'
    tap(6)
    assert loc('#kitHero').input_value()=='Wizard' and loc('#kitSets .kitBonus').count()==1
    outfit=loc('#kitSlots').inner_text()
    tap(3)
    assert loc('#kitSlots img').count()==9
    tap(10)
    assert loc('#kitSlots').inner_text()==outfit
    tap(3)
    assert loc('#kitSlots img').count()==9
    tap(4)
    tap(12)
    tap(12)
    assert loc('[data-kit].on').get_attribute('data-kit')=='RingRight'
    tap(14)
    fit('gamepad')
    with page.expect_download() as out:
        tap(8)
    download=out.value
    assert download.suggested_filename=='Gloamdelve-Wizard-gear.txt'
    note=download.path().read_text(encoding='utf8')
    assert note.count('Four pieces')==1 and all(t in note for t in loc('#kitSlots strong').all_text_contents())
    if full:
        print("PASS all classes and armor sets", page.evaluate(FULL),flush=True)
    tap(1)
    assert loc('#kit').is_hidden()
    assert loc('#wearer').input_value()=='Wizard' and loc('#find').input_value()=='Lampstaff'
    assert not errors,errors
    print("PASS",width,height,"outfits, details, controller, drafts, gear note, resolution",flush=True)


def main():
    cmd=argparse.ArgumentParser()
    cmd.add_argument("file",nargs="?",type=Path,default=ROOT/"Dist/Gloamdelve 2.0/FIELD_GUIDE.html")
    cmd.add_argument("--sizes",default="1920x1080,1280x720,1024x768,820x1180,390x844,360x800")
    cmd.add_argument("--full",action="store_true")
    args=cmd.parse_args()
    with sync_playwright() as play:
        browser=play.chromium.launch(headless=True,executable_path=str(CHROME) if CHROME.exists() else None,
                                    args=["--disable-gpu","--disable-background-networking"])
        try:
            for i,pair in enumerate(args.sizes.split(",")):
                w,h=map(int,pair.split("x"))
                context=browser.new_context(offline=True,viewport={"width":w,"height":h})
                try:
                    exercise(context.new_page(),args.file.resolve(strict=True),w,h,args.full and i==0)
                finally:
                    context.close()
        finally:
            browser.close()


if __name__=="__main__":
    main()
