"""Original armory icon recipes and pet figures, rerendered with the HD icon studio.
The original intermediate FBXs are optional. Missing ones are reconstructed from the
same art4b_weapons definitions as the in-game props before icon posing.
"""
from pathlib import Path
from functools import partial
import json
import os
import sys
import bpy

here=Path(__file__).resolve().parent
project=here.parents[1]
cache=project/"Saved"/"ForgeSources"
art=project/"Ahead"/"V6"/"forge-trade-icons"/"Tools"
os.environ["GLOAM_ICON_KIT"]=str(here)
sys.path.insert(0,str(art))

def stock():
    import art4b_icons_core as C
    import vigil_pets as pets
    import art4b_weapons as w
    import icons6_core as core
    import icons6_clothes,icons6_jewels,icons6_weapons
    cache.mkdir(parents=True,exist_ok=True)
    recipes=dict(C.ICONS)
    C.ICONS.clear()
    for name,icon in recipes.items():
        if name.startswith("Item_"):
            C.ICONS[core.asset(name)]=icon

    def load(k,path,*a,**kw):
        p=Path(path)
        if not p.exists():
            name=p.stem.removeprefix("SM_Held_").removeprefix("SM_Held").removesuffix("_Fine")
            if not name in w.KINDS:raise ValueError(p)
            p=cache/p.name
            if not p.is_file():
                # Build before reading the cached file to retain the original
                # slot-to-brass mapping and avoid using the texture of another item.
                _,obj=w.build(name,w.GRADES.index("Fine"),True,1,None,0)
                w.kc.export_fbx([obj],str(p))
                bpy.data.objects.remove(obj,do_unlink=True)
        return core.from_fbx(k,str(p),*a,**kw)

    icons6_weapons.from_fbx=load
    rows={name:None for name in C.ICONS}
    for i,name in enumerate(pets.names):
        rows["T_Familiar_"+name]=(partial(pets.both,i=i),32,24,0,pets.hide[i])
    return rows
