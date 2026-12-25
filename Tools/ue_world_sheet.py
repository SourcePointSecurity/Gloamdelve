"""Pictures of our pieces put together as rooms, one per biome, rendered by Unreal with the game's camera and light.

Through the gate, with -More "-AllowCommandletRendering":
  GLOAM_SHEETS   rooms, comma separated: Halls,Kelp,Boiler,Reef,Star,Ink,Frost,Moor,Pieces,Use,Machines,Things,Crate   (default all)
  GLOAM_SHEET_OUT  folder (default Docs/ArtSheets); files are v3_<room>.png and v3_<room>_wide.png
The options may also stand in Saved/import.txt. Nothing is saved except the pictures.
"""
import math
import os
import random
import sys

import unreal

sys.dont_write_bytecode = True
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
sys.path.insert(0, os.path.join(PROJECT, "Tools"))
import ue_import as kit  # noqa: E402

CELL = 400.0
# Light as in AGloamFloorBuilder (World/GloamFloorBuilder.cpp, LookOf).
SETS = {
    # floors with weights, walls, low wall, pillar, light, light colour, mist, fill colour
    "Halls": dict(floors=("SM_FloorSlate", 5, "SM_Halls_FloorWorn", 3, "SM_FloorSilt", 1, "SM_FloorGrate", 1), centre="SM_Halls_FloorMosaic",
                  walls=("SM_WallSlate", "SM_WallPipes"), low="SM_WallLow", pillar="SM_Pillar", light="SM_LanternStand", lamp=(1.0, 0.58, 0.22),
                  candela=80, mist=(0.006, 0.030, 0.032), fill=(0.45, 0.72, 0.85), lux=2.3, key=(0.70, 0.84, 1.0), key_lux=1.7, bias=0.95,
                  props=("SM_Halls_Bookcase", "SM_Halls_Statue", "SM_Halls_Table", "SM_Halls_Rubble", "SM_Halls_Urn", "SM_SpecimenCrate", "SM_SeaChest",
                         "SM_BookPile", "SM_GrowthCluster")),
    "Kelp": dict(lamp=(0.50, 1.0, 0.52), candela=74, mist=(0.004, 0.040, 0.026), fill=(0.42, 0.82, 0.74), lux=2.5, key=(0.68, 1.0, 0.80),
                 key_lux=2.3, bias=1.05),
    "Boiler": dict(lamp=(1.0, 0.54, 0.27), candela=72, mist=(0.019, 0.012, 0.010), fill=(0.52, 0.62, 0.82), lux=2.9, key=(0.96, 0.88, 0.80),
                   key_lux=2.0, bias=0.95),
    "Reef": dict(lamp=(0.42, 0.78, 1.0), candela=82, mist=(0.022, 0.014, 0.042), fill=(0.56, 0.56, 0.95), lux=1.5, key=(0.90, 0.82, 1.0),
                 key_lux=1.2, bias=0.50),
    "Star": dict(lamp=(0.84, 0.92, 1.0), candela=80, mist=(0.004, 0.010, 0.040), fill=(0.44, 0.58, 1.0), lux=2.9, key=(0.86, 0.93, 1.0),
                 key_lux=2.7, bias=1.15),
    "Ink": dict(lamp=(1.0, 0.74, 0.42), candela=76, mist=(0.014, 0.012, 0.022), fill=(0.54, 0.60, 0.84), lux=2.1, key=(1.0, 0.92, 0.78),
                key_lux=1.9, bias=0.88),
    "Frost": dict(lamp=(0.66, 0.88, 1.0), candela=70, mist=(0.010, 0.030, 0.046), fill=(0.52, 0.74, 1.0), lux=2.1, key=(0.86, 0.95, 1.0),
                  key_lux=1.9, bias=0.76),
}
for name, look in SETS.items():
    if "floors" not in look:
        p = "SM_%s_" % name
        look.update(floors=(p + "Floor", 5, p + "FloorAlt", 2), centre=p + "FloorPath", walls=(p + "Wall", p + "WallAlt"), low=p + "WallLow",
                    pillar=p + "Pillar", light=p + "Light", props=(p + "Big", p + "Tall", p + "Low", p + "Clutter", p + "Breakable", p + "Breakable",
                                                                  p + "Clutter", p + "Low", p + "Tall"))
HOME = dict(lamp=(1.0, 0.62, 0.28), candela=60, mist=(0.007, 0.016, 0.032), fill=(0.38, 0.54, 0.95), lux=2.1, key=(0.64, 0.78, 1.0), key_lux=2.4,
            bias=1.05)
