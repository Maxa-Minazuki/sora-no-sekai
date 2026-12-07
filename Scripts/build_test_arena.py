"""Builds /Game/Maps/TestArena — the island of Kazemura, floating above a sea of clouds.

Uses the Quaternius CC0 nature/props (imported by import_env.py) scattered with ASoraScatter,
a red torii gate with the sky rift, shrine ruins, the elder's market corner and drifting sakura petals.

Run (editor closed):
  UnrealEditor-Cmd.exe SoraNoSekai.uproject -run=pythonscript -script=Scripts/build_test_arena.py
"""
import math
import os
import random
import sys

import unreal

sys.path.append(os.path.dirname(os.path.abspath(__file__)))
import build_materials  # noqa: E402,F401  (rebuilds code materials first)

MAP_PATH = "/Game/Maps/TestArena"
ISLAND_Z = 250000.0  # 2.5 km up; clouds sit below the island
ISLAND_R = 3000.0
EXPOSURE = float(os.environ.get("SORA_EXPOSURE", "0.0"))
random.seed(7)

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
    unreal.EditorAssetLibrary.delete_asset(MAP_PATH)
level_editor.new_level(MAP_PATH)


def mat(name):
    return unreal.load_asset(f"/Game/Sora/Materials/{name}")


def env_mat(name):
    return unreal.load_asset(f"/Game/Sora/Env/Materials/{name}")


def nature(name):
    return unreal.load_asset(f"/Game/Sora/Env/Nature/SM_{name}")


def prop(name):
    return unreal.load_asset(f"/Game/Sora/Env/Props/SM_{name}")


def spawn(cls, loc=(0, 0, 0), rot=(0, 0, 0), label=None):
    """rot is (pitch, yaw, roll); unreal.Rotator's positional order is (roll, pitch, yaw)."""
    actor = actors.spawn_actor_from_class(
        cls,
        unreal.Vector(loc[0], loc[1], ISLAND_Z + loc[2]),
        unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]),
    )
    if label:
        actor.set_actor_label(label)
    return actor


def shape(mesh, loc, scale, label, material, rot=(0, 0, 0)):
    actor = spawn(unreal.StaticMeshActor, loc, rot, label)
    comp = actor.static_mesh_component
    comp.set_static_mesh(unreal.load_asset(f"/Engine/BasicShapes/{mesh}"))
    comp.set_material(0, mat(material))
    actor.set_actor_scale3d(unreal.Vector(*scale))
    return actor


def place(mesh, loc, height, label, rot_yaw=None, materials=None, collide=True):
    """Places one static mesh scaled to a target height (cm)."""
    if not mesh:
        unreal.log_warning("SORA: missing mesh for " + label)
        return None
    actor = spawn(unreal.StaticMeshActor, loc, (0, random.uniform(0, 360) if rot_yaw is None else rot_yaw, 0), label)
    comp = actor.static_mesh_component
    comp.set_static_mesh(mesh)
    size = mesh.get_bounding_box().max.z - mesh.get_bounding_box().min.z
    s = height / max(size, 1.0)
    actor.set_actor_scale3d(unreal.Vector(s, s, s))
    for slot, m in (materials or {}).items():
        comp.set_material(slot, m)
    if not collide:  # flat decor (path stones): auto-generated hulls are taller than the mesh and block walking
        comp.set_collision_profile_name("NoCollision")
        comp.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    return actor


# Areas kept clear of vegetation: the path, the elder's corner, the gate, the arena.
EXCLUDE = [unreal.Vector(0, y, 230) for y in range(-2500, 400, 180)]
EXCLUDE += [unreal.Vector(80, -1950, 420), unreal.Vector(0, 300, 380), unreal.Vector(0, 1050, 760)]


