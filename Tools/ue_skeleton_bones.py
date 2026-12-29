"""Register the imported costume bones on the migrated project skeleton before importing the clips.

Run Tools/unreal_gate.ps1 with this script in a separate Unreal commandlet.
The editor-only merge checks each mesh before this script saves the project copy.
Do not load the template animations while the shared bone table is changing.
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
skeleton = assets.load_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin")
if not skeleton:
    raise RuntimeError("Install the Third Person mannequin in this project first")
rows = registry.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "SkeletalMesh"), False)
bodies = [row for row in rows if str(row.package_name).startswith("/Game/Bodies/SK_")]
if not bodies:
    raise RuntimeError("No Gloamdelve body meshes found")

unreal.SystemLibrary.execute_console_command(None, "Gloam.MergeCostumeBones")
count = unreal.SystemLibrary.get_console_variable_int_value("Gloam.CostumeMeshesChecked")
if count != len(bodies):
    raise RuntimeError(f"Verified {count} of {len(bodies)} body meshes. Check the log and rebuild GloamdelveEditor.")
if not assets.save_loaded_asset(skeleton, False):
    raise RuntimeError("Could not save the project skeleton")
unreal.log(f"SKELETONS saved {skeleton.get_path_name()} with bones for {count} meshes")
