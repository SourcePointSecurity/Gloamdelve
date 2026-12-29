"""Check original Unreal/Blender inputs and make a small local source checkpoint.

After an interrupted build, use the signatures to find truncated exports without
opening the editor. The snapshot only stores code, metadata and an asset index.
Binary art, maps and packages stay in the project. It is not a playable package.
"""
from collections import Counter
from hashlib import sha256
from pathlib import Path
import argparse
import json
import os
import re
from zipfile import ZipFile, ZIP_DEFLATED

ROOT=Path(__file__).resolve().parents[1]
UE=bytes.fromhex("c1832a9e")
FBX=b"Kaydara FBX Binary  \x00\x1a\x00"
FBX_END=bytes.fromhex("5a8c6adef5d97eece90ce3758f290b")
PNG=b"\x89PNG\r\n\x1a\n"
PNG_END=b"\x00\x00\x00\x00IEND\xaeB\x60\x82"


def items():
    for folder in ("Source","Config","Tools","Content","Art","Docs","Build/Windows"):
        for parent,sub,files in os.walk(ROOT/folder):
            sub[:]=[s for s in sorted(sub) if s not in {"Intermediate","Saved","Binaries","__pycache__",".git"}]
            for name in sorted(files):
                path=Path(parent)/name
                if path.suffix.lower() not in {".log",".tmp",".sav",".pyc",".blend1",".old"}:
                    yield path
    for name in ("Gloamdelve.uproject","HOW TO PLAY.md",".gitignore"):
        yield ROOT/name


def check(path,rel):
    ext=path.suffix.lower()
    with path.open("rb") as f:
        first=f.read(64)
        if not first or not first.strip(b"\0"):
            return "empty header"
        f.seek(max(0,path.stat().st_size-32))
        last=f.read()
    if ext in {".umap",".uasset"}:
        if not (first.startswith(UE) and last.endswith(UE)):
            return "UE package boundary"
    if ext==".fbx" and not (first.startswith(FBX) and last.endswith(FBX_END)):
        return "FBX boundary"
    if ext==".png" and not (first.startswith(PNG) and last.endswith(PNG_END)):
        if not first.startswith(PNG):return "PNG signature"
        # Older work images can have unused bytes after the last chunk.
        # Check each chunk including the end marker, then decode the image.
        import struct, zlib
        from PIL import Image
        try:
            data=path.read_bytes()
            pos=len(PNG)
            while pos+12<=len(data):
                n,kind=struct.unpack_from(">I4s",data,pos)
                end=pos+n+8
                if end+4>len(data) or zlib.crc32(data[pos+4:end])!=int.from_bytes(data[end:end+4],"big"):
                    return "PNG CRC"
                pos=end+4
                if kind==b"IEND" and n==0:break
            else:return "PNG end marker"
            with Image.open(path) as im:im.verify()
            with Image.open(path) as im:im.load()
            return "data after IEND"
        except (OSError,ValueError,struct.error,SyntaxError):
            return "unreadable PNG"
    if ext==".webp":
        if first[:4]!=b"RIFF" or first[8:12]!=b"WEBP" or int.from_bytes(first[4:8],"little")+8!=path.stat().st_size:
            return "WebP length"
    if ext in (".py",".cs",".cpp",".inl",".h",".json",".uproject",".ini",".ps1",".md",".html",".js",".txt",".css"):
        source=path.read_bytes()
        if b"\x00" in source and not source.startswith((b"\xff\xfe",b"\xfe\xff")):return "NUL in text"
        if ext in (".json",".uproject"):
            try: json.loads(source)
            except ValueError:return "unreadable JSON"
        if ext in (".cs",".cpp",".inl",".h") and re.search(b"(?m)^<<<<<<< ",source):
            return "conflict in source"
    return ""


def review(archive=None):
    counts=Counter()
    errors=[]
    after=Counter()
    index=[]
    code={}
    for path in items():
        rel=path.relative_to(ROOT).as_posix()
        ext=path.suffix.lower()
        if path.is_symlink() or not path.resolve().is_relative_to(ROOT): raise ValueError(rel)
        counts[rel.split("/")[0]]+=1
        problem=check(path,rel)
        if problem=="data after IEND":
            after[path.parent.relative_to(ROOT).as_posix()]+=1
        elif problem:
            errors.append((rel,problem))
        index.append([rel,path.stat().st_size])
        if rel.startswith(("Tools/","Config/","Source/")) or ext in {".md",".txt",".json",".uproject",".spc",".ico",".svg"} or rel==".gitignore":
            code[rel]=path
    print("Inspected",len(index),"project inputs",dict(counts),flush=True)
    if after:
        print("Valid images with unused trailing bytes, all chunks checked and decoded",sum(after.values()),dict(after))
    if errors:
        print("Review",len(errors),Counter(x[1] for x in errors),errors[:12])
        raise SystemExit(1)
    print("PASS signatures, file lengths and source sanity checks")
    if archive:
        if not re.fullmatch("[A-Za-z0-9_-]+",archive):raise ValueError("Use a new label")
        dest=ROOT/"Saved"/(archive+".zip")
        hashes={}
        with ZipFile(dest,"x",compression=ZIP_DEFLATED,compresslevel=3) as z:
            for rel,path in code.items():
                data=path.read_bytes()
                hashes[rel]=sha256(data).hexdigest()
                z.writestr(rel,data)
            z.writestr("_review/files-and-sizes.json",json.dumps(index,ensure_ascii=False))
            z.writestr("_review/code-sha256.json",json.dumps(hashes,indent=1))
            z.writestr("_review/README.txt","Code and metadata checkpoint for Gloamdelve. Keep the original project for the artwork, maps and Unreal assets. Do not install this file as a game.")
        with ZipFile(dest) as z:
            if z.testzip() is not None: raise ValueError("Damaged archive")
            if any(sha256(z.read(rel)).hexdigest()!=sha for rel,sha in hashes.items()):
                raise ValueError("Code differs")
        print("Verified",len(code),"source and metadata files in",dest)


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--checkpoint",help="New code archive name under Saved")
    review(parser.parse_args().checkpoint)
