"""Writes the two pages that lie beside the game: HOW TO PLAY.html, made from HOW TO PLAY.md, and LICENSES.txt, gathered from the engine's folder.

  python Tools/release/make_pages.py <release folder> [engine folder]

HOW TO PLAY.md is the only text to change. Understands what that page uses: headings, paragraphs, lists, tables, bold, code.
"""
import html, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENGINE = Path.home() / "Epic Games" / "UE_5.9"

STYLE = """
:root {
  color-scheme: dark;
  --night: #091219; --panel: #101f28; --line: #283d46; --brass: #685234;
  --ink: #e3dfd5; --muted: #afbfbe; --amber: #ffd18c; --teal: #77dbc7;
}
* { box-sizing: border-box; }
[hidden] { display: none !important; }
body {
  margin: 0; color: var(--ink); background: radial-gradient(ellipse 75rem 35rem at 10% 0,#14313a,transparent),var(--night);
  font: 17px/1.64 "Segoe UI",Arial,sans-serif; overflow-wrap: anywhere;
}
a { color: var(--teal); text-underline-offset: .2em; }
a:hover { color: var(--amber); }
:focus-visible { outline: 3px solid var(--teal); outline-offset: 3px; }
.skip { position: fixed; z-index: 4; top: 8px; left: 8px; padding: 10px 18px; background: var(--night); transform: translateY(-160%); }
.skip:focus { transform: none; }
header, .layout { width: min(94%,1190px); margin-inline: auto; }
header, .brand, .guides { display: flex; align-items: center; }
header { padding: 32px 0 25px; border-bottom: 1px solid var(--brass); gap: 24px; justify-content: space-between; }
.brand { gap: 18px; }
.brand svg { color: var(--amber); width: 58px; flex-shrink: 0; }
.brand small { display: block; color: var(--teal); letter-spacing: .19em; font-size: 12px; font-weight: 650; text-transform: uppercase; }
h1, h2 { font-family: Georgia,serif; line-height: 1.18; color: var(--amber); font-weight: 500; }
h1 { font-size: clamp(2.1rem,4vw,3rem); margin: 0; letter-spacing: .015em; }
.guides { gap: 8px 20px; flex-wrap: wrap; justify-content: flex-end; }
.guides a { color: var(--ink); font-size: .9rem; font-weight: 600; text-decoration-color: var(--teal); padding: 8px 0; }
.guides a:hover { color: var(--teal); }
.layout { display: grid; grid-template-columns: 17.25rem minmax(0,1fr); gap: clamp(26px,4vw,56px); padding: 30px 0 72px; }
.contents { position: sticky; align-self: start; top: 16px; z-index: 2; min-width: 0; }
details, .wide { border: 1px solid var(--line); background: var(--panel); border-radius: 8px; }
summary { cursor: pointer; display: flex; align-items: center; gap: 12px; min-height: 52px; padding: 9px 16px; color: var(--amber); font-weight: 650; list-style: none; }
summary::-webkit-details-marker { display: none; }
summary::after { content: ""; width: 8px; height: 8px; border: solid currentColor; border-width: 0 2px 2px 0; transform: rotate(45deg); flex-shrink: 0; margin: -4px 3px 0 auto; }
details[open] summary::after { transform: rotate(225deg); margin-top: 4px; }
#here { display: none; }
#find { padding: 0 12px; }
#search { width: 100%; padding: 9px 11px; font: inherit; font-size: 1rem; background: var(--night); color: var(--ink); border: 1px solid #46616b; border-radius: 5px; }
#search::placeholder { color: var(--muted); }
#matches { display: block; min-height: 28px; padding: 4px; font-size: .82rem; color: var(--muted); }
#chapters { max-height: calc(100vh - 190px); max-height: max(7rem,100dvh - 190px); overflow-y: auto; padding: 0 8px 8px; scrollbar-width: thin; }
#chapters a { display: flex; align-items: baseline; gap: 9px; padding: 6px 8px; border-left: 3px solid transparent; color: var(--ink); font-size: .93rem; line-height: 1.35; text-decoration: none; }
#chapters a::before { content: attr(data-n); flex: none; font: .78rem Consolas,monospace; color: var(--muted); }
#chapters a:hover { background: #1a313c; }
#chapters a[aria-current] { color: var(--amber); font-weight: 650; background: #2c302f; border-color: currentColor; }
#chapters a:focus-visible { outline-offset: -2px; }
main { min-width: 0; }
[id^="p"] { scroll-margin-top: 26px; }
h2 { display: flex; gap: .65em; align-items: baseline; margin: 2.8rem 0 1rem; font-size: clamp(1.6rem,3.3vw,2rem); padding-bottom: .4em; border-bottom: 1px solid var(--brass); }
h2::before { content: attr(data-n); color: var(--teal); font: 600 .95rem Consolas,monospace; }
p { margin: 0 0 1em; }
#p0 > p:first-child { color: var(--amber); font-size: 1.1rem; }
li { margin-bottom: .6em; }
li::marker { color: var(--teal); }
ul, ol { padding-left: 1.4em; }
b { color: #fff0d1; }
code { background: #1c303b; padding: 2px 6px; border-radius: 4px; font: .92em Consolas,monospace; }
kbd { display: inline-block; vertical-align: baseline; border: 1px solid #506875; border-bottom-width: 3px; border-radius: .35em; background: #12232b; color: #f5ebd5; font: bold .89em/1.35 "Segoe UI",sans-serif; min-width: 1.8em; padding: .08em .38em; margin-block: .05em; text-align: center; }
.pad { border-radius: 1em; border-color: #488277; color: var(--teal); }
.face-A { color: #9deb9e; } .face-B { color: #ff9892; } .face-X { color: #9acbff; } .face-Y { color: #ffe482; }
.pad[class*="face-"] { border-color: currentColor; }
.wide { margin: 1.4rem 0; }
table { width: 100%; border-collapse: collapse; font-size: 1rem; line-height: 1.48; }
th, td { text-align: left; vertical-align: top; padding: .69em .82em; }
thead th { color: var(--amber); font-weight: 650; border-bottom: 1px solid var(--brass); }
tbody th { color: #f3ead6; font-weight: 600; }
tbody tr:nth-child(odd) { background: #0d1a23; }
tbody tr + tr { border-top: 1px solid var(--line); }
.controls th:first-child { width: 25%; }
.controls th:last-child { width: 20%; }
.controls tbody th { font-weight: 400; }
@media screen and (max-width: 940px) {
  header { flex-direction: column; gap: 8px; padding: 24px 0 12px; }
  .guides { justify-content: center; }
  .layout { display: block; padding-top: 12px; }
  .contents { top: 0; padding: 6px 0; margin-bottom: 18px; background: var(--night); }
  details { position: relative; }
  #here { display: block; font-size: .85rem; font-weight: 400; color: var(--muted); white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
  .drawer { position: absolute; inset: 100% -1px auto; background: var(--panel); border: 1px solid var(--line); box-shadow: 0 10px 18px #0007; padding-top: 10px; border-radius: 0 0 8px 8px; }
  #chapters { max-height: min(56vh,25rem); max-height: min(25rem,56dvh,max(5rem,100dvh - 184px)); }
  #chapters a { min-height: 44px; padding-block: 12px; }
  [id^="p"], main a { scroll-margin-top: 80px; }
}
@media screen and (max-width: 660px) {
  header, .layout { width: 91%; }
  .brand svg { width: 43px; }
  .guides { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
  .guides a { text-align: center; line-height: 1.4; font-size: .85rem; text-wrap: balance; }
  body { font-size: 16px; }
  table, tbody, th, td { display: block; }
  thead { position: absolute; width: 1px; height: 1px; overflow: hidden; clip-path: inset(50%); }
  tbody tr { display: grid; grid-template-columns: repeat(2,minmax(0,1fr)); gap: 10px 14px; padding: 15px; }
  tbody th, tbody td { grid-column: 1/-1; padding: 0; }
  .controls th:first-child { width: auto; grid-column: 1; }
  .controls td:first-of-type { grid-row: 1; font-weight: 600; }
  .controls td:last-child { grid-column: 2; }
  td::before, tbody th::before { content: attr(data-label); display: block; color: var(--teal); font-size: .8rem; font-weight: 600; margin-bottom: 2px; }
  .controls td:first-of-type::before { content: none; }
}
@media screen and (max-height: 355px) {
  .contents { position: static; }
  .drawer { position: static; }
  #chapters { max-height: none; }
}
@media print {
  :root { color-scheme: light; }
  * { background: none !important; color: #111 !important; border-color: #aaa !important; }
  body, table { font: 10.5pt/1.4 "Segoe UI",sans-serif; }
  .wide { border: 0; }
  header, .layout { display: block; padding: 0; width: 100%; }
  .contents, .skip, .guides, .brand svg { display: none; }
  h1 { font-size: 24pt; } h2 { margin-top: 18pt; font-size: 16pt; break-after: avoid; }
  tr, li { break-inside: avoid; }
  th, td { padding: 4pt; }
  kbd { border-width: 1px; }
}
""".strip()

