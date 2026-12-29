"""Export authored light meshes, UVs and high-detail originals, without changing content."""
import os, unreal
from pathlib import Path

root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
path=Path(os.environ.get("VIGIL_LIST",root/"Saved"/"vigil_hires.txt"))
names=[s.strip() for s in path.read_text(encoding="utf-8-sig").splitlines() if s.strip()]
target=root/"Saved"/"GloamFinish2K"
target.mkdir(exist_ok=True)
ctx=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
for i in range(0,len(names),12):
    chunk=names[i:i+12]
    working=target/"batch.txt"
    working.write_text("\n".join(chunk),encoding="ascii")
    unreal.SystemLibrary.execute_console_command(ctx,'Gloam.ExportFinish "' + working.as_posix() + '"')
    missing=[s for s in chunk if not (target/(s+".finish")).exists()]
    if missing:
        unreal.log_warning("FINISH files missing "+str(missing))
    unreal.SystemLibrary.collect_garbage()
missing=[s for s in names if not (target/(s+".finish")).exists()]
if missing: raise ValueError(missing)
unreal.log("FINISH verified %d paired sources" % len(names))
