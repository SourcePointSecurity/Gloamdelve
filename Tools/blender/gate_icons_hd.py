"""Inventory portraits shared by the FBX exports and the 1152-pixel icon build.
The HD renderer calls stock() for the 88 keepers. The earliest eight bosses
and the six basic creature drops are in the independent part4 group.
"""
from functools import partial
from pathlib import Path

import kit_common as kc


def recipe(builder, part, material, ordinal, set_name):
    if set_name=="Gatekeepers":
        yaw=-67
        pitch=27 if part=="IvoryCrown" else 18
        roll=18 if ordinal%2 else -13
    elif set_name=="DeepKeepers":
        yaw=-68
        pitch=56 if part=="OrchidEye" else 22
        roll=12 if ordinal%2 else -11
    elif set_name=="SeaKeepers":
        yaw=-74
        high=part in ("BaleenCrown","SootCollar","PoppyPistil","SawtoothCrown","SunkenDiadem")
        pitch=47 if high else 18
        roll=10 if ordinal%2 else -10
    else:
        raise ValueError(set_name)
    return partial(builder,name=part),yaw,pitch,roll,material


def previews(jobs, folder, reports, sheet, columns):
    """Keep inexpensive mesh proof sheets out of the native HD master set.

    A fresh geometry-only checkout can still bootstrap a missing game icon.
    To refresh a changed full-size plate run vigil_symbols_hd.py --group
    keepers without --resume (optionally use --only T_Icon_Part_<part>).
    """
    import kit_icons
    import shutil
    import struct
    stage=Path(reports)/'IconPreviews'/Path(sheet).stem
    stage.mkdir(parents=True,exist_ok=True)
    issues=kit_icons.render_icons(jobs,str(stage),str(Path(reports)/sheet),size=256,samples=32,columns=columns)
    if issues:
        return issues
    kept=0
    for icon,_ in jobs:
        dest=Path(folder)/(icon+'.png')
        if dest.is_file():
            with dest.open('rb') as stream:
                header=stream.read(24)
            if len(header)==24 and header.startswith(b'\x89PNG') and max(struct.unpack('>II',header[16:24]))>256:
                kept+=1
                continue
        shutil.copy2(stage/dest.name,dest)
    if kept:
        print('GATE preserved',kept,'high-resolution plates in',folder,flush=True)
    return issues


def stock():
    import gate_tokens, deep_tokens, sea_tokens
    root=Path(kc.ROOT)/"Source"/"Gloamdelve"
    entries={}
    for group,sculpts,count in (("Gatekeepers",gate_tokens,16),("DeepKeepers",deep_tokens,24),("SeaKeepers",sea_tokens,48)):
        rows=kc.read_mesh_list(str(root/("GloamMeshList"+group+".inl")))
        keepers=[r for r in rows if r["name"].startswith("SM_GK_Token")]
        assert len(keepers)==count,group
        for i,row in enumerate(keepers):
            part=row["name"][len("SM_GK_Token"):]
            key="T_Icon_Part_"+part
            assert key not in entries,key
            entries[key]=recipe(sculpts.sculpt,part,row["mat"],i,group)
    return entries
