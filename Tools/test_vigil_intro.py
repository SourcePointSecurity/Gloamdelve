"""Verify the original-capture game tour with an offline Chromium profile."""
import argparse
from pathlib import Path
from urllib.parse import unquote
from test_vigil_atlas import sync_playwright, CHROME, SIMULATED, ROOT


def exercise(page,source,width,height):
    errors=[]
    page.on("pageerror",lambda e:errors.append(str(e)))
    page.on("request",lambda r:errors.append(r.url) if not r.url.startswith("file:") else None)
    page.set_default_timeout(5000)
    page.add_init_script(SIMULATED)
    page.goto(source.as_uri())
    page.locator("body.play").wait_for()
    assert page.evaluate("Array.from(document.images).every(img=>!img.src||img.complete)")
    loc=page.locator
    ids=loc("article").evaluate_all("els=>els.map(e=>e.id)")
    assert len(ids)==len(set(ids))==loc("#rail a").count() and len(ids)>=14
    assert loc("article img").evaluate_all("imgs=>imgs.every(i=>i.naturalWidth===1920 && i.naturalHeight===1080)")
    for link in loc("a[href]").evaluate_all("els=>els.map(e=>e.getAttribute('href'))"):
        path,_,target=link.partition("#")
        assert not path or (source.parent/unquote(path)).is_file(),link
        assert not target or target in ids,link

    def at(n):
        index=n%len(ids)
        assert loc("article:visible").count()==1
        assert loc("article:visible").get_attribute("id")==ids[index]
        assert loc("#rail [aria-current]").get_attribute("href")=="#"+ids[index]
        assert loc("#pos").inner_text()==f"{index+1} / {len(ids)}"
        bad=page.evaluate("""()=>{
          const el=document.querySelector('#rail [aria-current]').getBoundingClientRect();
          const rail=document.querySelector('#rail').getBoundingClientRect();
          return [innerWidth-document.documentElement.scrollWidth, el.left-rail.left,rail.right-el.right,
                  ...Array.from(document.querySelectorAll('h1,h2,.tools,.turn,article,.pad,kbd,.copy,header,header nav'),
                      e=>e.clientWidth-e.scrollWidth)];
        }""")
        assert min(bad)>=-1.,(width,ids[index],bad)
        assert not errors,errors
    press=page.keyboard.press
    tap=lambda i:page.evaluate("i=>window.tapButton(i)",i)
    at(0)
    page.screenshot(path=str(ROOT / f"Saved/Intro_{width}.png"),animations="disabled",full_page=True)
    for step in range(1,len(ids)+1):
        press("ArrowRight")
        at(step)
    press("End")
    at(-1)
    press("z")
    assert loc("#full").is_visible()
    press("ArrowRight")
    assert loc("#full img").get_attribute("src").endswith("opening.png")
    press("Escape")
    press("Home")
    loc("#rail a[href='#heroes']").click()
    hero=ids.index("heroes")
    at(hero)
    loc("article:visible a.picture").click()
    assert loc("#full").is_visible()
    loc("#close").click()
    assert loc("#full").is_hidden() and page.evaluate("reads===0")
    page.reload()
    at(hero)
    page.bring_to_front()
    loc("#pad").click()
    loc('#padstatus:text-is("Controller connected")').wait_for()
    tap(5);at(hero+1)
    tap(14);at(hero)
    tap(0)
    assert loc("#full").is_visible()
    tap(15)
    assert loc("#full img").get_attribute("src").endswith(ids[hero+1]+".png")
    tap(1)
    assert loc("#full").is_hidden()
    loc("#pad").click()
    old=page.evaluate("reads")
    tap(4);at(hero+1)
    assert old==page.evaluate("reads")
    page.emulate_media(media="print")
    assert loc("article:visible").count()==len(ids) and loc("#rail").is_hidden()
    page.emulate_media(media="screen")
    loc("#pad").click()
    loc('#padstatus:text-is("Controller connected")').wait_for()
    with page.expect_navigation():
        page.evaluate("navigator.getGamepads()[0].buttons[3].pressed=true")
    assert page.url.split("#")[0].endswith("FIELD_GUIDE.html"),page.url
    assert not errors,errors
    print("PASS",width,height,len(ids),"plates, HD, local links, zoom, keyboard, simulated Xbox, resume, print",flush=True)


def main():
    cmd=argparse.ArgumentParser()
    cmd.add_argument("file",nargs="?",type=Path,default=ROOT/"Dist/Gloamdelve 2.0/WHAT'S NEW.html")
    cmd.add_argument("--sizes",default="1920x1080,1280x720,1024x768,390x844,360x800")
    args=cmd.parse_args()
    with sync_playwright() as play:
        chrome=play.chromium.launch(headless=True,executable_path=str(CHROME) if CHROME.exists() else None,
                                  args=["--disable-gpu","--disable-background-networking"])
        try:
            for pair in args.sizes.split(","):
                w,h=map(int,pair.split("x"))
                context=chrome.new_context(offline=True,viewport={"width":w,"height":h})
                try:
                    exercise(context.new_page(),args.file.resolve(strict=True),w,h)
                finally:
                    context.close()
        finally:
            chrome.close()


if __name__=="__main__":
    main()
