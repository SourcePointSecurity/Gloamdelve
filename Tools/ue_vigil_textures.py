"""Inspect every project-owned Texture2D through the Unreal asset registry.

VIGIL_TEXTURES = JSON file to store. Set VIGIL_TEXTURE_DETAIL=1 to load
individual textures too and check their sampling settings and maximum sizes.
The fast mode checks saved dimensions without asking DDC to rebuild the project.
"""
import json
import os
from pathlib import Path
import re
from collections import Counter
import unreal

root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
dest=Path(os.environ.get("VIGIL_TEXTURES",str(root/"Saved"/"vigil_textures.json")))
detail=os.environ.get("VIGIL_TEXTURE_DETAIL")=="1"
registry=unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
assets=unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
results={}
sizes=Counter()
failures=[]
def word(enum):
    return str(enum).split(".")[-1].split(":")[0].strip("<> ")
for item in registry.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "Texture2D"),False):
    key=str(item.package_name)
    if not key.startswith("/Game/"):continue
    row={name: str(item.get_tag_value(name) or "") for name in ("Dimensions","LODGroup","CompressionSettings","Filter","MipGenSettings","PixelFormat","NeverStream","MaxTextureSize")}
    if detail or not row["Dimensions"]:
        texture=assets.load_asset(key)
        if not isinstance(texture,unreal.Texture2D):
            failures.append(key+" missing")
            continue
        row["Dimensions"]=str(unreal.AssetRegistryHelpers.create_asset_data(texture).get_tag_value("Dimensions") or "")
        for label,prop in (("LODGroup","lod_group"),("CompressionSettings","compression_settings"),("Filter","filter"),
                           ("MipGenSettings","mip_gen_settings"),("NeverStream","never_stream"),("MaxTextureSize","max_texture_size"),
                           ("SRGB","srgb"),("LODBias","lod_bias")):
            row[label]=word(texture.get_editor_property(prop))
        del texture
    dims=re.findall(r"\d+",row["Dimensions"])
    if len(dims)<2:
        failures.append(key+" cannot read dimensions "+row["Dimensions"])
    else:
        row["width"],row["height"]=map(int,dims[:2])
        sizes[(key.split('/')[2],row["Dimensions"])]+=1
    results[key]=row
    if len(results)%100==0:
        if detail:unreal.SystemLibrary.collect_garbage()
        unreal.log("VIGIL textures "+str(len(results)))
dest.write_text(json.dumps(results,indent=1,sort_keys=True),encoding="utf8")
unreal.log("VIGIL texture sizes "+str(sizes.most_common(40)))
unreal.log("VIGIL texture read "+str(len(results))+" errors "+str(len(failures)))
if failures:raise RuntimeError(str(failures[:25]))
