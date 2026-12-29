"""Skinned bodies: export of the engine's skeleton and clips for Blender, import of ours, and pictures.

Run through Tools/unreal_gate.ps1. The work to do is read from Art/Bodies/steps.txt (one line, comma separated) or the
environment variable GLOAM_BODY_STEPS:
  export      skeleton, stand-in mannequin and all clips to Art/Bodies/Work/*.fbx (only needed once)
  master      M_GloamBody again; needs -AllowCommandletRendering
  materials   the instances and textures of every body, and M_GloamBody if it is missing
  bodies      SK_*.fbx onto the shared skeleton
  clips       A_*.fbx, our own acts
  sheet       pictures of every body in several clips; needs -AllowCommandletRendering
  check       bone names, sizes, clip lengths
GLOAM_BODY_ONLY limits bodies and clips to the names given; GLOAM_BODY_PICTURE names the sheet (v3_bodies);
GLOAM_BODY_CLOSE=1 adds near pictures to the sheet, in Art/Bodies/Work.
"""
import json
import math
import os

import unreal

PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
ART = os.path.join(PROJECT, "Art", "Bodies")
WORK = os.path.join(ART, "Work")
MANNY = "/Game/Characters/Mannequins"
SKELETON = MANNY + "/Meshes/SK_Mannequin"
BODIES = "/Game/Bodies"
MEL = unreal.MaterialEditingLibrary


def say(text):
    unreal.log("GLOAM " + text)


def need(ok, text):
    if not ok:
        raise RuntimeError(text)
    return ok


def assets():
    return unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)


def words(name, default=""):
    text = os.environ.get("GLOAM_BODY_" + name, "").strip()
    if not text:
        path = os.path.join(ART, name.lower() + ".txt")
        if os.path.isfile(path):
            with open(path, encoding="utf-8") as handle:
                text = handle.read().strip()
    return [w.strip() for w in (text or default).split(",") if w.strip()]


# ---------------------------------------------------------------- Export

def export_one(asset, path):
    task = unreal.AssetExportTask()
    task.object = asset
    task.filename = path
    task.automated = True
    task.prompt = False
    task.replace_identical = True
    options = unreal.FbxExportOption()
    options.set_editor_property("ascii", False)
    options.set_editor_property("collision", False)
    options.set_editor_property("level_of_detail", False)
    options.set_editor_property("export_preview_mesh", False)
    task.options = options
    need(unreal.Exporter.run_asset_export_task(task), "cannot export " + path + ": " + str(list(task.errors)))


def step_export():
    os.makedirs(WORK, exist_ok=True)
    export_one(need(assets().load_asset(MANNY + "/Meshes/SKM_Manny_Simple"), "no manny"), os.path.join(WORK, "Manny.fbx"))
    count = 0
    for path in assets().list_assets(MANNY + "/Anims", True, False):
        clip = assets().load_asset(path)
        if isinstance(clip, unreal.AnimSequence):
            name = clip.get_name()
            export_one(clip, os.path.join(WORK, name + ".fbx"))
            say("clip %s %.2f s" % (name, clip.get_editor_property("sequence_length")))
            count += 1
    say("exported %d clips" % count)


# ---------------------------------------------------------------- Import

def pipeline(kind):
    """Interchange settings: kind is mesh, clip or texture. Everything lands on the one shared skeleton."""
    pipe = unreal.InterchangeGenericAssetsPipeline()
    pipe.set_editor_property("bUseSourceNameForAsset", True)
    pipe.set_editor_property("bSceneNameSubFolder", False)
    pipe.set_editor_property("bAssetTypeSubFolders", False)
    look = pipe.get_editor_property("MaterialPipeline")
    look.set_editor_property("bImportMaterials", False)
    images = look.get_editor_property("TexturePipeline")
    images.set_editor_property("bImportTextures", kind == "texture")
    images.set_editor_property("bDetectNormalMapTexture", False)
    common = pipe.get_editor_property("CommonMeshesProperties")
    common.set_editor_property("bRecomputeNormals", False)
    common.set_editor_property("bRecomputeTangents", True)
    shared = pipe.get_editor_property("CommonSkeletalMeshesAndAnimationsProperties")
    if kind != "texture":
        shared.set_editor_property("Skeleton", need(assets().load_asset(SKELETON), "no skeleton"))
    shared.set_editor_property("bImportOnlyAnimations", kind == "clip")
    shape = pipe.get_editor_property("MeshPipeline")
    shape.set_editor_property("bImportStaticMeshes", False)
    shape.set_editor_property("bImportSkeletalMeshes", kind == "mesh")
    shape.set_editor_property("bCreatePhysicsAsset", False)
    shape.set_editor_property("bUpdateSkeletonReferencePose", False)
    moves = pipe.get_editor_property("AnimationPipeline")
    moves.set_editor_property("bImportAnimations", kind == "clip")
    return pipe


