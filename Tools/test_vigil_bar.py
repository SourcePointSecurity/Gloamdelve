"""Exercise mixed ranks, lenses, borrowed skills and Xbox controls in the offline planner."""
import argparse
from pathlib import Path
from playwright.sync_api import sync_playwright
from test_vigil_openings import ROOT, chrome, proof

# Use the rank-1 oracle with an independently selected rank-five element.
high_cases=proof.replace("s.opening", "(s.id==='HoundCall'?'Ember':s.element)")

def exercise(page):
    page.click('[data-tab="Reactions"]')
    page.select_option("#barRanks","5")
    data=page.evaluate("""() => {
       for(const h of db.heroes){
         el("reactClass").value=h.id
         el('barRanks').value="5"
         el('barRanks').dispatchEvent(new Event('change'))
       }
    }""")
    data=page.evaluate(high_cases)
    assert data["total"]==2700,data
    print("Rank 5+",data)
    for hero in ["Harrier","Thornkeeper","Stormrunner","Ashsmith"]:
        page.select_option("#reactClass",hero)
        spell,element,label={"Harrier":("Hound Call","Ember",3),"Thornkeeper":("Seed Burst","Ember",2),
           "Stormrunner":("Arc Knife","Volt",0),"Ashsmith":("Forge Blow","Ember",0)}[hero]
        cell=page.locator(f'[data-rune="{label}"]')
        assert spell in cell.inner_text() and element in cell.inner_text(),cell.inner_text()
        page.select_option("#barRanks","1")
        assert "Force" in cell.inner_text()
    page.select_option("#reactClass","Wizard")
    page.select_option("#barRanks","1")
    page.click('#editBar')
    page.select_option('#gem0','Earth')
    page.select_option('#gem1','Wind')
    page.select_option('#power1','5')
    assert page.locator("#gem5").is_disabled()
    assert page.locator("#move0").is_disabled()
    page.select_option("#move2","1")
    assert page.locator("#move1").input_value()=="2"
    assert page.locator("#power2").input_value()=="5"
    assert page.locator("#gem2").input_value()=="Wind"
    assert page.locator("#gem1").input_value()==""
    page.click("#barDone")
    assert page.locator("#barRanks").input_value()=="mix"
    page.fill("#find","Sandstorm")
    page.click('.entry summary')
    assert page.locator('.entry .chord').all_text_contents()==["RT","Y"]
    assert page.locator('.fitted').count()==2
    assert page.locator('.lens').count()==0
    page.fill("#find","")
    for cost,n in enumerate([6,24,15]):
        page.select_option("#costFilter",str(cost))
        assert page.locator('.entry').count()==n,(cost,page.locator('#matches').inner_text())
        assert page.evaluate("n=>all('.entry').every(el=>el.querySelectorAll('.lens').length===n)",cost)
    page.select_option("#costFilter","")
    page.click("#editBar")
    page.click("#barPair")
    assert page.locator("#secondHero").count()
    page.select_option("#secondHero","Harrier")
    page.select_option("#choice0","3")
    page.select_option("#choice1","6")
    page.click('[data-tab="Reactions"]')
    page.click("#editBar")
    page.click("#secondBar")
    assert [page.locator("#move"+str(i)).is_disabled() for i in range(6)]==[True]*4+[False,False]
    assert "Hound Call" in page.locator('#move1').inner_text()
    assert page.locator('#gem1').input_value()==""
    page.select_option('#power1','5')
    with page.expect_download() as out:
        page.click('#barSave')
    download=out.value
    assert download.suggested_filename=="Gloamdelve-Wizard-Harrier-skills.txt"
    note=download.path().read_text(encoding="utf-8-sig")
    assert "Hound Call" in note and "Borrowed" in note and "Earth lens" in note
    assert "Rank 5+" in note and "RT   Lamp Dart" in note
    n=page.evaluate("()=>new Set(ReactionBar.kit().filter(s=>s.hits==='1').map(s=>s.opening)).size")
    assert note.count(" → ")==n*(n-1)//2,note
    print("PASS borrowed class note, rank, fitted lens and every ready pairing")
    page.click('#barDone')
    assert 'Ember' in page.locator('[data-rune="1"]').inner_text()
    assert 'Harrier' in page.locator('#reagentBar').inner_text()
    page.click("#editBar")
    page.click("#secondBar")
    page.select_option("#move4","7")
    page.select_option("#move5","6")
    page.keyboard.press('Escape')
    assert page.locator('.barDeck button').count()==6
    assert page.locator('.barDeck button small').all_text_contents()==page.evaluate("()=>[0,2,1,3,7,6].map(i=>spellMap.get('Wizard')[i].name)")
    assert page.locator("#toolBar[open]").count()==0
    page.select_option("#reactClass","Bellwarden")
    page.select_option("#reactClass","Wizard")
    assert "Wind" in page.locator('[data-rune="2"]').inner_text()
    print("PASS upgrades follow swapped skills, correct new lens costs, second calling, great skills, separate class plans")