def scatter(label, mesh, count, inner, outer, hmin, hmax, seed, center=(0, 0), shadow=False, collide=False,
            override=None, slot=-1, cull=9000.0, exclude=True, sink=2.0):
    if not mesh:
        unreal.log_warning("SORA: missing scatter mesh " + label)
        return
    a = spawn(unreal.SoraScatter.static_class(), (center[0], center[1], 0), label=label)
    a.set_editor_property("mesh", mesh)
    a.set_editor_property("count", count)
    a.set_editor_property("inner_radius", inner)
    a.set_editor_property("outer_radius", outer)
    a.set_editor_property("min_height", hmin)
    a.set_editor_property("max_height", hmax)
    a.set_editor_property("seed", seed)
    a.set_editor_property("cast_shadow", shadow)
    a.set_editor_property("collide", collide)
    a.set_editor_property("cull_distance", cull)
    a.set_editor_property("sink", sink)
    if override:
        a.set_editor_property("override_material", override)
        a.set_editor_property("override_slot", slot)
    if exclude:
        a.set_editor_property("exclusions", EXCLUDE)


# ------------------------------------------------------------------ island body
shape("Cylinder", (0, 0, -150), (ISLAND_R / 50, ISLAND_R / 50, 3), "Island_Top", "MI_GroundGrass")
shape("Cylinder", (0, 0, -330), (ISLAND_R / 50 + 1, ISLAND_R / 50 + 1, 1), "Island_Soil", "MI_GroundSoil")
shape("Cone", (0, 0, -1850), (ISLAND_R / 50 - 2, ISLAND_R / 50 - 2, 30), "Island_Rock", "MI_Rock", rot=(180, 0, 0))
shape("Cone", (1100, -900, -2900), (22, 22, 20), "Island_Rock_B", "MI_Rock", rot=(180, 0, 0))

# Gentle grassy mounds
for i in range(10):
    a = random.uniform(0, math.tau)
    r = random.uniform(1300, 2600)
    s = random.uniform(4, 7)
    shape("Sphere", (math.cos(a) * r, math.sin(a) * r, -60), (s, s, s * 0.22), f"Mound_{i}", "MI_GroundGrass")

# ------------------------------------------------------------------ stone path (village -> torii)
path_mesh = nature("RockPath_Square_Wide")
for i, y in enumerate(range(-2350, 250, 165)):
    place(path_mesh, (random.uniform(-25, 25), y, 1), 22, f"Path_{i}", rot_yaw=random.choice([0, 90, 180, 270]) + random.uniform(-8, 8), collide=False)
    if i % 3 == 0:
        place(nature(f"RockPath_Round_Small_{1 + i % 3}"), (random.choice([-120, 120]), y + 60, 1), 14, f"PathSide_{i}", collide=False)

# ------------------------------------------------------------------ torii gate + rift
def torii(x, y, label):
    for side in (-1, 1):
        shape("Cylinder", (x + side * 260, y, 300), (0.55, 0.55, 6), f"{label}_Pillar_{side}", "MI_ToriiRed")
        shape("Cylinder", (x + side * 260, y, 20), (0.75, 0.75, 0.4), f"{label}_Base_{side}", "MI_ToriiBlack")
    shape("Cube", (x, y, 560), (6.6, 0.5, 0.35), f"{label}_Nuki", "MI_ToriiRed")      # lower tie beam
    shape("Cube", (x, y, 640), (7.6, 0.7, 0.3), f"{label}_Shimaki", "MI_ToriiRed")   # upper beam
    shape("Cube", (x, y, 672), (8.4, 0.8, 0.18), f"{label}_Kasagi", "MI_ToriiBlack") # black cap
    shape("Cube", (x, y, 600), (0.35, 0.45, 0.6), f"{label}_Gakuzuka", "MI_ToriiRed")


torii(0, 300, "Torii")
torii(0, -1450, "Torii_Small")

# ------------------------------------------------------------------ shrine ruins around the arena
def pillar(x, y, h, label):
    shape("Cylinder", (x, y, h * 50), (0.8, 0.8, h), label, "MI_Ruin")
    shape("Cube", (x, y, h * 100 + 15), (1.1, 1.1, 0.3), label + "_Cap", "MI_Ruin")


