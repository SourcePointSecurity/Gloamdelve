from pathlib import Path
import argparse
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[1]
chrome=Path("C:/Program Files/Google/Chrome/Application/chrome.exe")
def verify(width,height,full=False,guide=ROOT/"Docs/FIELD_GUIDE.html"):
    errors=[]
    with sync_playwright() as playwright:
        browser=playwright.chromium.launch(headless=True,args=["--disable-gpu"],executable_path=str(chrome) if chrome.exists() else None)
        page=browser.new_page(viewport={'width':width,'height':height})
        page.on("pageerror",lambda e:errors.append(str(e)))
        page.on("requestfailed",lambda req:errors.append(req.url+" "+str(req.failure)))
        page.goto(guide.resolve().as_uri())
        def fit(label):
            page.evaluate("()=>{for(const im of document.images) im.loading='eager'}")
            page.wait_for_function("Array.from(document.images).every(im=>im.complete)")
            bad=page.evaluate("""()=>({bad:[...document.images].filter(x=>!x.naturalWidth).map(x=>x.src),spill:document.documentElement.scrollWidth>innerWidth+1})""")
            assert not bad['bad'] and not bad['spill'],(label,bad)
        fit("initial")
        page.screenshot(path=str(ROOT/f"Saved/Guide_{width}.png"),full_page=True)
        assert page.locator("[data-hero]").count()==60
        page.fill("#query","Coralwright")
        assert page.locator("[data-hero]").count()==1
        page.click('[data-hero="Coralwright"]')
        assert page.title().startswith("Gloamdelve")
        page.fill("#query","")
        assert page.locator('[data-hero]').count()==60
        if full:
            for h in page.locator("[data-hero]").all():
                who=h.get_attribute("data-hero")
                h.click();fit(who)
                assert page.locator("[data-skill]").count()==8
                page.click("[data-pose]");fit(who+" action")
                page.click("[data-pose]")
        for i in range(8):
            page.locator(f'[data-skill="{i}"]').click()
            assert page.locator('#skill h2').inner_text()==page.locator(f'[data-skill="{i}"] b').inner_text()
            assert page.locator("#skill section").count()==2
        fit("skills")
        assert page.locator("#skill .talent-art").count()==2
        page.click("#skill summary")
        assert "40" in page.locator(".crest-notes").inner_text()
        fit("crests")
        page.click('[data-sub="Masteries"]')
        assert page.locator("#study .row").count()==21
        fit("masteries")
        assert page.locator("#study .talent-art").count()==3
        page.click('[data-sub="Crossroads"]')
        assert page.locator("#study section").count()==3
        fit("crossroads")
        page.click('[data-sub="Second calling"]')
        assert page.locator("#secondHero option").count()==59
        assert not page.locator('#secondHero option[value="Coralwright"]').count()
        page.select_option("#secondHero", "Harrier")
        fit("pair seal")
        assert page.locator("#pairing img").get_attribute("src").split("/")[-1].split(".")[0]=="T_Icon_Calling_CoralwrightHarrier"
        assert page.locator("#bindings select").count()==3
        assert page.locator("#bindings option").count()==21
        initial=["1","2","3"]
        values=lambda:page.locator("#bindings select").evaluate_all("s=>s.map(x=>x.value)")
        assert values()==initial
        page.select_option("#choice1","1")
        assert values()==["2","1","3"]
        page.select_option("#choice2","6")
        assert values()==["2","1","6"]
        assert page.locator('#choice1 option[value="7"]').is_disabled()
        page.select_option("#choice1","6")
        assert values()==["2","6","1"]
        page.select_option("#choice1","7")
        assert values()==["2","7","1"]
        assert page.url.endswith('#Coralwright/Harrier/2/7/1')
        page.reload()
        fit("stored plan")
        assert values()==["2","7","1"]
        with page.expect_download() as export:
            page.click('#savePlan')
        download=export.value
        assert download.suggested_filename=="Gloamdelve-Coralwright-Harrier.txt"
        note=download.path().read_text(encoding="utf8")
        assert all(x in note for x in ("X   Reel Snare","Y   Barb Rain","RB   Fan Volley","Reef Bolt")),note
        for _ in range(25 if full else 3):
            before=page.locator("#secondHero").input_value()
            page.click("#reroll")
            assert page.locator("#secondHero").input_value() not in (before,"Coralwright")
            new=values()
            assert len(set(new))==3 and sum(int(z)>5 for z in new)<=1
            fit("rolled plan")
        if full:
            # Enumerate all 210 possible button orders for each pair and reject two great skills.
            stats=page.evaluate("""() => {
              let valid=0,invalid=0
              for (const r of db.pairs){
                if(!r.title||!r.knot||allowed(r.first,r.second,[1,1,3])||allowed(r.first,r.second,[0,1,2]))throw Error('Invalid pair '+r.icon)
                for(let x=1;x<8;x++)for(let y=1;y<8;y++)for(let z=1;z<8;z++){
                  if (x===y||y===z||x===z)continue
                  const w=allowed(r.first,r.second,[x,y,z])
                  if(w!==([x,y,z].filter(k=>k>=6).length<=1))throw Error('Path rule drift')
                  if(w)valid++;else invalid++
                }
              }
              return [valid,invalid]
            }""")
            assert stats==[3540*180,3540*30],stats
            print("PASS second callings",stats[0],"button orders permitted,",stats[1],"rejected")
        page.select_option("#secondHero","Bellwarden")
        fit("final plan")
        page.locator("#study").screenshot(path=str(ROOT/f"Saved/GuidePlan_{width}.png"))
        page.click('[data-sub="Skills"]')
        for title,n in [('Equipment',1720),('Reactions',45),('Enemies',193),('Regions',72)]:
            page.click('[data-tab="'+title+'"]')
            assert page.locator('#matches').inner_text().replace(',','').startswith(str(n))
            fit(title)
            if title=='Equipment':
                page.select_option("#slot","Weapon")
                assert page.locator('#matches').inner_text().startswith('535 ')
                page.select_option("#wearer","Wizard")
                page.fill("#find","Lampstaff")
                assert page.locator('.entry').count()==1
                page.click('.entry summary')
                assert page.locator('.entry .numbers').inner_text()
                assert 'Wizard' in page.locator('.entry details').inner_text()
                assert 'Hard +15%' in page.locator('.entry details').inner_text()
                page.select_option('#matchType','Point')
                assert page.locator('.entry').count()==0
                page.select_option('#matchType','Weight')
                assert page.locator('.entry').count()==1
                fit('base item')
                page.select_option('#slot','Offhand')
                page.fill('#find','Ember Cage')
                assert page.locator('.entry').count()==1
                page.click('.entry summary')
                assert 'scorch' in page.locator('.entry details').inner_text()
                page.fill('#find','')
                page.select_option('#wearer','')
                page.select_option('#slot','Chest')
                assert page.locator('#matches').inner_text().startswith('167 ')
                page.fill('#find','Calypso Plate')
                assert page.locator('.entry').count()==1
                page.click('.entry summary')
                assert 'Four pieces' in page.locator('.entry details').inner_text()
                fit('armour')
                page.fill('#find','')
                page.select_option("#wearer","")
                page.select_option("#slot","")
            if title=='Enemies':
                for hide,nmatch in [('Hard',88),('Soft',57),('Wrapped',48)]:
                    page.select_option("#matchType",hide)
                    assert page.locator('#matches').inner_text().startswith(f'{nmatch} ')
                    assert '+15%' in page.locator('.entry .numbers').first.inner_text()
                page.select_option("#matchType","")
                page.select_option("#filter","1")
                assert page.locator('#matches').inner_text().startswith('96 ')
                page.select_option("#filter","")
            if page.locator(".more").count():page.locator(".more").click()
            fit(title+' page two')
        page.click('[data-tab="Classes"]')
        assert page.locator('h1').inner_text()=="Coralwright"
        fit("return")
        # Verify the standard browser gamepad mapping without touching the player's device.
        page.add_init_script("""window.testButtons=Array.from({length:17},()=>({pressed:false}))
            Object.defineProperty(navigator,"getGamepads",{value:()=>[{connected:true,mapping:"standard",buttons:testButtons,axes:[0,0,0,0]}]})""")
        page.goto(guide.resolve().as_uri())
        page.reload()
        page.bring_to_front()
        page.click('#padToggle')
        page.wait_for_function("document.querySelector('#padStatus').textContent==='Xbox connected'",timeout=4500)
        def press(n):
            page.evaluate("""async n=>{
              let frame=()=>new Promise(r=>requestAnimationFrame(r))
              testButtons[n].pressed=true
              await frame();await frame()
              testButtons[n].pressed=false
              await frame();await frame()
            }""",n)
        press(5)
        assert page.locator("h1").inner_text()=="Bellwarden"
        press(7)
        assert page.locator("[data-skill].on").get_attribute("data-skill")=="1"
        press(4)
        assert page.locator("h1").inner_text()=="Wizard"
        assert page.locator("[data-skill].on").get_attribute("data-skill")=="1"
        press(0)
        assert page.locator('#skill details[open]').count()==1
        press(1)
        assert page.locator('#skill details[open]').count()==0
        press(14)
        assert page.locator('#secondHero').count()==1
        first=page.locator('#secondHero').input_value()
        press(7)
        assert page.locator('#secondHero').input_value()!=first
        press(0)
        previous=page.locator('#choice0').input_value()
        press(7)
        assert page.locator('#choice0').input_value()!=previous
        press(2)
        assert "new class" in page.locator("#planHelp").inner_text()
        press(1)
        press(3)
        assert page.locator("#slot").count()==1
        press(5)
        assert page.locator("#slot").input_value()=="Weapon"
        press(10)
        assert page.locator("#matchType").input_value()=="Weight"
        press(13);press(0)
        assert page.locator('.entry details[open]').count()==1
        press(8)
        assert page.locator("h1").inner_text()=="Wizard"
        fit("controller help")
        press(9)
        assert not page.locator("#padPanel").is_visible()
        press(5)
        assert page.locator("h1").inner_text()=="Wizard"
        print("PASS",width,"Xbox controls, planning, swaps, inspection, off switch")
        browser.close()
    assert not errors,errors
    print("PASS",width,height,"all tabs, filters, restored highlight, skill changes and image layout")
if __name__=='__main__':
    arg=argparse.ArgumentParser()
    arg.add_argument('--full',action='store_true')
    arg.add_argument('--guide',type=Path,default=ROOT/"Docs/FIELD_GUIDE.html")
    opt=arg.parse_args()
    for size in [(1600,900),(390,844),(1024,768)]:
        verify(*size,opt.full and size[0]==1600,opt.guide)