SCRIPT = r"""
(() => {
  const byId = id => document.getElementById(id);
  const menu = byId("contents"), query = byId("search"), list = byId("chapters");
  const narrow = matchMedia("(max-width: 940px)");
  const clean = text => text.trim().toLowerCase().replace(/\s+/g," ");
  const items = Array.from(list.querySelectorAll("a"), link => {
    const target = byId(link.hash.slice(1));
    return {link, target, text: clean(link.textContent + " " + Array.from(target.closest("section").querySelectorAll("p,li,th,td"), node => node.textContent).join(" "))};
  });
  const visible = () => items.filter(item => !item.link.hidden);
  const filter = () => {
    const terms = clean(query.value).split(" ");
    for (const item of items) item.link.hidden = !terms.every(word => item.text.includes(word));
    const n = visible().length;
    byId("matches").textContent = n ? n + (n === 1 ? " topic" : " topics") : "No results. Try another word.";
    list.scrollTop = 0;
  };
  const focusSearch = () => {
    menu.open = true;
    query.focus();
    query.select();
  };
  byId("find").hidden = false;
  query.addEventListener("input", filter);
  query.addEventListener("keydown", event => {
    if (!["ArrowDown","ArrowUp","Enter"].includes(event.key)) return;
    event.preventDefault();
    const hits = visible();
    if (!hits.length) return;
    if (event.key === "Enter") hits[0].link.click();
    else hits[event.key === "ArrowUp" ? hits.length-1 : 0].link.focus();
  });
  list.addEventListener("keydown", event => {
    if (event.ctrlKey || event.altKey || event.metaKey || event.shiftKey) return;
    if (!["ArrowDown","ArrowUp","Home","End"].includes(event.key)) return;
    const links = visible().map(item => item.link);
    const at = links.indexOf(event.target);
    if (at < 0) return;
    event.preventDefault();
    if (event.key === "Home") links[0].focus();
    if (event.key === "End") links[links.length - 1].focus();
    if (event.key === "ArrowUp") (links[at - 1] || query).focus();
    if (event.key === "ArrowDown") (links[at + 1] || links[at]).focus();
  });
  document.addEventListener("keydown", event => {
    if (event.ctrlKey || event.altKey || event.metaKey || event.isComposing) return;
    if (event.key === "/" && event.target !== query) {
      event.preventDefault();
      focusSearch();
    } else if (event.key === "Escape" && menu.open && (narrow.matches || menu.contains(event.target))) {
      event.preventDefault();
      if (query.value) { query.value = ""; filter(); query.focus(); }
      else { if (narrow.matches) menu.open = false; menu.querySelector("summary").focus(); }
    }
  });
  list.addEventListener("click", event => {
    const link = event.target.closest("a");
    if (!link || event.ctrlKey || event.metaKey || event.shiftKey || event.altKey) return;
    if (narrow.matches) menu.open = false;
    byId(link.hash.slice(1)).focus({preventScroll:true});
  });
  document.addEventListener("click", event => {
    if (narrow.matches && menu.open && !menu.contains(event.target)) menu.open = false;
  });
  document.addEventListener("focusin", event => {
    if (narrow.matches && menu.open && !menu.contains(event.target)) menu.open = false;
  });

  let active, scheduled = false;
  const update = () => {
    scheduled = false;
    const edge = narrow.matches ? 98 : 52;
    let item = items[0];
    for (const entry of items) if (entry.target.getBoundingClientRect().top <= edge) item = entry;
    if (window.scrollY + innerHeight >= document.documentElement.scrollHeight - 2) item = items[items.length-1];
    if (active === item) return;
    if (active) active.link.removeAttribute("aria-current");
    active = item;
    active.link.setAttribute("aria-current","location");
    byId("here").textContent = active.link.textContent;
    if (menu.open && !active.link.hidden && !menu.contains(document.activeElement)) {
      const row = active.link.getBoundingClientRect(), view = list.getBoundingClientRect();
      if (row.top < view.top) list.scrollTop += row.top - view.top;
      if (row.bottom > view.bottom) list.scrollTop += row.bottom - view.bottom;
    }
  };
  const schedule = () => { if (!scheduled) { scheduled = true; requestAnimationFrame(update); } };
  const layout = () => { menu.open = !narrow.matches; schedule(); };
  menu.addEventListener("toggle", () => {
    if (menu.open && narrow.matches) menu.scrollIntoView({block:"start"});
    schedule();
  });
  narrow.addEventListener("change", layout);
  window.addEventListener("scroll", schedule, {passive:true});
  window.addEventListener("resize", schedule);
  filter();
  layout();
})();
""".strip()