for i, ang in enumerate(range(0, 360, 36)):
    a = math.radians(ang + 10)
    if abs(math.degrees(a) % 360 - 270) < 25:
        continue  # leave the entrance toward the torii open
    pillar(math.cos(a) * 820, 1050 + math.sin(a) * 820, random.choice([2, 3, 4, 5]), f"Column_{i}")
for i in range(6):
    a = random.uniform(0, math.tau)
    place(nature(f"Rock_Medium_{1 + i % 3}"), (math.cos(a) * 980, 1050 + math.sin(a) * 980, 0), random.uniform(80, 160), f"ArenaRock_{i}")

# ------------------------------------------------------------------ the elder's market corner
stall = place(prop("Stall_Empty"), (-480, -1980, 0), 330, "Market_Stall", rot_yaw=80)
place(prop("Stall_Cart_Empty"), (520, -2120, 0), 240, "Market_Cart", rot_yaw=-100)
for i, (x, y, name, h) in enumerate([(-300, -2150, "Barrel", 110), (-250, -2230, "Barrel_Apples", 110),
                                      (-620, -1820, "Crate_Wooden", 80), (-640, -1730, "FarmCrate_Apple", 60),
                                      (380, -1900, "Bench", 90), (360, -2250, "Vase_4", 70),
                                      (-520, -2210, "Bucket_Wooden_1", 50), (600, -1950, "FarmCrate_Carrot", 60)]):
    place(prop(name), (x, y, 0), h, f"Market_{name}_{i}")
for i, (x, y) in enumerate([(-180, -1600), (180, -1600), (-180, -900), (180, -900), (-180, -200), (180, -200)]):
    shape("Cylinder", (x, y, 90), (0.12, 0.12, 1.8), f"LanternPost_{i}", "MI_Wood")
    place(prop("Lantern_Wall"), (x, y, 175), 55, f"Lantern_{i}", rot_yaw=0)
    light = spawn(unreal.PointLight, (x, y, 190), label=f"LanternLight_{i}")
    lc = light.light_component
    lc.set_editor_property("intensity", 25.0)
    lc.set_editor_property("light_color", unreal.Color(255, 180, 110, 255))
    lc.set_editor_property("attenuation_radius", 600.0)
    lc.set_editor_property("cast_shadows", False)

# ------------------------------------------------------------------ trees
sakura_leaf = env_mat("MI_LeavesTwistedtree_Sakura")
sakura_leaf2 = env_mat("MI_LeavesNormaltree_Sakura")
# Landmark sakura framing the path and the shrine
for i, (x, y, h) in enumerate([(-520, -1250, 900), (540, -1050, 820), (-620, -300, 980), (650, 50, 900),
                                (-900, 900, 1050), (950, 1300, 950), (-400, -2550, 800), (700, -2600, 760)]):
    place(nature(f"TwistedTree_{1 + i % 5}"), (x, y, -5), h, f"Sakura_{i}", materials={1: sakura_leaf})
scatter("Scatter_SakuraRing", nature("TwistedTree_2"), 14, 1500, 2500, 750, 1050, 11, shadow=True, collide=True,
        override=sakura_leaf, slot=1)
scatter("Scatter_CommonTrees", nature("CommonTree_3"), 12, 1700, 2750, 800, 1150, 12, shadow=True, collide=True)
scatter("Scatter_CommonTrees2", nature("CommonTree_1"), 8, 1900, 2800, 800, 1100, 13, shadow=True, collide=True,
        override=sakura_leaf2, slot=1)
scatter("Scatter_Pines", nature("Pine_2"), 6, 2400, 2900, 1000, 1400, 14, shadow=True, collide=True)