def layouts(page):
    for w,h in [(1920,1080),(1280,720),(1024,768),(768,1024),(390,844),(360,800)]:
        page.set_viewport_size({"width":w,"height":h})
        page.click("#editBar")
        page.wait_for_function("Array.from(document.querySelectorAll('#toolBar img')).every(i=>i.complete&&i.naturalWidth)")
        issues=page.evaluate("""()=>all('body,#toolBar,.barCell,.barDeck button,.barTop,button').filter(el=>el.scrollWidth>el.clientWidth+2).map(el=>el.outerHTML.slice(0,90))""")
        assert not issues,(w,issues[:2])
        page.evaluate("()=>el('toolBar').scrollTo(0,0)")
        page.screenshot(path=str(ROOT/f"Saved/PlanBar_{w}.png"))
        page.click("#barDone")
    print("PASS planner layout at six resolutions")

def pad(page):
    page.set_viewport_size({"width":1280,"height":720})
    page.add_init_script("""window.buttons=Array.from({length:17},()=>({pressed:false}))
        Object.defineProperty(navigator,'getGamepads',{value:()=>[{connected:true,mapping:'standard',buttons,axes:[0,0,0,0]}]})""")
    page.reload()
    page.bring_to_front()
    page.click('#padToggle')
    page.wait_for_function("el('padStatus').textContent==='Xbox connected'",timeout=5000)
    def press(*keys):
        page.evaluate("""async keys=>{
            const frame=()=>new Promise(r=>requestAnimationFrame(r))
            for(const k of keys){
              buttons[k].pressed=true;await frame();await frame()
              buttons[k].pressed=false;await frame();await frame()
            }
        }""",keys)
    press(3,3,11)
    assert page.locator('#toolBar[open]').count()==1
    press(8,5,13,7,2)
    assert page.locator('#gem0').input_value()=="Brine"
    assert page.locator('#move1').input_value()=="2"
    assert page.locator('#power1').input_value()=="5"
    press(0,10)
    assert page.locator('#costFilter').input_value()=="0"
    press(11,8,1)
    assert page.locator('#barRanks').input_value()=="1"
    assert 'Ember' in page.locator('[data-rune="0"]').inner_text()
    assert page.locator('.entry').count()==6
    press(0)
    assert page.locator('.solution[open]').count()==1
    print("PASS standard gamepad navigation, binding, lens, rank, reset, filter and inspection")

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("guide",nargs="?",type=Path,default=ROOT/"Dist/Gloamdelve 2.0/FIELD_GUIDE.html")
    args=parser.parse_args()
    errors=[]
    with sync_playwright() as pw:
        browser=pw.chromium.launch(headless=True,args=['--disable-gpu'],executable_path=str(chrome) if chrome.exists() else None)
        page=browser.new_page()
        page.set_default_timeout(4000)
        page.on("pageerror",lambda exc:errors.append(str(exc)))
        page.goto(args.guide.resolve().as_uri())
        try:
            exercise(page)
            layouts(page)
            pad(page)
        finally:
            browser.close()
            if errors: print(errors[:4])
    assert not errors
if __name__=="__main__":
    main()
