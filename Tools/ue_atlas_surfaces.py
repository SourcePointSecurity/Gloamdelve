"""Import the six full-size shared maps in place. Run as UE editor Python.

Uses Saved/atlas_surfaces_hd.txt by default. All materials keep their package
references. T_GloamCrack_N is the only tangent normal. The other five maps
carry independent linear shader channels and must not be read as sRGB.
"""
import os
from pathlib import Path
import re
import struct
import sys
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0,str(root/'Tools'))
import ue_import as imp
from ue_surfaces import pick, save, TEXTURES

path = Path(os.environ.get('ATLAS_SURFACES', str(root/'Saved'/'atlas_surfaces_hd.txt')))
names = path.read_text(encoding='utf-8-sig').splitlines()
expected = {'T_Gloam'+n for n in ('Macro','Marks','Grain','Soil','Crack_M','Crack_N')}
if len(names)!=len(expected) or set(names)!=expected:
    raise ValueError('Unexpected shared surface list '+str(names))

sources = {}
for name in names:
    source = root/'Art'/('Export4/Shards' if 'Crack' in name else 'Textures2K')/(name+'.png')
    with source.open('rb') as stream:
        header = stream.read(26)
    if (not header.startswith(b'\x89PNG') or struct.unpack('>2I',header[16:24]) != (2048,2048)
            or header[25] != (2 if 'Crack' in name else 6)):
        raise ValueError('Not a 2048 px game surface '+str(source))
    sources[name] = str(source)

for name,source in sources.items():
    normal = name.endswith('_N')
    texture = imp.import_file(source,TEXTURES,name,unreal.Texture2D,texture=True)
    texture.set_editor_property('SRGB',False)
    texture.set_editor_property('CompressionSettings',pick(unreal.TextureCompressionSettings,'TC_Normalmap' if normal else 'TC_BC7'))
    texture.set_editor_property('LODGroup',pick(unreal.TextureGroup,'TEXTUREGROUP_WorldNormalMap' if normal else 'TEXTUREGROUP_World'))
    texture.set_editor_property('MipGenSettings',pick(unreal.TextureMipGenSettings,'TMGS_FromTextureGroup'))
    texture.set_editor_property('Filter',pick(unreal.TextureFilter,'TF_Default'))  # world anisotropy follows the player's quality setting
    texture.set_editor_property('NumCinematicMipLevels',0)
    texture.set_editor_property('LODBias',0)
    texture.set_editor_property('MaxTextureSize',0)
    if 'Crack' not in name:
        texture.set_editor_property('CompressionNoAlpha',False)
    save(texture)
    if texture.get_editor_property('srgb'):
        raise ValueError(name+' imported as sRGB')
    saved = unreal.AssetRegistryHelpers.create_asset_data(texture).get_tag_value('Dimensions') or ''
    if re.findall(r'\d+',saved)[:2]!=['2048','2048']:
        raise ValueError(name+' unexpected saved size '+saved)
    unreal.log('ATLAS SURFACE '+name+' '+saved+' linear '+('normal' if normal else 'BC7'))
unreal.log('ATLAS SURFACES imported '+str(len(names)))