# ------------------------------------------------------------------ ground cover
scatter("Scatter_Grass", nature("Grass_Common_Short"), 2200, 0, 2900, 25, 45, 21, cull=6000.0)
scatter("Scatter_GrassTall", nature("Grass_Wispy_Tall"), 700, 300, 2900, 45, 80, 22, cull=6000.0)
scatter("Scatter_Flowers3", nature("Flower_3_Group"), 260, 0, 2800, 30, 50, 23, cull=5000.0)
scatter("Scatter_Flowers4", nature("Flower_4_Group"), 260, 0, 2800, 30, 50, 24, cull=5000.0)
scatter("Scatter_Clover", nature("Clover_1"), 300, 0, 2800, 15, 25, 25, cull=4000.0)
scatter("Scatter_Ferns", nature("Fern_1"), 160, 1200, 2900, 60, 110, 26, cull=6000.0)
scatter("Scatter_Bushes", nature("Bush_Common_Flowers"), 70, 1000, 2900, 90, 160, 27, shadow=True)
scatter("Scatter_Mushrooms", nature("Mushroom_Common"), 60, 1500, 2900, 15, 30, 28, cull=3000.0)
scatter("Scatter_Pebbles", nature("Pebble_Round_2"), 140, 0, 2900, 10, 25, 29, cull=4000.0)
scatter("Scatter_Rocks", nature("Rock_Medium_2"), 22, 2300, 2950, 90, 220, 30, shadow=True, collide=True)

# ------------------------------------------------------------------ floating islets with trees
for i, (x, y, z, s) in enumerate([(4400, 1200, 400, 6), (-4200, -1900, -300, 8), (1500, 4800, 700, 5),
                                  (-1200, -5000, 150, 7), (-4800, 3100, 1000, 4)]):
    shape("Cone", (x, y, z - s * 60), (s * 1.6, s * 1.6, s * 2.2), f"Islet_Rock_{i}", "MI_Rock", rot=(180, 0, 0))
    shape("Cylinder", (x, y, z + s * 50), (s * 1.7, s * 1.7, 0.5), f"Islet_Grass_{i}", "MI_GroundGrass")
    place(nature(f"TwistedTree_{1 + i % 5}"), (x, y, z + s * 50 + 20), 500 + s * 60, f"Islet_Tree_{i}",
          materials={1: sakura_leaf} if i % 2 == 0 else None)

# ------------------------------------------------------------------ sky & light (golden hour)
sun = spawn(unreal.DirectionalLight, (0, 0, 2000), (-42, -35, 0), "Sun")
sun_comp = sun.light_component
sun_comp.set_editor_property("atmosphere_sun_light", True)
sun_comp.set_editor_property("forward_shading_priority", 1)
sun_comp.set_editor_property("intensity", 5.0)
sun_comp.set_editor_property("light_color", unreal.Color(255, 236, 212, 255))
sun_comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)

# Soft shadowless fill from the opposite side: shadows become coloured instead of black (anime look).
fill = spawn(unreal.DirectionalLight, (0, 0, 2000), (-30, 145, 0), "FillLight")
fill_comp = fill.light_component
fill_comp.set_editor_property("intensity", 1.6)
fill_comp.set_editor_property("light_color", unreal.Color(205, 218, 255, 255))
fill_comp.set_editor_property("cast_shadows", False)
fill_comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
fill_comp.set_editor_property("atmosphere_sun_light", False)
fill_comp.set_editor_property("forward_shading_priority", 0)

atmosphere = spawn(unreal.SkyAtmosphere, (0, 0, 0), label="SkyAtmosphere")
atmo_comp = atmosphere.get_component_by_class(unreal.SkyAtmosphereComponent)
atmo_comp.set_editor_property("ground_albedo", unreal.Color(235, 238, 245, 255))

sky_light = spawn(unreal.SkyLight, (0, 0, 1000), label="SkyLight")
sky_comp = sky_light.light_component
sky_comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
sky_comp.set_editor_property("real_time_capture", True)
sky_comp.set_editor_property("intensity", 2.2)

clouds = spawn(unreal.VolumetricCloud, (0, 0, 0), label="Clouds")
cloud_comp = clouds.get_component_by_class(unreal.VolumetricCloudComponent)
cloud_comp.set_editor_property("layer_bottom_altitude", 0.6)
cloud_comp.set_editor_property("layer_height", 1.2)
cloud_mat = unreal.load_asset("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst")
if cloud_mat:
    cloud_comp.set_editor_property("material", cloud_mat)