# What is in the game, and the text of its license in Engine/Source/ThirdParty/Licenses. A name that is not there any more stops the packaging.
LICENSES = [
    ("Roboto and Droid Sans Fallback, the letters of the menus (Apache License 2.0; font data copyright Google)", "ROBOTO_License.txt"),
    ("FreeType", "Freetype2.14.1_License.TXT"),
    ("HarfBuzz", "Harfbuzz_v12.2.0.license"),
    ("ICU", "ICU_v78.1.license"),
    ("zlib", "madler_zlib_v1.3.1.license"),
    ("libpng", "libPNG_v1.6.44_License.txt"),
    ("Ogg", "libOgg_v1.3.5.LICENSE.txt"),
    ("Vorbis", "libvorbis_v1.3.7.LICENSE.txt"),
    ("Opus", "Opus_v1.5.LICENSE"),
    ("oneTBB", "oneTBB_LICENSE.txt"),
    ("MsQuic", "MsQuic_License.txt"),
    ("ONNX Runtime", "Onnxruntime_v1.24.1.license"),
    ("DirectML", "DirectML_v1.15.4.license"),
    ("DirectX 12 Agility SDK", "AgilitySDK_v1.619.3.license"),
    ("mimalloc", "microsoft-mimalloc_v2.1.1.license"),
    ("xxHash", "xxHash_License.txt"),
    ("LZ4", "LZ4_License.txt"),
]

