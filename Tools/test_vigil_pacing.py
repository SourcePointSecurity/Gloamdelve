"""Render and verify the offline test report. No real controller input."""
from test_vigil_atlas import ROOT,CHROME,SIMULATED,sync_playwright


def exercise(page,width,height):
    errors=[]
    page.on("pageerror",lambda e:errors.append(str(e)))
    page.on("request",lambda r:errors.append(r.url) if not r.url.startswith("file:") else None)
    page.set_default_timeout(5000)
    page.add_init_script(SIMULATED)
    page.goto((ROOT/"Docs/LOOT_2_0.html").as_uri())
    page.wait_for_function("window.reads >= 3")
    assert page.locator("#classes option").count()==61 and page.locator("#chart button").count()==10
    tap=lambda i:page.evaluate("i=>window.tapButton(i)",i)
    def selected(hero,row):
        assert page.evaluate("[active,index]")==[hero,row]
        assert page.locator("#chart [aria-pressed=true]").count()==1
        assert page.locator("#legend span").count()==7
        widths=page.evaluate("""[document.documentElement.scrollWidth-innerWidth,
            ...Array.from(document.querySelectorAll('.ribbon,.kpis div,button.row,.legend span,h1,h2'),
                          e=>e.scrollWidth-e.clientWidth)]""")
        assert max(widths)<=1,(width,hero,row,widths)
        assert not errors,errors
    selected(0,0)
    tap(5)
    tap(12)
    selected(1,9)
    tap(0)
    assert page.evaluate("document.getElementById('band').getBoundingClientRect().top<innerHeight")
    tap(1)
    assert page.evaluate("scrollY===0")
    page.keyboard.press("ArrowDown")
    page.keyboard.press("q")
    selected(0,0)
    page.locator(".row").last.click()
    assert "19.1" in page.locator(".row").last.inner_text() and "4.9%" in page.locator("#legend span").last.inner_text()
    page.locator("#classes").select_option(label="Wizard")
    page.wait_for_function("document.getElementById('hero').naturalWidth>=1080")
    page.screenshot(path=str(ROOT/f"Saved/Loot_{width}.png"),full_page=True)
    if width==1920:
        for i in range(1,61):
            page.locator("#classes").select_option(value=str(i))
            page.wait_for_function("document.getElementById('hero').complete && document.getElementById('hero').naturalWidth>=1080")
            for n in range(10):
                assert page.evaluate("""i=>{select(i);const r=data[active].rows[i];return $('band').textContent.includes(r[0]+'–'+r[1])&&
                $('legend').lastChild.textContent==='Abyssal'+pct(r[15])&&
                $('stats').querySelector('strong').textContent===fmt(r[4])}""",n)
            selected(i,9)
    else:
        selected(page.evaluate("active"),9)
    print("PASS",width,height,"class comparison, controller and keyboard, loot detail, portrait, menu fit")


with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=str(CHROME),headless=True,args=["--disable-gpu","--disable-background-networking"])
    for w,h in [(1920,1080),(1280,720),(768,1024),(390,844),(320,568)]:
        p=browser.new_page(viewport={"width":w,"height":h},offline=True)
        exercise(p,w,h)
        p.close()
    browser.close()