for i in range(26):
    a = random.uniform(0, math.tau)
    r = random.uniform(4000, 28000)
    s = random.uniform(40, 110)
    shape("Sphere", (math.cos(a) * r, math.sin(a) * r, random.uniform(-9000, -6000)), (s, s, s * 0.22), f"CloudSea_{i}", "MI_Cloud")

fog = spawn(unreal.ExponentialHeightFog, (0, 0, -3000), label="Fog")
fog_comp = fog.component
fog_comp.set_editor_property("fog_density", 0.0015)
fog_comp.set_editor_property("fog_height_falloff", 0.05)
fog_comp.set_editor_property("enable_volumetric_fog", True)
for prop_name in ("fog_inscattering_luminance", "fog_inscattering_color"):
    try:
        fog_comp.set_editor_property(prop_name, unreal.LinearColor(0.55, 0.62, 0.75, 1.0))
        break
    except Exception:
        pass
for prop_name in ("directional_inscattering_luminance", "directional_inscattering_color"):
    try:
        fog_comp.set_editor_property(prop_name, unreal.LinearColor(1.0, 0.78, 0.55, 1.0))
        break
    except Exception:
        pass

post = spawn(unreal.PostProcessVolume, (0, 0, 0), label="PostProcess")
post.set_editor_property("unbound", True)
settings = post.settings
# Fixed exposure: no eye adaptation, so bright grass never washes out to white.
settings.set_editor_property("override_auto_exposure_method", True)
settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
settings.set_editor_property("override_auto_exposure_bias", True)
settings.set_editor_property("auto_exposure_bias", EXPOSURE)
settings.set_editor_property("override_auto_exposure_apply_physical_camera_exposure", True)
settings.set_editor_property("auto_exposure_apply_physical_camera_exposure", False)
settings.set_editor_property("override_bloom_intensity", True)
settings.set_editor_property("override_bloom_intensity", True)
settings.set_editor_property("bloom_intensity", 1.0)
settings.set_editor_property("override_motion_blur_amount", True)
settings.set_editor_property("motion_blur_amount", 0.0)
settings.set_editor_property("override_vignette_intensity", True)
settings.set_editor_property("vignette_intensity", 0.35)
anime_post = unreal.load_asset("/Game/Sora/PostProcess/M_AnimePost")
blend = unreal.WeightedBlendable()
blend.set_editor_property("weight", 1.0)
blend.set_editor_property("object", anime_post)
blendables = unreal.WeightedBlendables()
blendables.set_editor_property("array", [blend])
settings.set_editor_property("weighted_blendables", blendables)
post.set_editor_property("settings", settings)

# ------------------------------------------------------------------ petals in the air
petals = spawn(unreal.SoraPetals.static_class(), (0, 0, 300), label="Sakura_Petals")
petals.set_editor_property("petal_mesh", unreal.load_asset("/Engine/BasicShapes/Plane"))  # tiny pink flakes

# ------------------------------------------------------------------ title screen camera
def look_at(src, dst):
    dx, dy, dz = dst[0] - src[0], dst[1] - src[1], dst[2] - src[2]
    yaw = math.degrees(math.atan2(dy, dx))
    pitch = math.degrees(math.atan2(dz, math.hypot(dx, dy)))
    return (pitch, yaw, 0)


cam_loc = (-4300, 1200, 1900)
title_cam = spawn(unreal.CameraActor, cam_loc, look_at(cam_loc, (0, -500, 150)), "TitleCam")
title_cam.set_editor_property("tags", ["TitleCam"])

# ------------------------------------------------------------------ gameplay
spawn(unreal.PlayerStart, (0, -2400, 120), (0, 90, 0), "PlayerStart")
spawn(unreal.SoraNPC.static_class(), (150, -1960, 110), (0, -110, 0), "Elder_Saigo")
rift = spawn(unreal.SoraRift.static_class(), (0, 300, 300), (0, 0, 0), "Sky_Rift")
rift.set_editor_property("height_above_ground", 300.0)

level_editor.save_current_level()
unreal.log("SORA: Kazemura built")