NOTICE = """GLOAMDELVE 2.0

Gloamdelve uses Unreal\u00ae Engine. Unreal\u00ae is a trademark or registered trademark of Epic Games, Inc. in the United States of America and elsewhere.
Unreal\u00ae Engine, Copyright 1998 - 2026, Epic Games, Inc. All rights reserved.

People move with motion capture from the sample characters that come with Unreal Engine, by Epic Games, Inc.

Portions of this software are copyright \u00a9 The FreeType Project (www.freetype.org). All rights reserved.
This software is based in part on the work of the Independent JPEG Group.

Unreal Engine contains software by others, each under a license of its own. The texts below are those of the parts that come with this game.
"""


# Only the key columns and bold key names use badges. Ordinary prose stays readable.
PAD = re.compile(r"\b(?:D-pad (?:up|down|left|right)|Left stick|Right stick|Menu|View|LB|RB|LT|RT|L3|R3|[ABXY])\b")
KEYS = re.compile(r"\b(?:Left click|Right click|Page Down|Space|Mouse|Tab|Esc|[A-Z0-9])\b")


def keycap(key, controller):
    classes = "pad" if controller else "key"
    if controller and key in ("A", "B", "X", "Y"): classes += " face-" + key
    return f'<kbd class="{classes}">{key}</kbd>'


