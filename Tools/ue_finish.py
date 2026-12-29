"""Import only approved 2K and 4K bakes onto original material references.
Both maps are linear. The normal is a full signed XYZ object normal and MUST
use BC7. Normalmap/BC5 would reconstruct Z with the wrong sign on undersides.
"""
from pathlib import Path
import os
import re
import sys
import shutil
import struct
import unreal

root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0,str(root/"Tools"))
import ue_import as imp
from ue_surfaces import pick

names=[k.strip() for k in Path(os.environ["VIGIL_LIST"]).read_text(encoding="utf-8-sig").splitlines() if k.strip()]
if not names or len(names)!=len(set(names)): raise ValueError("missing or duplicated set names")
target="/Game/Textures/Hd"
sources=root/"Art"/"Finish2K"
backup=root/"Saved"/"BeforeVigil"/"Textures"/"Hd"
backup.mkdir(parents=True,exist_ok=True)
todo={}
sizes={}
for key in names:
    if not re.fullmatch(r"[A-Za-z0-9_]+",key): raise ValueError(key)
    for channel in "NP":
        name=f"T_{key}_{channel}"
        prior=root/"Content"/"Textures"/"Hd"/(name+".uasset")
        source=sources/(name+".png")
        if not prior.is_file(): raise ValueError("missing existing package "+str(prior))
        with source.open("rb") as f: info=f.read(26)
        side=struct.unpack(">I",info[16:20])[0]
        if side not in (2048,4096) or (channel=="P" and sizes[f"T_{key}_N"]!=side): raise ValueError(name)
        sizes[name]=side
        if info[:8]!=b"\x89PNG\r\n\x1a\n" or struct.unpack(">IIBB",info[16:26])!=(side,side,8,2 if channel=="N" else 6):
            raise ValueError("invalid texture "+str(source))
        todo[name]=source
        for original in prior.parent.glob(name+".*"):
            if not (backup/original.name).exists():shutil.copy2(original,backup/original.name)
for i,(name,source) in enumerate(todo.items()):
    if i and i%30==0:unreal.SystemLibrary.collect_garbage()
    tx=imp.import_file(str(source),target,name,unreal.Texture2D,texture=True)
    for prop,value in [
        ("SRGB",False),("CompressionSettings",pick(unreal.TextureCompressionSettings,"TC_BC7")),
        ("LODGroup",pick(unreal.TextureGroup,"TEXTUREGROUP_World")),
        ("MipGenSettings",pick(unreal.TextureMipGenSettings,"TMGS_SimpleAverage")),
        ("Filter",pick(unreal.TextureFilter,"TF_Default")),
        ("LODBias",0),("NumCinematicMipLevels",0),("NeverStream",False),("MaxTextureSize",0)]:
        tx.set_editor_property(prop,value)
    imp.save(tx)
    data=unreal.AssetRegistryHelpers.create_asset_data(tx)
    size=data.get_tag_value("Dimensions") or ""
    if re.findall(r"\d+",size)[:2]!=[str(sizes[name])]*2:raise ValueError("size "+name+" "+size)
    unreal.log(f"FINISH IMPORT {i+1}/{len(todo)} {name} {size}")
unreal.log(f"FINISH OK {len(names)} complete pairs")
