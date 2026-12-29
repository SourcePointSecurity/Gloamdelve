"""Check the released local pages with an isolated, offline browser.

    python Tools/test_vigil_atlas.py Saved/AtlasQA/ATLAS.html --field Docs/FIELD_GUIDE.html

Browser events use an explicitly simulated Xbox device in a test context.
No input from attached hardware is read.
"""
from argparse import ArgumentParser
from pathlib import Path
from urllib.parse import unquote

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
CHROME = Path("C:/Program Files/Google/Chrome/Application/chrome.exe")
SIMULATED = """
const pad = {connected:true, mapping:'standard', axes:[0,0,0,0],
             buttons:Array.from({length:17},()=>({pressed:false}))};
window.reads=0;
window.plays=0;
// Read real, local WAV metadata but intercept playback requests.
HTMLMediaElement.prototype.play=()=>{window.plays++;return Promise.resolve()};
Object.defineProperty(navigator,'getGamepads',{value:()=>{reads++;return [pad];}});
const frame=()=>new Promise(r=>requestAnimationFrame(r));
window.tapButton=async i=>{
  pad.buttons[i].pressed=true;
  await frame(); await frame();
  pad.buttons[i].pressed=false;
  await frame(); await frame();
};
"""


def fit(page, where):
    page.wait_for_function("Array.from(document.images).every(pic=>!pic.src||pic.complete)")
    failed = page.evaluate("""()=>({
        bad:[...document.images].filter(x=>x.src&&!x.naturalWidth).map(x=>x.src),
        spill:document.documentElement.scrollWidth-innerWidth,
        network:performance.getEntriesByType('resource').filter(r=>!r.name.startsWith('file:')).length
    })""")
    assert not failed["bad"] and failed["spill"] <= 1 and not failed["network"], (where, failed)


def atlas(page, source, width):
    page.goto(source.resolve().as_uri())
    fit(page,"arrivals")
    assert page.locator("#rail button").count() == 72
    assert not page.evaluate("reads")
    page.screenshot(path=str(ROOT / ("Saved/AtlasScreen_" + str(width) + ".png")), full_page=True)
    page.keyboard.press("/")
    focus = page.locator("#search")
    assert focus.evaluate("(x)=>document.activeElement===x")
    focus.fill("World Anchor")
    assert page.locator("#rail button").count() == 1
    page.keyboard.press("Control+a")
    assert focus.evaluate("(x)=>x.selectionStart===0&&x.selectionEnd===x.value.length")
    page.keyboard.press("Escape")
    assert page.locator("#rail button").count() == 72
    final = page.locator("#title").inner_text()
    assert "World Anchor" in final
    page.keyboard.press("Control+ArrowLeft")
    assert page.locator("#title").inner_text() == final
    page.keyboard.press("ArrowRight")
    assert "Drowned Halls" in page.locator("#title").inner_text()
    page.click("#material")
    fit(page,"material")
    assert page.locator("#largephoto").evaluate("(x)=>x.naturalWidth") == 1152
    page.keyboard.press("ArrowRight")
    assert page.locator("#artname").inner_text().splitlines()[0] != page.locator("#item").inner_text()
    page.keyboard.press("Escape")
    page.wait_for_function("!document.getElementById('enlarged').open")
    page.click("#pad")
    page.wait_for_function("document.getElementById('padstatus').textContent==='Xbox connected'")
    tap = lambda index: page.evaluate("index=>tapButton(index)", index)
    tap(9)
    tap(8)
    fit(page,"soundtrack")
    page.wait_for_function("document.getElementById('player').readyState===4")
    player = page.locator("#player")
    assert 68.4 < player.evaluate("(x)=>x.duration") < 68.5
    assert page.evaluate("plays===0")
    tap(11)
    assert abs(player.evaluate("(x)=>x.currentTime") - 12.038) < .01
    tap(10)
    tap(10)
    assert "Choir and hammer" in page.locator("#track").inner_text()
    assert page.evaluate("plays===0")
    tap(9)
    assert page.evaluate("plays===1")
    tap(1)
    assert player.evaluate("(x)=>!x.error && x.paused")
    assert not page.locator("#soundtrack").is_visible()
    tap(14)
    assert page.locator("#title").inner_text() == final
    tap(0)
    fit(page,"full frame")
    assert page.locator("#largephoto").evaluate("(x)=>x.naturalWidth") == 1920
    tap(7)
    fit(page,"controller close-up")
    assert page.locator("#largephoto").evaluate("(x)=>x.naturalWidth") == 1152
    tap(1)
    tap(2)
    assert page.locator("#details details:not([open])").count() == 0
    tap(3)
    assert page.locator("#rail button").count() == 36
    tap(1)
    page.click("#pad")
    checks = page.evaluate("reads")
    tap(15)
    assert page.evaluate("reads") == checks
    fit(page,"controller off")
    print("PASS", width, "atlas layout, Ctrl, focus, keyboard, simulated Xbox, original art")


