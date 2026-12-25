"""Saves the shared skeleton with the bones of every body on it.

The editor adds bones that are missing each time a body is shown, and forgets them again, so only the packaged game says
"The Skeleton SK_Mannequin, is missing bones that SkeletalMesh SK_Bram needs" and leaves those bones (beards, chains) still.
Run after bodies were imported: Tools\\unreal_gate.ps1 -Script <this file> -Log <log> -More "-AllowCommandletRendering"
"""
import unreal

assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)

clips = {}
for row in registry.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "AnimSequence"), False):
    if not str(row.package_name).startswith("/Game/"): continue
    clip = assets.load_asset(str(row.package_name))
    skeleton = clip.get_editor_property("skeleton") if clip else None
    if skeleton: clips.setdefault(skeleton.get_path_name(), clip)

skeletons, bodies = {}, 0
for row in registry.get_assets_by_class(unreal.TopLevelAssetPath("/Script/Engine", "SkeletalMesh"), False):
    if not str(row.package_name).startswith("/Game/"): continue
    mesh = assets.load_asset(str(row.package_name))
    skeleton = mesh.get_editor_property("skeleton")
    if not skeleton: continue
    path = skeleton.get_path_name()
    skeletons[path] = skeleton
    actor = actors.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(0, 0, 0))
    part = actor.skeletal_mesh_component
    part.set_skeletal_mesh_asset(mesh)
    if path in clips: part.play_animation(clips[path], True)         # only a pose asks which bone is which
    actors.destroy_actor(actor)
    bodies += 1

unreal.log("SKELETONS %d bodies on %d skeletons" % (bodies, len(skeletons)))
for path, skeleton in skeletons.items():
    changed = [p.get_path_name() for p in unreal.EditorLoadingAndSavingUtils.get_dirty_content_packages() if path.startswith(p.get_path_name() + ".")]
    if changed: unreal.log("SKELETONS saved %s: %s" % (path, assets.save_loaded_asset(skeleton, False)))
unreal.log("SKELETONS done")