def key_column(text, controller):
    return (PAD if controller else KEYS).sub(lambda m: keycap(m[0], controller), words(text, badges=False))


def manual(title, heads, out):
    topics = ["Start and controls", *heads]
    links = "\n".join(f'<a data-n="{i:02}" href="#p{i}">{words(item)}</a>' for i, item in enumerate(topics))
    body = "\n".join(out)
    return f"""<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>How to play Gloamdelve</title>
<style>
{STYLE}
</style>
</head><body>
<a class="skip" href="#p0">Skip to the manual</a>
<header>
  <div class="brand">
    <svg viewBox="0 0 60 76" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="1.7">
      <path d="M30 2 57 28 50 56 30 73 10 56 3 28Z" opacity=".55"/>
      <path d="M30 10 42 34 30 51 18 34Z M15 34H45 M30 10V51"/>
      <path d="M14 49 30 62 46 49 M23 55H37" stroke="#77dbc7"/>
      <circle cx="30" cy="34" r="5" fill="currentColor"/>
    </svg>
    <div><small>Player's handbook</small><h1>{title}</h1></div>
  </div>
  <nav aria-label="Companion guides" class="guides">
    <a href="WHAT%27S%20NEW.html">First descent</a>
    <a href="FIELD_GUIDE.html">Class and equipment guide</a>
    <a href="ATLAS.html">World atlas</a>
    <a href="BESTIARY.html">Enemy and boss guide</a>
  </nav>
</header>
<div class="layout">
<nav class="contents" aria-label="Manual contents">
  <details id="contents" open>
    <summary>Contents <span id="here"></span></summary>
    <div class="drawer">
      <div role="search" id="find" hidden>
        <input id="search" type="search" aria-label="Search topics and text" placeholder="Search topics   /"
          aria-controls="chapters" aria-keyshortcuts="/" autocomplete="off">
        <output id="matches" aria-live="polite" for="search"></output>
      </div>
      <div id="chapters">
{links}
      </div>
    </div>
  </details>
</nav>
<main>
<section id="p0" aria-label="Start and controls" tabindex="-1">
{body}
</section>
</main>
</div>
<script>
{SCRIPT}
</script>
</body></html>
"""


