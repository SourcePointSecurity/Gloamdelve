// node Tools/test_vigil_manual.js "Saved/GuidePreview/HOW TO PLAY.html" [--static]
// Uses isolated local Playwright contexts, no user browser, keyboard or gamepad.
"use strict";
const fs = require("node:fs"), path = require("node:path"), vm = require("node:vm");
const {execFileSync} = require("node:child_process");
const assert = require("node:assert/strict");
const source = path.resolve(process.argv[2] || path.join(__dirname,"../Dist/Gloamdelve 2.0/HOW TO PLAY.html"));
const html = fs.readFileSync(source,"utf8");
const root = [path.resolve(__dirname, "../.."),path.resolve(__dirname,".."),process.cwd()]
  .find(base=>fs.existsSync(path.join(base,"Tools","test_vigil_atlas.py")));
assert(root, "Expected the local Tools/test_vigil_atlas.py helper");
const script = html.match(/<script>([\s\S]*?)<\/script>/);
assert(script, "Missing manual script");
new vm.Script(script[1],{filename:"HOW TO PLAY.html"});
const fragments = [...html.matchAll(/<h2 id="([^"]+)"/g)].map(m=>m[1]);
const contents = html.match(/<div id="chapters">([\s\S]*?)<\/div>/);
assert(contents && fragments.length);
assert.deepEqual([...contents[1].matchAll(/href="#([^"]+)"/g)].map(m=>m[1]),["p0",...fragments]);
assert.equal(new Set(fragments).size,fragments.length);
assert(!/\b(?:src|href)="(?:https?:|\/\/)|\bfetch\(|\burl\(/i.test(html));
for(const target of ["FIELD_GUIDE.html","BESTIARY.html","ATLAS.html"]) {
  assert(html.split('href="'+target+'"').length>=3,"Missing header or inline link to " + target);
}
const run = String.raw`
from pathlib import Path
import sys
sys.path.insert(0, str(Path.cwd() / "Tools"))
from test_vigil_atlas import CHROME, SIMULATED, sync_playwright

source = Path(sys.argv[1]).resolve(strict=True)
expected = {"ATLAS.html", "FIELD_GUIDE.html", "BESTIARY.html", "WHAT%27S%20NEW.html"}

def exercise(page, w, h):
    mobile = w <= 940
    errors = []
    page.on("pageerror", lambda err: errors.append(str(err)))
    page.on("request", lambda req: errors.append(req.url) if not req.url.startswith("file:") else None)
    page.set_default_timeout(5000)
    page.add_init_script(SIMULATED)
    page.goto(source.as_uri())
    page.wait_for_function("document.querySelector('#chapters a[aria-current=location]') !== null")
    loc = page.locator
    press = page.keyboard.press
    query = loc("#search")
    menu = loc("#contents")
    nav = loc("#chapters a")

    def focused(item):
        assert item.evaluate("el=>el===document.activeElement"), (w,item,page.evaluate("document.activeElement.outerHTML.slice(0,100)"))

    def fit(step):
        overflow = page.evaluate("""() => {
          const selectors = 'body,header,.layout,.brand,.guides,.contents,#chapters,#chapters a,main,section,.wide,table,th,td,kbd,h1,h2,p,li';
          const bad = Array.from(document.querySelectorAll(selectors)).filter(el => !(innerWidth <= 660 && el.closest("thead")) && el.clientWidth && el.scrollWidth > el.clientWidth + 2)
            .map(el=>[el.id||el.tagName,el.textContent.trim().slice(0,28),el.scrollWidth,el.clientWidth]);
          return [document.documentElement.scrollWidth - innerWidth, bad.slice(0,6)];
        }""")
        assert overflow[0] <= 1 and not overflow[1], (w,step,overflow)
        assert loc("#chapters [aria-current=location]").count() == 1
        assert not errors, errors

    def jump(href):
        page.wait_for_function("id => location.hash===id && document.activeElement===document.querySelector(id)", arg=href)
        assert menu.evaluate("e=>e.open") == (not mobile)
        box = loc(href).bounding_box()
        assert box is not None and -1 <= box["y"] < h, (w,href,box)
        if mobile:
            sticky = loc(".contents").bounding_box()
            assert box["y"] >= sticky["y"] + sticky["height"] - 1, (w,href,sticky,box)

    def shortcut():
        press("/")
        focused(query)
        assert menu.evaluate("e=>e.open")

    # Cross-check the DOM, so added chapters and rows do not need a new fixture.
    headings = loc("main h2").evaluate_all("els=>els.map(e=>['#'+e.id,e.textContent.trim()])")
    topics = nav.evaluate_all("els=>els.map(e=>[e.hash,e.textContent.trim()])")
    assert loc("h1").inner_text() == "Gloamdelve"
    assert headings and topics[1:] == headings and topics[0][0] == "#p0", (w,headings,topics)
    assert len({t[0] for t in topics}) == len(topics) == loc("main section").count()
    for section in ("Your heroes are saved", "Elemental reactions", "Testing a controller"):
        assert section in {t[1] for t in headings}, section
    for selector in (".guides a", "main a"):
        links = set(loc(selector).evaluate_all("els=>els.map(e=>e.getAttribute('href'))"))
        assert expected <= links, (selector,links)
    assert loc(".controls thead th").all_text_contents() == ["Controller","Does","Keyboard"]
    cases = loc(".controls tbody tr").evaluate_all("""rows=>rows.map(row=>({
       pad:[...row.cells[0].querySelectorAll('kbd.pad')].map(el=>el.textContent),
       action:row.cells[1].textContent, keys:[...row.cells[2].querySelectorAll('kbd.key')].map(el=>el.textContent)
    }))""")
    for pad,action,key in [("RT","Basic attack","Left click"),("RB","reaction guide","E"),("Menu","Pause","Esc"),
                           ("L3","Find gear","H"),("B","Slipstep","Space"),("R3","Lock on","T")]:
        assert any(pad in row["pad"] and action in row["action"] and key in row["keys"] for row in cases), (pad,action,key)
    for key in "ABXY":
        assert loc(".controls .face-"+key).first.inner_text() == key
    assert menu.evaluate("e=>e.open") == (not mobile)
    fit("article")

    # Query keyboard behavior, including an empty result and keyboard-only navigation.
    shortcut()
    query.fill("unfindable__gloamdelve")
    press("Enter")
    focused(query)
    assert not loc("#chapters a:visible").count() and "No results" in loc("#matches").inner_text()
    press("Escape")
    assert query.input_value() == "" and loc("#chapters a:visible").count() == len(topics)
    press("ArrowDown"); focused(nav.first)
    press("End"); focused(nav.last)
    press("Home"); focused(nav.first)
    press("ArrowUp"); focused(query)
    query.fill("Lost heroes")
    press("Control+a")
    assert query.evaluate("e=>[e.selectionStart,e.selectionEnd]") == [0,len("Lost heroes")]
    press("End"); press("Control+ArrowLeft")
    assert 0 < query.evaluate("e=>e.selectionStart") < len("Lost heroes")
    hits = loc("#chapters a:visible")
    assert "Your heroes are saved" in hits.all_text_contents()
    destination = hits.first.get_attribute("href")
    fit("filter")
    press("Enter")
    jump(destination)

    shortcut()
    query.fill("reactions")
    destination = hits.first.get_attribute("href")
    assert "Elemental reactions" in hits.all_text_contents()
    press("Tab"); focused(hits.first)
    press("Enter"); jump(destination)
    fit("jump")

    shortcut()
    press("Escape"); focused(query)
    assert query.input_value() == ""
    press("Escape"); focused(loc("#contents summary"))
    if mobile:
        assert not menu.evaluate("e=>e.open")
        loc("#contents summary").click()
    pointer_target = dict((title,href) for href,title in headings)["Testing a controller"]
    loc('#chapters a[href="'+pointer_target+'"]').click()
    jump(pointer_target)
    page.wait_for_function("target=>document.querySelector('#chapters [aria-current=location]').hash===target",arg=pointer_target)
    assert loc(".contents").evaluate("el=>getComputedStyle(el).position") == "sticky"
    assert loc("#here").text_content() == "Testing a controller"
    fit("pointer")
    assert page.evaluate("reads===0 && plays===0")
    page.emulate_media(media="print")
    assert loc(".contents").is_hidden() and loc(".guides").is_hidden()
    assert loc(".controls thead").is_visible() and loc("main h2:visible").count()==len(headings)
    assert not errors, errors
    print("PASS", w, h, len(topics), "topics,", len(cases), "controller rows, links, search, jumps, overflow and print",flush=True)

with sync_playwright() as play:
    browser=play.chromium.launch(headless=True,executable_path=str(CHROME) if CHROME.exists() else None,
                                args=["--disable-gpu","--disable-background-networking"])
    try:
        for w,h in ((1920,1080),(1280,720),(360,800)):
            context = browser.new_context(offline=True, viewport={"width":w,"height":h})
            try:
                exercise(context.new_page(),w,h)
            finally:
                context.close()
    finally:
        browser.close()
`;

const options = {cwd:root,windowsHide:true};
if(process.argv.includes("--static")) {
  execFileSync("python",["-B","-c","import ast,sys; ast.parse(sys.stdin.read())"],{...options,input:run});
  console.log("PASS manual anchors, local links and JS/Python syntax. No browser launched.");
} else {
  execFileSync("python",["-B","-c",run,source],{...options,stdio:"inherit"});
}
