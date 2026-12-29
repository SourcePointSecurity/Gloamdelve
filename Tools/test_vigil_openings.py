"""Check every reaction recommendation independent of the page's optimization."""
from pathlib import Path
import argparse
from playwright.sync_api import sync_playwright

ROOT=Path(__file__).resolve().parents[1]
chrome=Path("C:/Program Files/Google/Chrome/Application/chrome.exe")
proof="""() => {
 const check=(condition,reason)=>{if(!condition)throw Error(reason)}
 let total=0,counts=[0,0,0],live=new Set()
 for(const hero of db.heroes){
   const kit=db.skills.filter(s=>s.hero===hero.id&&s.hits==='1'&&+s.level===1)
   const spells=new Map(kit.map(s=>[s.id,s]))
   el("reactClass").value=hero.id
   el("reactClass").dispatchEvent(new Event("change"))
   const entries=Array.from(document.querySelectorAll(".entry"))
   check(entries.length===45,'45 cards')
   for(const [i,pair] of db.reactions.entries()){
     const where=hero.name+' '+pair.name
     const node=entries[i]
     const slots=Array.from(node.querySelectorAll(".strike"))
     check(slots.length===2 && node.textContent.includes(pair.name)&&node.textContent.includes(pair.effect),where+' missing skill or effect')
     const types=[pair.first,pair.second].sort()
     const actual=slots.map(s=>s.dataset.element).sort()
     check(types.join('|')===actual.join('|'),where+' wrong pair')
     check(slots[0].dataset.source!==slots[1].dataset.source,where+' repeated skill')
     for(const step of slots){
       const s=spells.get(step.dataset.source)
       check(s&&step.textContent.includes(s.name)&&step.querySelector('.chord').textContent===s.button,where+' button')
       check(step.querySelector('img').src.includes('T_Spell_'+s.id+'.'),where+' skill art')
       const lens=step.querySelector('.lens')
       if(s.opening!==step.dataset.element){
         check(lens&&lens.src.includes('T_Lens_'+step.dataset.element+'.'),where+' lens')
       }else check(!lens,where+' extra lens')
     }
     const minimum=types.filter(t=>!kit.some(s=>s.opening===t)).length
     check(node.querySelectorAll('.lens').length===minimum,where+' lens count')
     counts[minimum]++
     if(minimum===0)live.add(pair.name)
     total++
   }
 }
 return {total,counts,startingPairs:live.size}
}"""
def main():
    arg=argparse.ArgumentParser()
    arg.add_argument("--guide",type=Path,default=ROOT/"Dist/Gloamdelve 2.0/FIELD_GUIDE.html")
    guide=arg.parse_args().guide
    errors=[]
    with sync_playwright() as pw:
        browser=pw.chromium.launch(headless=True,args=['--disable-gpu'],executable_path=str(chrome) if chrome.exists() else None)
        page=browser.new_page()
        page.on("pageerror",lambda exc:errors.append(str(exc)))
        page.goto(guide.resolve().as_uri())
        page.click('[data-tab="Reactions"]')
        result=page.evaluate(proof)
        assert result["total"]==2700,result
        print(result)
        page.select_option("#reactClass","Wizard")
        for w,h in [(1920,1080),(1280,720),(1024,768),(768,1024),(390,844),(360,800)]:
            page.set_viewport_size({"width":w,"height":h})
            page.fill("#find","Sandstorm")
            assert page.locator(".entry").count()==1
            page.click(".entry summary")
            assert "RT" in page.locator(".solution").inner_text()
            assert page.locator(".strike .lens").count()==2
            page.fill("#find","Flashpoint")
            page.click(".entry summary")
            assert page.locator(".solution .lens").count()==0
            assert page.locator(".strike .chord").all_text_contents()==["RT","X"]
            page.fill("#find","")
            page.evaluate("""()=>{row=-1;browsePad('X',1);browsePad('A',1)}""")
            assert page.locator('#reactClass').input_value()!="Wizard"
            assert page.locator('.solution[open]').count()==1
            page.select_option("#reactClass","Wizard")
            page.evaluate("()=>{for(const d of document.querySelectorAll('.solution'))d.open=true;scrollTo(0,0)}")
            page.wait_for_function("Array.from(document.images).every(im=>im.complete)")
            issues=page.evaluate("""()=>[...document.querySelectorAll('body,.entry,.strike,summary,.strike div,img')].filter(el=>el.scrollWidth>el.clientWidth+2||(el.tagName==='IMG'&&!el.naturalWidth)).map(el=>el.outerHTML.slice(0,150))""")
            assert not issues,(w,issues[:3])
            page.screenshot(path=str(ROOT/f"Saved/Openings_{w}.png"))
        browser.close()
    assert not errors,errors
    print("PASS two distinct damaging skills per class and pair, minimal lens use, six widths, Xbox navigation")
if __name__=="__main__":
    main()