def words(text, badges=True):
    parts = re.split(r"(`[^`]+`)", text)
    out = []
    for p in parts:
        if p.startswith("`") and p.endswith("`") and len(p) > 1: out.append("<code>" + html.escape(p[1:-1].strip()) + "</code>")
        else: out.append(re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", html.escape(p, quote=False)))
    result = "".join(out)
    if badges:
        result = re.sub(r"<b>([A-Z]|RB|LB|RT|LT|R3|L3|Menu|View)</b>",
                        lambda m: keycap(m[1], bool(PAD.fullmatch(m[1]))), result)
    return result


def page(text):
    title = 'Gloamdelve'
    out, heads, kind, rows = [], [], None, []

    def close():
        nonlocal kind, rows
        if kind == "table":
            cells = [[c.strip() for c in r.strip().strip("|").split("|")] for r in rows]
            body = [r for r in cells[1:] if not all(re.fullmatch(r":?-+:?", c) for c in r)]
            labels = cells[0]
            controls = labels == ["Controller", "Does", "Keyboard"]
            kind_attr = ' class="controls"' if controls else ""
            out.append(f'<div class="wide"><table{kind_attr}><thead><tr>' +
                       "".join(f'<th scope="col">{words(c)}</th>' for c in labels) + "</tr></thead><tbody>")
            for row in body:
                fields = []
                for i, value in enumerate(row):
                    tag = "th" if i == 0 else "td"
                    scope = ' scope="row"' if i == 0 else ""
                    label = html.escape(labels[i] if i < len(labels) else "")
                    content = key_column(value, i == 0) if controls and i in (0, 2) else words(value)
                    fields.append(f'<{tag}{scope} data-label="{label}">{content}</{tag}>')
                out.append("<tr>" + "".join(fields) + "</tr>")
            out.append("</tbody></table></div>")
        elif kind in ("ul", "ol"): out.append(f"<{kind}>" + "".join(f"<li>{words(r)}</li>" for r in rows) + f"</{kind}>")
        elif kind == "p": out.append(f"<p>{words(' '.join(rows))}</p>")
        kind, rows = None, []

    for line in text.splitlines():
        if not line.strip(): close(); continue
        if m := re.match(r"(#+) (.+)", line):
            close()
            if len(m[1]) == 1: title = words(m[2]); continue
            heads.append(m[2])
            number = len(heads)
            out.append(f'</section>\n<section aria-labelledby="p{number}">\n'
                       f'<h2 id="p{number}" data-n="{number:02}" tabindex="-1">{words(m[2])}</h2>')
            continue
        new, rest = ("table", line) if line.startswith("|") else ("ul", line[2:]) if line.startswith("- ") else ("ol", line.split(". ", 1)[1]) if re.match(r"\d+\. ", line) else ("p", line)
        if new != kind: close(); kind = new
        rows.append(rest)
    close()
    return manual(title, heads, out)


def licenses(engine):
    folder = engine / "Engine/Source/ThirdParty/Licenses"
    lost = [f for _, f in LICENSES if not (folder / f).exists()]
    if lost: sys.exit("no such license any more in " + str(folder) + ": " + ", ".join(lost))
    out = [NOTICE]
    for name, file in LICENSES:
        text = (folder / file).read_bytes()
        try: text = text.decode("utf-8-sig")
        except UnicodeDecodeError: text = text.decode("cp1252", "replace")
        out.append("\n" + "=" * 100 + "\n" + name + "\n" + "=" * 100 + "\n\n" + text.replace("\r\n", "\n").strip() + "\n")
    return "".join(out)


def release_notes():
    out=[]
    for line in (ROOT / "Docs/RELEASE_2_0.md").read_text(encoding="utf-8-sig").splitlines():
        if line.startswith("|"):
            key,value=(cell.strip() for cell in line.strip("|").split("|"))
            if not key.startswith("-"):
                out.append(f"{key:50} {value:>11}")
        elif line.startswith("#"):
            out.append(line.lstrip("# ").upper())
        else:
            out.append(line.replace("**",""))
    return "\n".join(out)+"\n"


def main():
    if len(sys.argv) < 2: sys.exit(__doc__)
    to = Path(sys.argv[1]); engine = Path(sys.argv[2]) if len(sys.argv) > 2 else ENGINE
    manual = page((ROOT / "HOW TO PLAY.md").read_text(encoding="utf-8-sig"))
    manual = manual.replace("<b>FIELD_GUIDE.html</b>", '<a href="FIELD_GUIDE.html">the illustrated field guide</a>')
    manual = manual.replace("<b>ATLAS.html</b>", '<a href="ATLAS.html">the world atlas</a>')
    manual = manual.replace("<b>BESTIARY.html</b>", '<a href="BESTIARY.html">the bestiary</a>')
    manual = manual.replace("<b>First descent</b>", '<a href="WHAT%27S%20NEW.html">First descent</a>')
    (to / "HOW TO PLAY.html").write_text(manual, encoding="utf-8")
    (to / "RELEASE NOTES.txt").write_text(release_notes(), encoding="utf-8-sig", newline="\r\n")
    (to / "LICENSES.txt").write_text(licenses(engine), encoding="utf-8-sig", newline="\r\n")
    print("HOW TO PLAY.html, RELEASE NOTES.txt and LICENSES.txt written")


if __name__ == "__main__": main()
