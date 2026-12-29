"""Import the verified native NPC 2K sheets, preserving every existing material.

Invoke via Tools/unreal_gate.ps1 after Tools/aurora_folk_audit.py. An optional
AURORA_FOLK_ONLY filter accepts a comma-separated set of full SK_ or SM_ names.
Only meshes with an unavailable or changed source atlas are reimported.
"""
from pathlib import Path
import hashlib
import os
import json
import re
import sys
import unreal

sys.dont_write_bytecode=True
ROOT=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0,str(ROOT/"Tools"))
import ue_bodies as body
import ue_import as kit
from ue_surfaces import pick

OUT=ROOT/"Art"/"Bodies"/"FolkHD"
LEDGER=json.loads((OUT/"verified.json").read_text())
FACTS=json.loads((OUT/"folk.json").read_text())
BODIES=body.BODIES
load=body.assets().load_asset
need=body.need
MEL=unreal.MaterialEditingLibrary

def verify_sources(name):
    allowed=r"(?:SK_(?:Bailiff|Bram|Choirmaster|Corvin|Isolt|Marrow|Orla|Pell|Priest|Runner|Tobit|Wenna)|SM_Crew(?:Gear|Head)_[A-Za-z]+)"
    need(re.fullmatch(allowed,name),"Unexpected NPC "+name)
    places=LEDGER[name]["files"]
    expected={name+".fbx",*(f"T_{name[3:]}_{k}.png" for k in "CN")}
    need(set(places)==expected,"Unexpected files for "+name)
    for item,h in places.items():
        need(hashlib.sha256((OUT/item).read_bytes()).hexdigest()==h,"Source changed after verification "+item)
    for slot in LEDGER[name]["slots"]:
        path=f"{BODIES}/MI_{name[3:]}_{slot}"
        need(body.assets().does_asset_exist(path),"Missing existing material "+path)
    folder=BODIES if name.startswith("SK_") else kit.MESHES
    need(body.assets().does_asset_exist(folder+"/"+name),"Missing existing mesh "+name)

def update_texture(name,kind):
    src=f"T_{name[3:]}_{kind}"
    texture=body.bring(str(OUT/(src+".png")),BODIES,"texture",unreal.Texture2D)
    need(texture.get_path_name()==f"{BODIES}/{src}.{src}","Texture imported to unexpected path "+src)
    normal=kind=="N"
    settings=dict(srgb=not normal,compression_settings=(unreal.TextureCompressionSettings.TC_NORMALMAP if normal
        else unreal.TextureCompressionSettings.TC_BC7),max_texture_size=0,lod_bias=0,
        lod_group=(unreal.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if normal else unreal.TextureGroup.TEXTUREGROUP_CHARACTER),
        never_stream=False,mip_gen_settings=pick(unreal.TextureMipGenSettings,"TMGS_FromTextureGroup"))
    for key,val in settings.items():
        texture.set_editor_property(key,val)
    body.save(texture)
    return texture

def confirm_slots(name,sheets):
    for slot in LEDGER[name]["slots"]:
        material=need(load(f"{BODIES}/MI_{name[3:]}_{slot}"),"Missing slot "+slot)
        touched=False
        for parameter,want in sheets.items():
            have=MEL.get_material_instance_texture_parameter_value(material,parameter)
            # An old import can retain a flat sample on a single slot. Repair
            # just that reference. Existing tint, roughness and weave remain.
            if not have or have.get_path_name()!=want.get_path_name():
                MEL.set_material_instance_texture_parameter_value(material,parameter,want)
                touched=True
        if touched:
            MEL.update_material_instance(material)
            body.save(material)
        for parameter,want in sheets.items():
            have=MEL.get_material_instance_texture_parameter_value(material,parameter)
            need(have and have.get_path_name()==want.get_path_name(),f"{name} {slot} {parameter} did not bind")

def reimport_static(name):
    mesh=kit.import_file(str(OUT/(name+".fbx")),kit.MESHES,name,unreal.StaticMesh,solid=False,nanite=False)
    if kit.hull_count(mesh): kit.mesh_tools().remove_collisions(mesh)
    settings=kit.mesh_tools().get_nanite_settings(mesh)
    if settings.get_editor_property("bEnabled"):
        settings.set_editor_property("bEnabled",False)
        kit.mesh_tools().set_nanite_settings(mesh,settings,True)
    slots=kit.slot_names(mesh)
    need(set(slots)==set(LEDGER[name]["slots"]),"Material slots changed "+name)
    for i,slot in enumerate(slots):
        material=need(load(f"{BODIES}/MI_{name[3:]}_{slot}"),"Missing slot "+slot)
        mesh.set_material(i,material)
    # Crew parts attach to the bone origin. A pivot change is visible in play.
    box=mesh.get_bounding_box()
    low,high=FACTS[name]["low"],FACTS[name]["high"]
    wanted=(low[0],-high[1],low[2],high[0],-low[1],high[2])
    actual=(box.min.x,box.min.y,box.min.z,box.max.x,box.max.y,box.max.z)
    need(max(abs(a-b) for a,b in zip(actual,wanted))<.6,"Attachment bounds changed "+name)
    body.save(mesh)

def lift_existing_caps():
    """Nine source atlases were native 2K but truncated to 1K while cooking."""
    changed=0
    for actor in "Cantor Chime Lampwright Crew_Broad Crew_Old Crew_Round Crew_Slim Crew_Small Crew_Tall".split():
        for kind in "CN":
            path=f"{BODIES}/T_{actor}_{kind}"
            texture=need(load(path),"Missing native sheet "+path)
            if texture.get_editor_property("max_texture_size")==1024:
                texture.set_editor_property("max_texture_size",0)
                body.save(texture)
                changed+=1
    body.say(f"FolkHD released {changed} old 1K caps on native 2K sheets")

def main():
    need(len(LEDGER)==len(FACTS)==60 and LEDGER.keys()==FACTS.keys(),"Expected 60 verified actor parts")
    wanted={n.strip() for n in os.environ.get("AURORA_FOLK_ONLY","").split(",") if n.strip()} or set(LEDGER)
    need(wanted<=set(LEDGER),"Unexpected actor subset")
    for name in sorted(wanted):verify_sources(name)
    body.ART=str(OUT)
    count=0
    changed=0
    for name in sorted(wanted):
        images={"Look":update_texture(name,"C"),"Bump":update_texture(name,"N")}
        confirm_slots(name,images)
        if LEDGER[name]["reimport"]:
            if name.startswith("SK_"):
                body.bodies_wanted=lambda:[name]
                body.step_bodies()
            else: reimport_static(name)
            changed+=1
        count+=1
        body.say(f"FolkHD {count}/{len(wanted)} {name} paired sheets")
        if count%5==0: unreal.SystemLibrary.collect_garbage()
    if wanted==set(LEDGER):lift_existing_caps()
    body.say(f"FOLK HD OK {count*2} textures, {changed} paired mesh updates")

if __name__=="__main__": main()