PIECES = ("SM_WhaleSkull", "SM_Fountain", "SM_FrozenFountain", "SM_PressEngine", "SM_PumpEngine", "SM_BookTower", "SM_InkVat", "SM_GlobeStand", "SM_AnchorFallen",
          "SM_DivingSuit", "SM_OrganPipes", "SM_Gears", "SM_StageCurtain", "SM_SeatRow", "SM_IceBlock", "SM_WhaleRib")
USE = ("SM_Lever", "SM_OilBarrel", "SM_RollBarrel", "SM_ChoirBell", "SM_SmugglerCart", "SM_TallMirror", "SM_ChartMark", "SM_TurnLight", "SM_Chandelier",
       "SM_PaperLantern", "SM_HazardInkHand", "SM_HazardIce", "SM_HazardIcicle", "SM_Icicles", "SM_LootLens", "SM_CritterCat")
MACHINES = ("SM_MachTurretBase", "SM_MachMouse", "SM_MachCoilPost", "SM_MachEngineBody", "SM_MachMagnet", "SM_MachPlanet", "SM_FxLamp", "SM_FxKnife",
            "SM_FxHook", "SM_FxChainLink", "SM_LootLens", "SM_CritterCat")
THINGS = ("SM_SpecimenCrate", "SM_SpecimenLid", "SM_SeaChest", "SM_SeaChestLid", "SM_TraderBarge", "SM_TraderFolk", "SM_BeastNest", "SM_WispLantern",
          "SM_VaultDoor", "SM_Shrine", "SM_HazardVent", "SM_HazardSnare", "SM_HazardShards", "SM_HazardCoil", "SM_HazardRift", "SM_ArrivalPlate",
          "SM_DescentHatch", "SM_SealedCabinet", "SM_UnwoundClock", "SM_VigilLamp", "SM_TinkersBench", "SM_MurkyFont", "SM_Telescope", "SM_BrokenDial",
          "SM_BitWood", "SM_BitPot", "SM_BitGlass", "SM_BitStone", "SM_BitMetal", "SM_CritterCrab", "SM_CritterFish", "SM_CritterMoth", "SM_CritterRat")

spawned = []


def actors():
    return unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def spawn(kind, at, turn=(0.0, 0.0, 0.0)):
    actor = actors().spawn_actor_from_class(kind, unreal.Vector(*at), unreal.Rotator(roll=turn[0], pitch=turn[1], yaw=turn[2]))
    spawned.append(actor)
    return actor


def put(mesh, at, yaw=0.0, size=1.0, turn=None):
    path = "%s/%s" % (kit.MESHES, mesh)
    if not kit.assets().does_asset_exist(path):
        kit.say("sheet: no " + mesh)
        return None
    actor = spawn(unreal.StaticMeshActor, at, turn or (0.0, 0.0, yaw))
    part = actor.static_mesh_component
    part.set_mobility(unreal.ComponentMobility.MOVABLE)
    part.set_static_mesh(kit.assets().load_asset(path))
    actor.set_actor_scale3d(unreal.Vector(size, size, size))
    return actor


def lamp(at, colour, candela=60.0, radius=1100.0, shadow=True):
    light = spawn(unreal.PointLight, at).point_light_component
    light.set_mobility(unreal.ComponentMobility.MOVABLE)
    light.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    light.set_intensity(candela)
    light.set_light_color(unreal.LinearColor(*colour, 1.0))
    light.set_attenuation_radius(radius)
    light.set_editor_property("source_radius", 8.0)
    light.set_cast_shadows(shadow)
    light.set_volumetric_scattering_intensity(1.0)


def stage(look):
    for turn, colour, lux, shadow in (((0.0, -58.0, 20.0), look["fill"], look["lux"], False), ((0.0, -47.0, 104.0), look["key"], look["key_lux"], True)):
        sun = spawn(unreal.DirectionalLight, (0, 0, 500), turn).light_component
        sun.set_mobility(unreal.ComponentMobility.MOVABLE)
        sun.set_intensity(lux)
        sun.set_light_color(unreal.LinearColor(*colour, 1.0))
        sun.set_cast_shadows(shadow)
    fog = spawn(unreal.ExponentialHeightFog, (0, 0, 0)).component
    fog.set_editor_property("fog_density", 0.035)
    fog.set_editor_property("fog_height_falloff", 0.35)
    fog.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(*look["mist"], 1.0))


