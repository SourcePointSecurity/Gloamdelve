"""Export the procedural brass lantern and tonic SVG layers at game-asset density."""
from pathlib import Path
import struct
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parents[1]
chrome=Path("C:/Program Files/Google/Chrome/Application/chrome.exe")
out=ROOT/"Art"/"Export"

def frame(browser):
    name="T_Hud_Bezel"
    width=1152
    page=browser.new_page(viewport={"width":width,"height":width})
    bezel=(ROOT/"Tools"/"vigil_button.svg").read_text(encoding="utf-8-sig")
    page.set_content('<!doctype html><style>body{margin:0;background:transparent}svg{display:block}</style>'+bezel)
    raw=page.screenshot(omit_background=True,type="png")
    assert struct.unpack(">IIBB",raw[16:26])==(width,width,8,6)
    (out/(name+".png")).write_bytes(raw)
    print(name,width,width,len(raw))
    page.close()
    return name

def build():
    names=[]
    source=(ROOT/"Tools"/"vigil_lamp.svg").read_text(encoding="utf-8-sig")
    with sync_playwright() as p:
        browser=p.chromium.launch(headless=True,executable_path=str(chrome) if chrome.exists() else None)
        for layer,bottle in (("LampFrame",0),("LampOil",0),("TonicReady",1),("TonicEmpty",2)):
            name="T_Hud_"+layer
            ids=[("LampFrame","LampOil","Tonic")[i] for i in range(3) if (("LampFrame","LampOil","Tonic")[i] != ("Tonic" if bottle else layer))]
            if bottle==2:ids.append('TonicFill')
            view="0 0 24 40" if bottle else "0 0 128 232"
            w,h=(1152,1920) if bottle else (1152,2088)
            sheet=source.replace('0 0 128 232',view)
            style="html,body{margin:0;background:transparent}svg{display:block;width:100vw;height:100vh}"+','.join('#'+n for n in ids)+"{display:none}"
            page=browser.new_page(viewport={'width':w,'height':h})
            page.set_content('<!doctype html><style>'+style+'</style>'+sheet)
            raw=page.screenshot(omit_background=True,type="png")
            assert struct.unpack(">IIBB",raw[16:26])==(w,h,8,6)
            assert len(raw)>4000
            (out/(name+".png")).write_bytes(raw)
            page.close()
            print(name,w,h,len(raw))
            names.append(name)
        names.append(frame(browser))
        page=browser.new_page(viewport={'width':760,'height':352})
        # Review the composite frame and both fill amounts at display size.
        def icon(n):
            return '<img src="'+(out/("T_Hud_"+n+".png")).as_uri()+'">'
        markup=''.join('<span>'+icon('LampOil').replace('<img','<img style="clip-path:inset('+str(56+158*(1-v))+'px 0 0)"')+icon('LampFrame')+'<b>924</b></span>' for v in (1,.64,.22,0))
        review=ROOT/"Saved"/"LampPreview.html"
        review.write_text('<!doctype html><style>body{background:#262a34;display:flex;align-items:center;gap:15px;margin:40px}span{position:relative;display:grid;place-items:center;width:128px;height:232px}span img{position:absolute;width:128px;height:232px}b{position:absolute;top:123px;background:#221617cc;padding:0px 8px;color:white;font:700 22px Segoe UI}</style>'+markup+'<div style="display:flex;gap:5px">'+''.join(icon(n).replace('<img','<img width="27"') for n in ('TonicReady','TonicEmpty'))+'</div>',encoding="utf-8")
        page.goto(review.as_uri())
        page.screenshot(path=str(ROOT/"Saved"/"LampPreview.png"))
        browser.close()
    (ROOT/"Saved"/"vigil_hud.txt").write_text("\n".join(names)+"\n",encoding="ascii")

if __name__=="__main__":build()
