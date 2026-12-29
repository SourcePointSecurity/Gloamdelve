"""Build the searchable Gloamdelve reference from the 2.0 Markdown guide.
Run with Python 3.10+, markdown-it-py and beautifulsoup4.
    python Tools/release/web_reference.py ../site
The site directory contains index.html, guide/, book/ and films/.
"""
from __future__ import annotations
from pathlib import Path
from html import escape
import argparse, json, posixpath, re, shutil
from urllib.parse import unquote, quote, urlsplit
from bs4 import BeautifulSoup
from markdown_it import MarkdownIt

TOOLS=Path(__file__).resolve().parent
REPO=TOOLS.parents[1]
DOCS=REPO/"Docs"
GH="https://github.com/SourcePointSecurity/Gloamdelve"
SITE="https://sourcepointsecurity.github.io/Gloamdelve/"
ENGINE=MarkdownIt("commonmark",{"html":True}).enable("table")
NAV=[
 ("Guide","2_0/README.html"),("Classes","2_0/Classes.html"),("Gear","2_0/Armory.html"),
 ("Atlas","2_0/Atlas.html"),("Bestiary","2_0/Bestiary.html"),("Reactions","2_0/Reactions.html"),
 ("Films","2_0/Films.html"),("Release","RELEASE_2_0.html")
]

def slug(text):
    return re.sub(r"[^\w\- ]","",text.strip().lower()).replace(" ","-")

def convert(url, doc, base):
    if url.startswith(SITE):
        part=url[len(SITE):]
        return base+"../"+("index.html" if not part or part.startswith("#") else "")+part
    if not url or url.startswith(("#","https://")):
        return url
    path,sep,frag=url.partition("#")
    p=posixpath.normpath(posixpath.join(posixpath.dirname(doc),unquote(path)))
    if p=="../README.md":
        dest=base+"../index.html"
    elif p in ("BUILD_2_0.md","ANIMATIONS_2_0.md") or p.startswith("../"):
        dest=GH+"/blob/v2.0/"+quote(posixpath.normpath("Docs/"+p))
    elif p.startswith("Images/v2/"):
        dest=base+"../films/"+Path(p).name
    elif p.endswith(".md"):
        dest=base+p[:-3]+".html"
    else:
        raise ValueError((doc,url))
    return dest+sep+frag

def template(base, title, doc, content):
    links="".join('<a href="'+base+href+'"'+(' aria-current="page"' if doc==href else '')+'>'+label+'</a>' for label,href in NAV)
    return f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="dark"><meta name="theme-color" content="#09171c">
