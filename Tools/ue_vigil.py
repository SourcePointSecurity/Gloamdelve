"""Import only the explicitly selected expansion art, never the player's other exports.
Set VIGIL_LIST to a text file of one asset name (without extension) per line."""
import os, sys, re
import unreal
root=unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0,os.path.join(root,'Tools'))
import ue_import as imp
from ue_surfaces import pick
assets=imp.assets()
failed=[]
names=open(os.environ.get('VIGIL_LIST',os.path.join(root,'Saved','vigil_import.txt')),encoding='utf-8-sig').read().splitlines()
for irow,name in enumerate(names):
    if irow and irow%48==0:
        unreal.SystemLibrary.collect_garbage()
        unreal.log('VIGIL batch %d/%d' % (irow,len(names)))
    if not re.fullmatch(r'(SM|T)_\w+',name):
        raise ValueError(name)
    try:
        if name.startswith('SM_'):
            mesh=imp.import_file(os.path.join(imp.EXPORT,name+'.fbx'),imp.MESHES,name,unreal.StaticMesh)
            for i,slot in enumerate(imp.slot_names(mesh)):
                mat=assets.load_asset('/Game/Materials/'+imp.skin_name(name,slot))
                if not mat:
                    raise ValueError(slot)
                mesh.set_material(i,mat)
            if not imp.slot_names(mesh): raise ValueError('no slots')
            imp.save(mesh)
            unreal.log('VIGIL '+name+' '+str(mesh.get_bounding_box().max - mesh.get_bounding_box().min)+' '+str(imp.slot_names(mesh)))
        else:
            icon=imp.import_file(os.path.join(imp.EXPORT,name+'.png'),imp.ICONS,name,unreal.Texture2D,texture=True,page=True)
            imp.configure_icon(icon)
            imp.save(icon)
    except Exception as ex:
        failed.append(name+' '+repr(ex))
        unreal.log_warning('VIGIL FAILED '+failed[-1])
if failed: raise RuntimeError(str(failed))
unreal.log('VIGIL imported '+str(len(names)))