def camera(look, target, back, pitch=-52.0, yaw=45.0, fov=50.0, size=(1600, 900)):
    p, y = math.radians(pitch), math.radians(yaw)
    ahead = (math.cos(p) * math.cos(y), math.cos(p) * math.sin(y), math.sin(p))
    eye = [t - a * back for t, a in zip(target, ahead)]
    part = spawn(unreal.SceneCapture2D, eye, (0.0, pitch, yaw)).capture_component2d
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    film = unreal.RenderingLibrary.create_render_target2d(world, size[0], size[1], unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
    part.set_editor_property("texture_target", film)
    part.set_editor_property("fov_angle", fov)
    part.set_editor_property("capture_source", unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    part.set_editor_property("capture_every_frame", False)
    part.set_editor_property("capture_on_movement", False)
    part.set_editor_property("always_persist_rendering_state", True)
    grade = part.get_editor_property("post_process_settings")
    # AGloamFloorBuilder holds the exposure at EV 0.5 with a bias. The same strength, set by hand: 1 / (1.2 x 2^(0.5 - bias)).
    for key, value in dict(auto_exposure_method=unreal.AutoExposureMethod.AEM_MANUAL, auto_exposure_apply_physical_camera_exposure=False,
                           auto_exposure_bias=look["bias"] - 0.5 - math.log2(1.2), bloom_intensity=0.6, vignette_intensity=0.3,
                           motion_blur_amount=0.0).items():
        grade.set_editor_property("override_" + key, True)
        grade.set_editor_property(key, value)
    grade.set_editor_property("override_dynamic_global_illumination_method", True)
    grade.set_editor_property("dynamic_global_illumination_method", unreal.DynamicGlobalIlluminationMethod.LUMEN)
    grade.set_editor_property("override_reflection_method", True)
    grade.set_editor_property("reflection_method", unreal.ReflectionMethod.LUMEN)
    part.set_editor_property("post_process_settings", grade)
    part.set_editor_property("post_process_blend_weight", 1.0)
    return world, part, film


def shoot(world, part, film, folder, name, frames=70):
    # Without this the first pictures show only fog: things whose shaders are not ready are left out.
    for _ in range(2):
        part.capture_scene()
        unreal.AutomationLibrary.finish_loading_before_screenshot()
    for _ in range(frames):                                   # Lumen and the anti-aliasing gather over many frames
        part.capture_scene()
    unreal.RenderingLibrary.export_render_target(world, film, folder, name + ".png")
    kit.say("picture " + name)


def room(name, look, cells=5):
    rng = random.Random(name)
    half = (cells - 1) / 2
    weights = look["floors"]
    bag = [m for m, n in zip(weights[::2], weights[1::2]) for _ in range(n)]
    for i in range(cells):
        for j in range(cells):
            mesh = look["centre"] if (i == j == int(half)) or (name != "Halls" and i == int(half)) else rng.choice(bag)
            put(mesh, ((i - half) * CELL, (j - half) * CELL, 0), 90.0 * rng.randint(0, 3) if mesh != look["centre"] else 0.0)
    edge = cells * CELL / 2 + 20
    for i in range(cells):
        at = (i - half) * CELL
        put(look["walls"][1 if i % 2 else 0], (edge, at, 0), 180.0)
        put(look["walls"][1 if i % 3 == 2 else 0], (at, edge, 0), -90.0)
        put(look["low"], (-edge, at, 0), 0.0)
        put(look["low"], (at, -edge, 0), 90.0)
    for x, y in ((-1, 1), (1, 1), (1, -1)):
        put(look["pillar"], (x * CELL, y * CELL, 0), rng.uniform(0, 360) if name != "Halls" else 0.0)
    for x, y in ((edge - 60, 0), (0, edge - 60), (edge - 60, -780), (-780, edge - 60), (-560, -560)):
        put(look["light"], (x, y, 0), rng.uniform(0, 360))
        lamp((x - 20, y - 20, 185), look["lamp"], look["candela"])
    spots = [(edge - 90, 420, 180), (420, edge - 90, -90), (-430, 640, 200), (520, -430, 30), (-160, 260, 15), (190, 40, 25), (60, 330, 70),
             (640, -160, 100), (-420, 90, 300)]
    for mesh, (x, y, yaw) in zip(look["props"], spots):
        put(mesh, (x, y, 0), yaw)
    if name == "Halls":
        put("SM_SpecimenLid", (190, 40, 90), 25)
        put("SM_SeaChestLid", (60, 330, 55), 70)
    # The hero's lantern.
    lamp((-60, -80, 130), (1.0, 0.80, 0.55), 26.0, 900.0)


def grid(meshes, columns, step, floor="SM_FloorSlate", size=1.0, tiles=7):
    """The pieces side by side on a floor, turned a little towards the camera."""
    for i in range(tiles):
        for j in range(tiles):
            put(floor, ((i - (tiles - 1) / 2) * CELL, (j - (tiles - 1) / 2) * CELL, 0), 90.0 * ((i * 3 + j) % 4))
    rows = (len(meshes) + columns - 1) // columns
    lift = {"SM_Chandelier": 260, "SM_PaperLantern": 210, "SM_HazardIcicle": 240, "SM_Icicles": 200, "SM_MachEngineBody": 105, "SM_MachPlanet": 80, "SM_FxLamp": 24,
            "SM_FxKnife": 20, "SM_FxHook": 20, "SM_FxChainLink": 20, "SM_RollBarrel": 65}
    for index, mesh in enumerate(meshes):
        a, b = index % columns, index // columns
        put(mesh, ((b - (rows - 1) / 2) * step, (a - (columns - 1) / 2) * step, lift.get(mesh, 0) * size + 1), 215.0, size)
        if mesh == "SM_MachTurretBase":
            put("SM_MachTurretHead", ((b - (rows - 1) / 2) * step, (a - (columns - 1) / 2) * step, 82 * size), 215.0, size)
        if mesh == "SM_Lever":
            put("SM_LeverArm", ((b - (rows - 1) / 2) * step, (a - (columns - 1) / 2) * step, 78 * size), 215.0, size)
        if mesh == "SM_MachEngineBody":
            x, y = (b - (rows - 1) / 2) * step, (a - (columns - 1) / 2) * step
            for s in (-1, 1):
                way = math.radians(215.0)
                for part, side, z in (("SM_MachEngineLeg", 16, 66), ("SM_MachEngineArm", 48, 118)):
                    put(part, (x - math.sin(way) * side * s * size, y + math.cos(way) * side * s * size, z * size), 215.0, size)
    reach = step * columns / 2
    for x in (-reach * 0.5, reach * 0.5):
        for y in (-reach * 0.6, reach * 0.6):
            lamp((x, y, 380), (1.0, 0.86, 0.70), 40.0, 1500.0)


def mooring():
    """A corner of the harbour, as GloamMooring.cpp sets it out."""
    put("SM_Moor_Water", (0, 0, -60))
    rng = random.Random(3)
    for i in range(-3, 3):
        for j in range(-3, 3):
            if (i, j) not in ((-3, -3), (-3, -2), (-2, -3)):
                put("SM_Moor_RaftWorn" if rng.random() < 0.25 else "SM_Moor_Raft", ((i + 0.5) * CELL, (j + 0.5) * CELL, 0), 90.0 * rng.randint(0, 3))
    for mesh, x, y, z, yaw in (("SM_Moor_FirePit", 0, 0, 0, 20), ("SM_Moor_Forge", 1040, -500, 0, 180), ("SM_Moor_LensBench", 1080, 60, 0, 180),
                               ("SM_Moor_ChartTable", 1060, 560, 0, 180), ("SM_Moor_Stall", -420, 1040, 0, -90), ("SM_Moor_Gramophone", -90, 1090, 0, -80),
                               ("SM_Moor_StashChest", 300, 1080, 0, -90), ("SM_Moor_Bell", -620, -620, 20, 45), ("SM_Moor_Gantry", -620, -620, 0, -45),
                               ("SM_Moor_Barrels", 1080, -880, 0, 40), ("SM_Moor_Nets", -1040, 420, 0, 15), ("SM_Moor_Boat", 640, -1330, -48, 10),
                               ("SM_Moor_Hut", 860, 1500, -6, -90), ("SM_Moor_RaftWorn", 760, 1400, -6, 90), ("SM_Moor_RaftWorn", 1160, 1400, -6, 0),
                               ("SM_CritterCat", 150, -190, 0, 130), ("SM_CritterGull", 380, -260, 160, 60)):
        put(mesh, (x, y, z), yaw)
    for a in (75, 140, 205, 290):
        put("SM_Moor_Seat", (190 * math.cos(math.radians(a)), 190 * math.sin(math.radians(a)), 0), a)
    for along in (-1000, -600, -200, 200, 600, 1000):
        put("SM_Moor_Rail", (1185, along, 0), 180)
    for along in (-800, -400, 0, 400, 800):
        put("SM_Moor_LampString", (1170, along, 330), 0)
        put("SM_Moor_LampString", (along, 1170, 330), 90)
        lamp((1130, along, 270), HOME["lamp"], 18.0, 600.0, False)
    for at in (-1180, -780, -380, 20, 420, 820, 1180):
        put("SM_Moor_Post", (1170, at, 0), 0)
        put("SM_Moor_Post", (at, 1170, 0), 0)
    lamp((0, 0, 80), (1.0, 0.45, 0.14), 90.0, 1100.0)
    lamp((-620, -620, 190), HOME["lamp"], 40.0, 700.0)
    lamp((940, -500, 170), (1.0, 0.42, 0.12), 50.0, 700.0)
    lamp((-420, 940, 190), HOME["lamp"], 40.0, 700.0)


def things():
    rows, x = 6, 0
    for i in range(7):
        for j in range(7):
            put("SM_FloorSlate", ((i - 3) * CELL, (j - 3) * CELL, 0), 90.0 * ((i * 3 + j) % 4))
    for index, mesh in enumerate(THINGS):
        a, b = index % rows, index // rows
        small = mesh.startswith(("SM_Bit", "SM_Critter"))
        put(mesh, ((a - 2.5) * 340, (b - 2.5) * 340, 60 if mesh in ("SM_WispLantern", "SM_CritterFish", "SM_CritterMoth") else (8 if small else 1)), 215.0,
            3.0 if small else 1.0)
    for a in (-600, 600):
        for b in (-600, 600):
            lamp((a, b, 420), (1.0, 0.86, 0.70), 30.0, 1400.0)


def crates():
    """Close by: the specimen crate shut, the same one half open, and the sea chest."""
    for i in range(3):
        for j in range(3):
            put("SM_FloorSlate", ((i - 1) * CELL, (j - 1) * CELL, 0), 90.0 * ((i + j) % 4))
    put("SM_SpecimenCrate", (-85, 85, 0), 235)
    put("SM_SpecimenLid", (-85, 85, 90), 235)
    put("SM_SpecimenCrate", (30, -30, 0), 215)
    put("SM_SpecimenLid", (56, -12, 104), turn=(0.0, 24.0, 215.0))
    put("SM_SeaChest", (110, -160, 0), 210)
    put("SM_SeaChestLid", (110, -160, 55), 210)
    lamp((-190, -120, 230), SETS["Halls"]["lamp"], 45.0)


def main():
    want = [w.strip() for w in kit.option("GLOAM_SHEETS").split(",") if w.strip()] or [*SETS, "Moor", "Pieces", "Use", "Machines", "Things", "Crate"]
    folder = kit.option("GLOAM_SHEET_OUT") or os.path.join(PROJECT, "Docs", "ArtSheets")
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    # Nanite sends for detail from frame to frame, and here there are no frames, so the full meshes are drawn instead.
    unreal.SystemLibrary.execute_console_command(None, "r.Nanite 0")
    levels.load_level(kit.MAP)
    for name in want:
        look = HOME if name == "Moor" else SETS.get(name, SETS["Halls"])
        stage(look)
        if name == "Things":
            things()
            shots = (("v3_things", (0, 0, 40), 2350.0, 50.0),)
        elif name == "Moor":
            mooring()
            shots = (("v3_moor", (60, 60, 40), 1500.0, 50.0), ("v3_moor_wide", (140, 140, 40), 3300.0, 50.0), ("v3_moor_bell", (-560, -560, 150), 1500.0, 50.0))
        elif name == "Pieces":
            grid(PIECES, 4, 560.0, tiles=9)
            shots = (("v3_pieces", (0, 0, 90), 3000.0, 50.0),)
        elif name == "Use":
            grid(USE, 4, 340.0)
            shots = (("v3_use", (0, 0, 90), 1900.0, 50.0),)
        elif name == "Machines":
            grid(MACHINES, 4, 330.0, size=2.0)
            shots = (("v3_machines", (0, 0, 90), 1500.0, 50.0),)
        elif name == "Crate":
            crates()
            shots = (("v3_crate", (0, 0, 50), 520.0, 50.0),)
        else:
            room(name, look)
            shots = (("v3_" + name.lower(), (0, 0, 60), 1500.0, 50.0), ("v3_%s_wide" % name.lower(), (120, 120, 40), 2700.0, 50.0))
        for file, at, back, fov in shots:
            world, part, film = camera(look, at, back, fov=fov)
            shoot(world, part, film, folder, file)
        for actor in spawned:
            actors().destroy_actor(actor)
        spawned.clear()
        unreal.SystemLibrary.collect_garbage()
    for mesh in ("SM_FloorSlate", "SM_SpecimenCrate"):
        kit.say("%s has %d triangles" % (mesh, kit.assets().load_asset(kit.MESHES + "/" + mesh).get_num_triangles(0)))
    kit.say("SHEETS OK")


main()