<title>{escape(title)} · Gloamdelve 2.0</title>
<link rel="icon" href="{base}../guide/star.svg"><link rel="stylesheet" href="{base}reference.css">
<script defer src="{base}index-data.js"></script><script defer src="{base}reference.js"></script>
</head>
<body id="top" data-root="{base}">
<a class="skip" href="#guide">Skip to the guide</a>
<header><div class="wrap">
<a class="brand" href="{base}../index.html"><img alt="" width="40" height="40" src="{base}../guide/star.svg">Gloamdelve</a>
<div class="search"><label for="lookup">Search the guide</label>
<input id="lookup" type="search" autocomplete="off" placeholder="Find a class, spell, item or boss" aria-controls="results" aria-expanded="false" role="combobox" aria-autocomplete="list">
<span id="hint" hidden>Use the arrows to select a result and Enter to open it.</span>
<div id="results" role="listbox" aria-label="Search results" hidden></div></div>
</div><nav class="wrap" aria-label="Reference">{links}</nav></header>
<main class="wrap" id="guide">
{content}
</main><footer class="wrap"><a href="{base}../index.html">Game and films</a>
<a href="{base}../book/FIELD_GUIDE.html">Build planner</a>
<a href="#top">Back to top ↑</a></footer>
</body></html>
"""

def render(source, dst, index, classes, db):
    doc=source.relative_to(DOCS).as_posix()
    page=doc[:-3]+".html"
    base="../"*page.count("/")
    content=BeautifulSoup(ENGINE.render(source.read_text(encoding="utf8")),"html.parser")
    title=content.h1.get_text(strip=True)
    fields=set()
    for el in content.find_all(["h1","h2","h3","h4"]):
        name=el.get_text(strip=True)
        initial=slug(name)
        unique=initial
        n=0
        while unique in fields:
            n+=1
            unique=f"{initial}-{n}"
        fields.add(unique)
        el["id"]=unique
        if len(name)>1:
            category=("Class" if source.parent.name=='Classes' else "Reference") if el is content.h1 else title
            index.append([name,category,page+"#"+unique])
    for element in content.find_all(["img","a"]):
        attr="src" if element.name=="img" else "href"
        if element.has_attr(attr):
            element[attr]=convert(element[attr],doc,base)
        if element.name=="img":element["loading"]="lazy"
    if source.parent.name=="Gear":
        items = {r["name"]:r for r in db["gear"]}
        def icon(item):
            img=content.new_tag("img",src=base+"../book/FieldGuide/T_Item_"+item["id"]+".webp",width="62",height="62",alt="",loading="lazy",decoding="async")
            return img
        for h in content.find_all("h3"):
            item=items[h.get_text(strip=True)]
            h.insert(0,icon(item))
        for row in content.select("tbody tr"):
            cell=row.find("td")
            name=cell.get_text(strip=True)
            item=items[name]
            row["id"]="gear-"+slug(item["id"])
            index.append([name,title,page+"#"+row["id"]])
            cell.insert(0,icon(item))
    if source.stem in ("Atlas","Bestiary"):
        enemies=source.stem=="Bestiary"
        rows=db["foes"] if enemies else db["regions"]
        records={r["name"]:r for r in rows}
        seen=set()
        for h in content.find_all("h3"):
            rec=records.get(h.get_text(strip=True))
            if not rec:continue
            seen.add(rec["id"])
            group=("bosses" if rec.get("boss")=="1" else "monsters") if enemies else "regions"
            more="BESTIARY" if enemies else "ATLAS"
            picture=content.new_tag("img",src=base+"../guide/"+group+"/"+rec["id"]+".webp",alt=rec["name"]+(" in a practice fight" if enemies else " on a generated visit"),loading="lazy",decoding="async",width="640",height="360")
            card=content.new_tag("a",href=base+"../book/"+more+".html#"+rec["id"])
            card["class"]="scene"
            card.append(picture)
            card.append("View in the bestiary →" if enemies else "View in the atlas →")
            h.insert_after(card)
        if len(seen)!=len(rows):raise ValueError([r["name"] for r in rows if r["id"] not in seen][:10])
    if source.parent.name=="Classes":
        hero=classes[source.stem]
        photo=content.new_tag("img",src=base+"../guide/heroes/"+source.stem+".webp",alt=title+" with starting weapon")
        photo["class"]="hero"
        content.h1.insert_before(photo)
        plan=content.new_tag("a",href=base+"../book/FIELD_GUIDE.html#"+source.stem)
        plan["class"]="planner"
        plan.string="Plan this build →"
        content.h1.insert_after(plan)
        rows=content.table.tbody.find_all("tr")
        if len(rows)!=8:raise ValueError(source)
        path_rows=content.find("h2",id="skill-paths").find_next("table").tbody.find_all("tr")
        if len(path_rows)!=8:raise ValueError((source,len(path_rows)))
        for row,skill,path_row in zip(rows,hero["skills"],path_rows):
            name=skill["name"]
            cell=row.find_all("td")[1]
            if cell.get_text(strip=True)!=name:raise ValueError((source,name))
            key="skill-"+slug(skill["id"])
            row["id"]=key
            index.append([name,title+" · Skill",page+"#"+key])
            path_row["id"]="path-"+slug(skill["id"])
            for path_name in ('path1','path2'):
                index.append([skill[path_name],title+" · "+name,page+"#"+path_row["id"]])
            image=content.new_tag("img",src=base+"../guide/spells/"+skill["id"]+".webp",alt="",width="42",height="42",loading="lazy")
            icon=content.new_tag("a",href=base+"../index.html#skill-"+skill["id"])
            icon["aria-label"]="Preview "+name
            icon.append(image)
            cell.insert(0,icon)
    for i,t in enumerate(content.find_all("table")):
        wrapper=content.new_tag("div")
        wrapper["class"]="scroll"
        wrapper["tabindex"]="0"
        wrapper["role"]="region"
        wrapper["aria-label"]=title+" table "+str(i+1)
        t.wrap(wrapper)
        if not t.find("th",string=True) and t.find("img"): t["class"]="films"
    output=dst/page
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text(template(base,title,page,str(content)),encoding="utf8",newline="\n")

def main():
    args=argparse.ArgumentParser(description=__doc__)
    args.add_argument("site",type=Path)
    site=args.parse_args().site.resolve(strict=True)
    assert (site/"index.html").is_file() and (site/"guide/star.svg").is_file()
    dst=site/"reference"
    if dst.is_symlink():raise ValueError("Reference directory must be real")
    dst.mkdir(exist_ok=True)
    data=(site/"guide/data.js").read_text(encoding="utf8").split("const guideData = ",1)[1].strip().rstrip(";")
    heroes=json.loads(data)["heroes"]
    index=[]
    classes={c["id"]:c for c in heroes}
    paths=sorted((DOCS/"2_0").rglob("*.md"))+[DOCS/"RELEASE_2_0.md",DOCS/"VALIDATION_2_0.md"]
    field=(site/"book/FIELD_GUIDE.html").read_text(encoding="utf8")
    db=json.loads(field.split('<script id="tables" type="application/json">')[1].split('</script>')[0])
    for file in paths:render(file,dst,index,classes,db)
    names={item[0] for item in index}
    for cat in ("gear","regions","foes","skills"):
        missing=[v["name"] for v in db[cat] if v["name"] not in names]
        if missing:raise ValueError((cat,len(missing),missing[:6]))
    for name in ("reference.css","reference.js"):
        shutil.copyfile(TOOLS/name,dst/name)
    (dst/"index-data.js").write_text("const guideIndex = "+json.dumps(index,ensure_ascii=False,separators=(",",":"))+";\n",encoding="utf8")
    print("Built",len(paths),"pages and",len(index),"search entries")
if __name__=="__main__":main()