def bring(source, folder, kind, asset_class):
    need(os.path.isfile(source), "missing file " + source)
    stack = unreal.InterchangePipelineStackOverride()
    stack.add_pipeline(pipeline(kind))
    task = unreal.AssetImportTask()
    for name, value in dict(filename=source, destination_path=folder, automated=True, replace_existing=True, save=False,
                            options=stack).items():
        task.set_editor_property(name, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    made = [o for o in task.get_objects() if isinstance(o, asset_class)]
    need(len(made) == 1, "%s gave %s" % (source, [o.get_path_name() for o in task.get_objects()]))
    return made[0]


def save(asset):
    need(assets().save_loaded_asset(asset, False), "could not save " + asset.get_path_name())


# ---------------------------------------------------------------- Pictures

class Studio:
    """Lights, a floor and a camera in the commandlet's own empty world. Nothing is saved."""

    def __init__(self, width, height, plain=BODIES + "/M_GloamBody"):
        self.actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
        self.world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        self.target = unreal.RenderingLibrary.create_render_target2d(self.world, width, height,
                                                                    unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
        for yaw, pitch, power, colour in ((-38, -48, 5.0, (1.0, 0.86, 0.70)), (150, -30, 4.0, (0.45, 0.7, 1.0)), (10, -35, 0.9, (0.8, 0.9, 1.0))):
            sun = self.spawn(unreal.DirectionalLight, (0, 0, 500), (0, pitch, yaw))
            part = sun.get_component_by_class(unreal.DirectionalLightComponent)
            part.set_mobility(unreal.ComponentMobility.MOVABLE)
            part.set_intensity(power)
            part.set_light_color(unreal.LinearColor(*colour, 1.0))
            part.set_cast_shadows(pitch < -40)
        sky = self.spawn(unreal.SkyLight, (0, 0, 300)).get_component_by_class(unreal.SkyLightComponent)
        sky.set_mobility(unreal.ComponentMobility.MOVABLE)
        sky.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
        sky.set_editor_property("cubemap", unreal.load_asset("/Engine/MapTemplates/Sky/DaylightAmbientCubemap"))
        sky.set_intensity(0.6)
        floor = self.spawn(unreal.StaticMeshActor, (0, 0, -10)).static_mesh_component
        floor.set_mobility(unreal.ComponentMobility.MOVABLE)
        floor.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube"))
        floor.set_world_scale3d(unreal.Vector(60, 60, 0.2))
        ground = unreal.load_asset(plain)
        if ground:
            floor.create_dynamic_material_instance(0, ground).set_vector_parameter_value("Tint", unreal.LinearColor(0.055, 0.065, 0.075, 1))
        self.eye = self.spawn(unreal.SceneCapture2D, (0, 0, 0)).get_component_by_class(unreal.SceneCaptureComponent2D)
        self.eye.set_editor_property("texture_target", self.target)
        self.eye.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_TONE_CURVE_HDR)
        self.eye.set_editor_property("capture_every_frame", False)
        self.eye.set_editor_property("capture_on_movement", False)

    def spawn(self, kind, at, turn=(0, 0, 0)):
        """turn is roll, pitch, yaw."""
        return need(self.actors.spawn_actor_from_class(kind, unreal.Vector(*at), unreal.Rotator(*turn)), "no actor")

    def body(self, mesh, at, yaw=0.0):
        part = self.spawn(unreal.SkeletalMeshActor, at, (0, 0, yaw)).skeletal_mesh_component
        part.set_skeletal_mesh_asset(mesh)
        return part

    def shoot(self, look, pitch, yaw, distance, fov, path):
        """The camera stands at distance from look, seen along pitch and yaw."""
        turn = unreal.Rotator(0, pitch, yaw)
        at = unreal.Vector(*look) - turn.get_forward_vector() * distance
        self.eye.get_owner().set_actor_location_and_rotation(at, turn, False, False)
        self.eye.set_editor_property("fov_angle", fov)
        settings = self.eye.get_editor_property("post_process_settings")
        settings.set_editor_property("override_auto_exposure_method", True)
        settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
        settings.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
        settings.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
        settings.set_editor_property("override_auto_exposure_bias", True)
        settings.set_editor_property("auto_exposure_bias", 0.6)
        self.eye.set_editor_property("post_process_settings", settings)
        for _ in range(2):                                   # what is still loading or compiling is left out of a picture
            self.eye.capture_scene()
            unreal.AutomationLibrary.finish_loading_before_screenshot()
        for _ in range(12):                                  # a few times, so that lighting settles
            self.eye.capture_scene()
        folder, name = os.path.split(path)
        unreal.RenderingLibrary.export_render_target(self.world, self.target, folder, name)
        say("picture %s %s" % (path, os.path.isfile(path)))


def step_proof():
    """The first thing this package had to show: our own mesh, the engine's skeleton, a motion capture clip."""
    mesh = bring(os.path.join(WORK, "SK_Proof.fbx"), BODIES, "mesh", unreal.SkeletalMesh)
    say("%s on %s" % (mesh.get_path_name(), mesh.get_editor_property("skeleton").get_path_name()))
    manny = assets().load_asset(MANNY + "/Meshes/SKM_Manny_Simple")
    studio = Studio(1200, 700)
    ours, theirs = studio.body(mesh, (0, -90, 0)), studio.body(manny, (0, 90, 0))
    worst = 0.0
    for i in range(theirs.get_num_bones()):
        bone = theirs.get_bone_name(i)
        a, b = theirs.get_socket_transform(bone, unreal.RelativeTransformSpace.RTS_COMPONENT), ours.get_socket_transform(
            bone, unreal.RelativeTransformSpace.RTS_COMPONENT)
        gap = (a.translation - b.translation).length()
        turn = abs(a.rotation.angular_distance(b.rotation))
        if ours.get_bone_index(bone) < 0:
            say("missing " + str(bone))
        elif gap > 0.05 or turn > 0.02 or abs(b.scale3d.x - 1) > 0.001:
            say("%s differs: %.3f cm, %.3f rad, scale %s" % (bone, gap, turn, b.scale3d))
        worst = max(worst, gap)
    say("largest rest pose gap %.4f cm" % worst)
    for clip, time in (("Unarmed/Jog/MF_Unarmed_Jog_Fwd", 0.2), ("Unarmed/Attack/MM_Attack_01", 0.5)):
        move = need(assets().load_asset(MANNY + "/Anims/" + clip), clip)
        for part in (ours, theirs):
            part.override_animation_data(move, False, False, time, 1.0)
        studio.shoot((0, 0, 90), -25, 200, 500, 40, os.path.join(WORK, "proof_%s.png" % move.get_name()))


# ---------------------------------------------------------------- Materials

# Roughness, metal, own light and strength of the tiling weave of every slot. The colour sheets carry everything else.
SLOTS = {
    "Skin": (0.48, 0.0, 0.0, 0.25), "Cloth": (0.88, 0.0, 0.0, 0.8), "Leather": (0.55, 0.0, 0.0, 0.6), "Brass": (0.36, 0.85, 0.0, 0.2),
    "Steel": (0.42, 0.9, 0.0, 0.3), "Fur": (0.95, 0.0, 0.0, 0.5), "Bone": (0.6, 0.0, 0.0, 0.4), "Amber": (0.3, 0.0, 3.0, 0.0),
    "Teal": (0.3, 0.0, 2.5, 0.0)}


def bodies_wanted():
    only = words("ONLY")
    names = sorted(f[:-4] for f in os.listdir(ART) if f.startswith("SK_") and f.endswith(".fbx"))
    return [n for n in names if not only or n in only]


def made(name, folder, kind, factory):
    path = folder + "/" + name
    if assets().does_asset_exist(path):
        return need(assets().load_asset(path), "cannot load " + path)
    return need(unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, kind, factory), "cannot create " + path)