def field(page, source):
    page.goto(source.resolve().as_uri())
    fit(page,"field guide")
    query = page.locator("#query")
    query.click()
    page.keyboard.type("Coralwright")
    assert page.locator("[data-hero]").count() == 1
    assert query.evaluate("(x)=>document.activeElement===x")
    page.keyboard.press("Control+a")
    assert query.evaluate("(x)=>x.selectionStart===0&&x.selectionEnd===x.value.length")
    page.keyboard.press("Control+ArrowLeft")
    assert query.evaluate("(x)=>x.selectionStart===0")
    page.keyboard.press("Escape")
    assert page.locator("[data-hero]").count() == 60
    page.keyboard.press("Tab")
    assert page.evaluate("document.activeElement.id === 'kind'")
    page.keyboard.press("Tab")
    picked = page.evaluate("document.activeElement?.dataset?.hero")
    assert picked, "Tab from search should reach the list of heroes"
    page.keyboard.press("Enter")
    fit(page,"field selection")
    print("PASS field guide Ctrl+A, Ctrl+Left, Esc, Tab and Enter. After selection, focus:",
          page.evaluate("document.activeElement?.outerHTML.slice(0,88)"))


def navigation(page, folder):
    """Each available offline page links to all the others."""
    names = {"HOW TO PLAY.html", "FIELD_GUIDE.html", "ATLAS.html"}
    if (folder/"BESTIARY.html").is_file(): names.add("BESTIARY.html")
    if not all((folder / name).is_file() for name in names):
        return
    for name in sorted(names):
        page.goto((folder / name).resolve().as_uri())
        links = page.locator("a[href]").evaluate_all("items=>items.map(el=>el.href)")
        links = {unquote(link).split('#',1)[0] for link in links}
        others = {unquote((folder / other).resolve().as_uri()) for other in names-{name}}
        assert others <= links, (name, others-links)
    print("PASS",len(names)*(len(names)-1),"local links across",len(names),"offline documents")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("page", type=Path)
    parser.add_argument("--field", type=Path)
    parser.add_argument("--sizes", default="1920x1080,1280x720,1024x768,390x844")
    args = parser.parse_args()
    errors = []
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(headless=True,
            executable_path=str(CHROME) if CHROME.exists() else None,
            args=["--disable-gpu", "--disable-background-networking"])
        try:
            for size in args.sizes.split(","):
                width, height = map(int, size.split("x"))
                context = browser.new_context(offline=True, viewport={"width":width,"height":height})
                page = context.new_page()
                page.set_default_timeout(6500)
                page.add_init_script(SIMULATED)
                page.on("pageerror",lambda e:errors.append(str(e)))
                page.on("requestfailed",lambda req:errors.append(req.url+" "+str(req.failure)))
                atlas(page,args.page,width)
                if args.field and width == 1280:
                    field(page,args.field)
                    navigation(page, args.page.parent)
                context.close()
        finally:
            browser.close()
    assert not errors, errors[:6]


if __name__ == "__main__":
    main()
