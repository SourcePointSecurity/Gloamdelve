"""Verify live combat photographs, boss tactics, region records and direct page jumps."""
from pathlib import Path
import argparse
from playwright.sync_api import sync_playwright
from test_vigil_openings import ROOT, chrome

def all_entries(page,deploy):
    for section,n in (("Enemies",193),("Regions",72)):
        page.click('[data-tab="'+section+'"]')
        result=page.evaluate("""async ([section,deploy])=>{
          const items=section==='Enemies'?db.foes:db.regions
          const errors=[]
          GuideViews.open(0)
          const urls=new Set()
          for(const [i,r] of items.entries()){
            const frame=el('zoomView').querySelector('img')
            await frame.decode()
            const details=document.querySelector('.info')
            if(frame.naturalWidth!==1920||frame.naturalHeight!==1080||
              !frame.src.endsWith('/'+r.id+'.webp')||el('frameTitle').textContent!==r.name)errors.push(r.id+' picture')
            if(deploy){
              const link=details.querySelector('a')
              const book=section==='Enemies'?'BESTIARY':'ATLAS'
              if(!link||link.getAttribute('href')!==book+'.html#'+r.id)errors.push(r.id+' link')
            }
            for(const text of (section==='Enemies'?[r.counter,r.strong,r.weak,r.part]:[r.floor,r.rooms,r.objects,r.style])){
               if(!details.textContent.includes(text))errors.push(r.id+' text '+text)
            }
            urls.add(frame.src)
            if(r.portrait){
               if(!frame.src.includes('/Portraits/'))errors.push(r.id+' missing portrait')
               browsePad('Y',1)
               const shot=el('zoomView').querySelector('img')
               await shot.decode()
               if(shot.naturalWidth!==1920||shot.naturalHeight!==1080||!shot.src.endsWith('/Encounters/'+r.id+'.webp'))errors.push(r.id+' action')
               browsePad('Y',1)
            }
            browsePad('RB',1)
          }
          if(el('frameTitle').textContent!==items[0].name)errors.push('wrap')
          browsePad('LB',1)
          browsePad('B',1)
          if(!all('.entry')[items.length-1].querySelector('.padFocus'))errors.push('restore focus')
          return {seen:urls.size,errors}
        }""",[section,deploy])
        assert result=={"seen":n,"errors":[]},result
        print("PASS",n,section,"HD, details, page targets, wrap and restored selection",flush=True)

def layout(page, deploy):
    for w,h in [(1920,1080),(1280,720),(1024,768),(768,1024),(390,844),(360,800)]:
        page.set_viewport_size({"width":w,"height":h})
        for tab,name in (("Enemies","Hook Marshal"),("Enemies","Wick Angler"),("Regions","Thunderhead")):
            page.click('[data-tab="'+tab+'"]')
            page.fill('#find',name)
            assert page.locator('.entry').count()==1,(tab,name)
            page.evaluate("()=>browsePad('A',1)")
            page.wait_for_function("el('zoomView').querySelector('img').naturalWidth===1920")
            assert name in page.locator('#frameTitle').inner_text()
            assert page.locator('.jump').count()==int(deploy)
            for n in range(2):
                spill=page.evaluate("""()=>all('body,.museum,.plate,.plateNav,.plateHead,.info,#encounter').filter(t=>t.scrollWidth>t.clientWidth+1).map(t=>t.className)""")
                assert not spill,(w,h,name,spill)
                if n==0:
                    page.screenshot(path=str(ROOT/f"Saved/Encounter_{tab}_{name.replace(chr(32),chr(95))}_{w}.png"))
                    page.evaluate("()=>browsePad('A',1)")
                    assert not page.locator('#encounter .info').is_visible()
            page.evaluate("()=>browsePad('B',1)")
            assert not page.locator('#encounter').is_visible()
        print("PASS",w,h,"picture, details, enlarge, return",flush=True)


def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("guide",nargs="?",type=Path,default=ROOT/"Dist/Gloamdelve 2.0/FIELD_GUIDE.html")
    args=parser.parse_args()
    errors=[]
    deploy=(args.guide.parent/'BESTIARY.html').exists()
    with sync_playwright() as pw:
        browser=pw.chromium.launch(headless=True,args=['--disable-gpu'],executable_path=str(chrome) if chrome.exists() else None)
        page=browser.new_page()
        page.on("pageerror",lambda exc:errors.append(str(exc)))
        page.on("requestfailed",lambda r:errors.append(r.url) if r.failure!="net::ERR_ABORTED" else None)
        page.set_default_timeout(6500)
        page.goto(args.guide.resolve().as_uri())
        try:
            all_entries(page,deploy)
            layout(page,deploy)
        finally:
            browser.close()
            if errors:print(errors[:4])
    assert not errors,errors[:5]


if __name__=="__main__":
    main()