def build_master():
    """One material for all bodies. GloamBody.cpp drives Flash, GlowColour, GlowAmount and Dissolve."""
    m = made("M_GloamBody", BODIES, unreal.Material, unreal.MaterialFactoryNew())
    MEL.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    m.set_editor_property("opacity_mask_clip_value", 0.5)
    spot = [0]

    def node(kind, **values):
        spot[0] += 1
        e = MEL.create_material_expression(m, getattr(unreal, "MaterialExpression" + kind), -1800 + 220 * (spot[0] % 8), 160 * (spot[0] // 8))
        for key, value in values.items():
            e.set_editor_property(key, value)
        return e

    def wire(a, b, pin="", out=""):
        need(MEL.connect_material_expressions(a, out, b, pin), "cannot join %s to %s.%s" % (a.get_name(), b.get_name(), pin))

    def two(kind, a, b, outa="", outb="", **values):
        e = node(kind, **values)
        wire(a, e, "A", outa)
        wire(b, e, "B", outb)
        return e

    def scalar(name, value):
        return node("ScalarParameter", parameter_name=name, default_value=value)

    def colour(name, value):
        return node("VectorParameter", parameter_name=name, default_value=unreal.LinearColor(*value))

    def channels(a, text, out=""):
        e = node("ComponentMask", **{c: c in text for c in "rgba"})
        wire(a, e, "", out)
        return e

    def goes(a, slot, out=""):
        need(MEL.connect_material_property(a, out, slot), "cannot join to " + str(slot))
    P = unreal.MaterialProperty
    white = need(unreal.load_asset("/Engine/EngineResources/WhiteSquareTexture"), "no white")
    flat = need(unreal.load_asset("/Engine/EngineMaterials/FlatNormal"), "no flat normal")
    look = node("TextureSampleParameter2D", parameter_name="Look", texture=white)
    bump = node("TextureSampleParameter2D", parameter_name="Bump", texture=flat, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    weave = node("TextureSampleParameter2D", parameter_name="Weave", texture=flat, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    wire(node("TextureCoordinate", coordinate_index=1, u_tiling=2.0, v_tiling=2.0), weave, "UVs")

    base = two("Multiply", look, colour("Tint", (1, 1, 1, 1)), "RGB")
    goes(base, P.MP_BASE_COLOR)
    rough = two("Multiply", look, scalar("Rough", 0.8), "A")
    full = node("Saturate")
    wire(two("Multiply", rough, node("Constant", r=2.0)), full)
    goes(full, P.MP_ROUGHNESS)
    goes(scalar("Metal", 0.0), P.MP_METALLIC)

    # The tiling weave leans the baked normal a little further.
    lean = two("Multiply", channels(weave, "rg", "RGB"), scalar("WeaveStrength", 0.5))
    flatwise = two("Add", channels(bump, "rg", "RGB"), lean)
    goes(two("AppendVector", flatwise, channels(bump, "b", "RGB")), P.MP_NORMAL)

    # Light: what shines by itself, a rim in the colour of a state, and the flash of a hit.
    own = two("Multiply", base, scalar("Glow", 0.0))
    rim = node("Fresnel", exponent=2.2, base_reflect_fraction=0.12)
    state = two("Multiply", two("Multiply", colour("GlowColour", (1, 1, 1, 1)), scalar("GlowAmount", 0.0)), rim)
    struck = two("Multiply", node("Constant3Vector", constant=unreal.LinearColor(1.0, 0.9, 0.78, 1)), scalar("Flash", 0.0))

    # Dissolving: the sheets themselves serve as grain. The edge glows before it goes.
    grain = two("Add", two("Multiply", channels(look, "g", "RGB"), node("Constant", r=23.7)), two("Multiply", channels(bump, "r", "RGB"), node("Constant", r=7.3)))
    cut = node("Frac")
    wire(grain, cut)
    going = scalar("Dissolve", 0.0)
    left = two("Subtract", cut, two("Subtract", two("Multiply", going, node("Constant", r=1.03)), node("Constant", r=0.01)))
    goes(two("Add", left, node("Constant", r=0.5)), P.MP_OPACITY_MASK)
    near = node("Saturate")
    wire(two("Subtract", node("Constant", r=1.0), two("Multiply", left, node("Constant", r=9.0))), near)
    ember = two("Multiply", two("Multiply", near, going), node("Constant3Vector", constant=unreal.LinearColor(1.6, 0.62, 0.16, 1)))
    goes(two("Add", two("Add", own, state), two("Add", struck, ember)), P.MP_EMISSIVE_COLOR)

    for use in (unreal.MaterialUsage.MATUSAGE_SKELETAL_MESH, ):
        MEL.set_base_material_usage(m, use) if hasattr(MEL, "set_base_material_usage") else m.set_editor_property("used_with_skeletal_mesh", True)
    MEL.recompile_material(m)
    save(m)
    return m


def step_materials():
    there = BODIES + "/M_GloamBody"                           # building it needs -AllowCommandletRendering, using it does not
    master = assets().load_asset(there) if assets().does_asset_exist(there) else build_master()
    slots = {}
    path = os.path.join(ART, "slots.json")
    with open(path, encoding="utf-8") as handle:
        slots = json.load(handle)
    for body in bodies_wanted():
        short = body[3:]
        sheets = {}
        for kind in "CN":
            t = bring(os.path.join(ART, "T_%s_%s.png" % (short, kind)), BODIES, "texture", unreal.Texture2D)
            t.set_editor_property("srgb", kind == "C")
            t.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP if kind == "N"
                                  else unreal.TextureCompressionSettings.TC_BC7)
            t.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if kind == "N"
                                  else unreal.TextureGroup.TEXTUREGROUP_CHARACTER)
            t.set_editor_property("max_texture_size", 0 if body in SHARP else 1024)
            save(t)
            sheets[kind] = t
        for slot in slots[body]:
            rough, metal, glow, weave = SLOTS[slot]
            skin = made("MI_%s_%s" % (short, slot), BODIES, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            MEL.set_material_instance_parent(skin, master)
            MEL.set_material_instance_texture_parameter_value(skin, "Look", sheets["C"])
            MEL.set_material_instance_texture_parameter_value(skin, "Bump", sheets["N"])
            tile = assets().load_asset("/Game/Textures/T_%s_N" % slot) if assets().does_asset_exist("/Game/Textures/T_%s_N" % slot) else None
            if tile:
                MEL.set_material_instance_texture_parameter_value(skin, "Weave", tile)
            for name, value in dict(Rough=rough, Metal=metal, Glow=glow, WeaveStrength=weave if tile else 0.0).items():
                MEL.set_material_instance_scalar_parameter_value(skin, name, value)
            MEL.update_material_instance(skin)
            save(skin)
        say("materials of %s: %s" % (body, ", ".join(slots[body])))


def step_bodies():
    for body in bodies_wanted():
        mesh = bring(os.path.join(ART, body + ".fbx"), BODIES, "mesh", unreal.SkeletalMesh)
        need(mesh.get_editor_property("skeleton").get_path_name().startswith(SKELETON), body + " is on another skeleton")
        rows = mesh.get_editor_property("materials")
        out = []
        for row in rows:
            slot = str(row.get_editor_property("material_slot_name"))
            skin = assets().load_asset("%s/MI_%s_%s" % (BODIES, body[3:], slot))
            need(skin, "%s has no material for %s" % (body, slot))
            row.set_editor_property("material_interface", skin)
            out.append(row)
        mesh.set_editor_property("materials", out)
        save(mesh)
        say("%s: %d slots" % (body, len(out)))
    save(assets().load_asset(SKELETON))


def step_clips():
    only = words("ONLY")
    names = sorted(f[:-4] for f in os.listdir(ART) if f.startswith("A_") and f.endswith(".fbx"))
    for name in names:
        if only and name not in only:
            continue
        clip = bring(os.path.join(ART, name + ".fbx"), BODIES + "/Clips", "clip", unreal.AnimSequence)
        need(clip.get_name() == name, "%s landed as %s" % (name, clip.get_path_name()))
        save(clip)
        say("clip %s %.2f s" % (name, clip.get_editor_property("sequence_length")))


# ---------------------------------------------------------------- The art sheet

# mesh: where it is held, shift in the grip's own axes. The same numbers as HeldRows in Hero/GloamBody.cpp.
HELD = {
    "SM_HeldLampstaff": ("hand_r", (0, 0, 8)), "SM_HeldClapperMaul": ("hand_r", (0, 0, 28)), "SM_DiverHarpoon": ("hand_r", (0, 0, 26)),
    "SM_UsherMaul": ("hand_r", (0, 0, 18)), "SM_CantorReed": ("hand_r", (0, 0, 14)), "SM_ChimeBell": ("hand_r", (0, 0, -5)),
    "SM_HeldReelBow": ("hand_l", (-9, 0, 0)), "SM_HeldTideGlobe": ("palm", (2, 14, 2)), "SM_HeldTowerPlate": ("shoulder", (15, 0, -4)),
    "SM_HeldBarbQuiver": ("back", (17, 0, 2)), "SM_HeldWickKnives": ("hand_r", (0, 0, 20)), "SM_HeldSnuffLamp": ("side", (0, 0, 0)),
    "SM_HeldWindingKey": ("hand_r", (0, 0, 14)), "SM_HeldGearCase": ("pack", (0, 0, 0)), "SM_BailiffClub": ("hand_r", (0, 0, 23)),
    "SM_BailiffDoor": ("hand_l", (9.5, 0, 0)), "SM_PriestCrook": ("hand_r", (0, 0, 14)), "SM_RunnerBarrel": ("arms", (0, 0, 0)),
    "SM_ChoirBaton": ("hand_r", (0, 0, 32)), "SM_OrlaGlass": ("hand_r", (0, 0, 0)), "SM_BramHammer": ("hand_r", (0, 0, 15)),
    "SM_PellLoupe": ("hand_r", (0, 0, 9)), "SM_MarrowHook": ("hand_r", (0, 0, 16)), "SM_TobitMug": ("hand_r", (9, 0, 0))}
# On the trunk: bone, what lies ahead, and the place in the figure's own space.
TRUNK = {"side": ("pelvis", (-1, 0.3, 0), (-22.5, 5, 82)), "pack": ("spine_04", (0, -1, 0), (0, -22, 130)), "arms": ("spine_05", (0, 1, 0), (0, 31, 114))}

# Heroes are seen near and large; everybody else is content with half of it. Graphics memory is short.
SHARP = ("SK_Wizard", "SK_Bellwarden", "SK_Harrier", "SK_Wickblade", "SK_Clockwright",
         "SK_Tidecaller", "SK_Ashsmith", "SK_Thornkeeper", "SK_Stormrunner", "SK_Gravebinder")


DEEP, WIDE = 310.0, 235.0           # between the rows and the columns of the sheet, cm


def V(*a):
    return unreal.Vector(*a)


def frame(ahead, up, at):
    """A place with x ahead and z up; up is kept exactly."""
    return unreal.Transform(at, unreal.MathLibrary.make_rot_from_zx(up, ahead), V(1, 1, 1))


def seat_of(rest, where, shift):
    """Bone and the rest place of a held thing in the mesh's space. The same sums as UGloamBody::Hang."""
    shift = V(*shift)
    if where in ("hand_r", "hand_l", "palm"):
        s = "_r" if where == "hand_r" else "_l"
        wrist = rest["hand" + s].translation
        ahead = (rest["middle_01" + s].translation - wrist).normal()
        thumb = rest["index_01" + s].translation - rest["pinky_01" + s].translation
        thumb = (thumb - ahead * thumb.dot(ahead)).normal()
        out = ahead.cross(thumb)
        if out.dot(rest["middle_03" + s].translation - rest["middle_01" + s].translation) < 0:
            out = out * -1.0
        seat = frame(ahead, thumb, wrist + ahead * 8.2 + out * 2.6)
        if where == "palm":
            shift = V(shift.x, 0, shift.z) + seat.inverse_transform_direction(out) * shift.y
        bone = "hand" + s
    elif where == "shoulder":
        bone = "upperarm_l"
        top, low = rest["upperarm_l"].translation, rest["lowerarm_l"].translation
        along, out = (top - low).normal(), V(1, 0, 0.6)
        seat = frame((out - along * out.dot(along)).normal(), along, top + (low - top) * 0.35)
    elif where in TRUNK:
        bone, ahead, at = TRUNK[where]
        seat = frame(V(*ahead).normal(), V(0, 0, 1), V(*at))
    else:
        bone = "spine_04"
        up = V(-0.42, 0, 1).normal()
        seat = frame(V(0, -1, 0), up, rest[bone].translation)
    return bone, unreal.Transform(seat.transform_location(shift), seat.rotation.rotator(), V(1, 1, 1))


def still_clip(name, mesh, local):
    """A clip of one pose, never saved."""
    make = unreal.AnimSequenceFactory()
    make.set_editor_property("target_skeleton", mesh.get_editor_property("skeleton"))
    make.set_editor_property("preview_skeletal_mesh", mesh)
    clip = need(unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, BODIES + "/Clips", unreal.AnimSequence, make), "no clip " + name)
    mind = clip.controller
    mind.open_bracket("pose", False)
    mind.set_frame_rate(unreal.FrameRate(30, 1), False)
    mind.set_number_of_frames(unreal.FrameNumber(2), False)
    for bone, t in local.items():
        mind.add_bone_curve(bone, False)
        mind.set_bone_track_keys(bone, [t.translation] * 3, [t.rotation] * 3, [V(1, 1, 1)] * 3, False)
    mind.close_bracket(False)
    return clip


def step_sheet():
    """Every body in four moments, as poses.json has them (make_people.py -- poses), under the game's camera angle."""
    with open(os.path.join(WORK, "poses.json"), encoding="utf-8") as handle:
        poses = json.load(handle)
    names = [n for n in ("SK_Wizard", "SK_Bellwarden", "SK_Harrier", "SK_Diver", "SK_Cantor", "SK_Usher", "SK_Chime", "SK_Lampwright", "SK_Wickblade",
                         "SK_Clockwright", "SK_Bailiff", "SK_Priest", "SK_Runner", "SK_Choirmaster", "SK_Orla", "SK_Bram", "SK_Pell", "SK_Marrow", "SK_Tobit")
             if n in poses and (not words("ONLY") or n in words("ONLY"))]
    cell = 480
    studio = Studio(cell * len(names), int(cell * 4.35))
    for col, body in enumerate(names):
        mesh = need(assets().load_asset(BODIES + "/" + body), "no " + body)
        entry = poses[body]
        for row, shot in enumerate(entry["shots"]):
            at = V((1.5 - row) * DEEP, (col - (len(names) - 1) / 2) * WIDE, 0)
            home = unreal.Transform(at, unreal.Rotator(0, 0, 180 + 32 - 90), V(1, 1, 1))     # they look past the camera
            part = studio.body(mesh, (at.x, at.y, at.z))
            part.set_world_transform(home, False, False)
            rest, now, local = {}, {}, {}
            order = [str(part.get_bone_name(i)) for i in range(part.get_num_bones())]
            for bone in order:
                rest[bone] = part.get_socket_transform(bone, unreal.RelativeTransformSpace.RTS_COMPONENT)
            for bone in order:
                m = shot["bones"].get(bone)
                if not m:
                    m = shot["bones"].get(str(part.get_parent_bone(bone)), [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1])
                    shot["bones"][bone] = m
                # Rows of m: x' = m0 x + m1 y + m2 z + m3
                moved = unreal.Transform(V(m[3], m[7], m[11]), unreal.MathLibrary.make_rotation_from_axes(V(m[0], m[4], m[8]), V(m[1], m[5], m[9]), V(m[2], m[6], m[10])), V(1, 1, 1))
                now[bone] = rest[bone].multiply(moved)
                above = str(part.get_parent_bone(bone))
                local[bone] = now[bone].multiply(now[above].inverse()) if above in now else now[bone]
            part.override_animation_data(still_clip("Still_%s_%d" % (body, row), mesh, local), False, False, 0.0, 1.0)
            wrist = part.get_socket_transform("hand_r", unreal.RelativeTransformSpace.RTS_COMPONENT).translation
            gap = (wrist - now["hand_r"].translation).length()
            if gap > 0.1:
                say("%s %s: the hand is %.2f cm off" % (body, shot["clip"], gap))
            pair = [(entry["right"], ("hand_l", (0, 0, 20)))] if entry["right"] == "SM_HeldWickKnives" else []
            for thing, seating in [(t, HELD.get(t)) for t in (entry["right"], entry["left"])] + pair:
                shape = assets().load_asset("/Game/Meshes/" + thing) if thing and assets().does_asset_exist("/Game/Meshes/" + thing) else None
                if thing and not shape:
                    say("no mesh for " + thing)
                if not shape:
                    continue
                bone, seat = seat_of(rest, *seating)
                spot = seat.multiply(rest[bone].inverse()).multiply(now[bone]).multiply(home)
                held = studio.spawn(unreal.StaticMeshActor, (0, 0, 0)).static_mesh_component
                held.set_mobility(unreal.ComponentMobility.MOVABLE)
                held.set_static_mesh(shape)
                held.set_world_transform(spot, False, False)
    folder = os.path.join(PROJECT, "Docs", "ArtSheets")
    # Far away with a narrow lens: hardly any perspective between the rows.
    wide = WIDE * len(names) + 40
    far = 9000.0
    fov = 2 * math.degrees(math.atan(wide / 2 / far))
    unreal.SystemLibrary.execute_console_command(None, "r.Nanite 0")
    studio.shoot((0, 0, 70), -52, 0, far, fov, os.path.join(folder, (words("PICTURE") or ["v3_bodies"])[0] + ".png"))
    if words("CLOSE"):
        near = Studio.__new__(Studio)
        near.__dict__.update(studio.__dict__)
        near.target = unreal.RenderingLibrary.create_render_target2d(studio.world, 620, 720, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
        near.eye.set_editor_property("texture_target", near.target)
        for col, body in enumerate(names):
            for row in range(4):
                near.shoot(((1.5 - row) * DEEP, (col - (len(names) - 1) / 2) * WIDE, 95), -52, 0, 1500, 11, os.path.join(WORK, "close_%s_%d.png" % (body, row)))


def step_check():
    skeleton = need(assets().load_asset(SKELETON), "no skeleton")
    for body in bodies_wanted():
        mesh = need(assets().load_asset(BODIES + "/" + body), "no " + body)
        box = mesh.get_bounds().box_extent
        rows = [str(r.get_editor_property("material_interface").get_name()) for r in mesh.get_editor_property("materials")]
        say("%s %.0f x %.0f x %.0f cm, %s" % (body, box.x * 2, box.y * 2, box.z * 2, rows))
        need(mesh.get_editor_property("skeleton") == skeleton, body + " skeleton")
    count = 0
    for path in assets().list_assets(BODIES + "/Clips", False, False):
        if "/Still_" in path:                                # the sheet's one-pose clips, only in memory
            continue
        clip = assets().load_asset(path)
        need(clip.get_editor_property("sequence_length") > 0.3, path + " is empty")
        count += 1
    say("%d own clips" % count)


STEPS = dict(export=step_export, proof=step_proof, master=build_master, materials=step_materials, bodies=step_bodies, clips=step_clips, sheet=step_sheet, check=step_check)


def main():
    steps = words("STEPS")
    need(steps, "nothing to do: set GLOAM_BODY_STEPS or write Art/Bodies/steps.txt")
    for step in steps:
        need(step in STEPS, "unknown step " + step)
        STEPS[step]()
    say("BODIES OK: " + ", ".join(steps))


if __name__ == "__main__":
    main()
