"""Imports the Quaternius CC0 packs (Stylized Nature MegaKit + Fantasy Props MegaKit) and builds
stylised materials for them:
  M_EnvOpaque  — textured, tintable (bark, rocks, props)
  M_EnvFoliage — masked, two-sided, wind sway (leaves, grass, flowers)
Every mesh slot gets a material instance chosen by the texture the slot uses.

Run with the editor closed:
  UnrealEditor-Cmd.exe SoraNoSekai.uproject -run=pythonscript -script=Scripts/import_env.py
"""
import os

import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
Q = os.path.join(ROOT, "SourceArt", "Quaternius")
NATURE = os.path.join(Q, "stylized_nature_megakitstandard")
PROPS = os.path.join(Q, "fantasy_props_megakitstandard")

ENV = "/Game/Sora/Env"
TEX = ENV + "/Textures"
MAT = ENV + "/Materials"

MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary

for cmd in ("Interchange.FeatureFlags.Import.FBX False", "Interchange.FeatureFlags.Import.FBX 0"):
    unreal.SystemLibrary.execute_console_command(None, cmd)

PROPS_WANTED = ["Barrel", "Barrel_Apples", "Bench", "Bucket_Wooden_1", "Crate_Wooden", "FarmCrate_Apple",
                "FarmCrate_Carrot", "Lantern_Wall", "Pot_1", "Stall_Cart_Empty", "Stall_Empty", "Table_Large",
                "Torch_Metal", "Vase_2", "Vase_4", "Banner_1", "Banner_2", "WeaponStand", "Chest_Wood", "Stool"]


def import_file(path, dest, name=None, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", dest)
    if name:
        task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    if options:
        task.set_editor_property("options", options)
    TOOLS.import_asset_tasks([task])
    return list(task.get_editor_property("imported_object_paths") or [])


def mesh_options():
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    sm = ui.static_mesh_import_data
    sm.set_editor_property("combine_meshes", True)
    sm.set_editor_property("generate_lightmap_u_vs", False)
    sm.set_editor_property("auto_generate_collision", True)
    sm.set_editor_property("build_nanite", False)
    return ui


# ------------------------------------------------------------------ textures
textures = {}
for folder in (os.path.join(NATURE, "Textures"), os.path.join(PROPS, "Textures")):
    for f in sorted(os.listdir(folder)):
        low = f.lower()
        if not low.endswith(".png") or low.endswith("_normal.png") or "_orm" in low or "noise" in low:
            continue
        name = "T_" + os.path.splitext(f)[0] if not f.startswith("T_") else os.path.splitext(f)[0]
        path = f"{TEX}/{name}"
        if not EAL.does_asset_exist(path):
            import_file(os.path.join(folder, f), TEX, name)
        textures[os.path.splitext(f)[0].lower()] = unreal.load_asset(path)
unreal.log("SORA: textures %d" % len(textures))


# ------------------------------------------------------------------ base materials
def fresh(name, folder, cls, factory):
    path = f"{folder}/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    return TOOLS.create_asset(name, folder, cls, factory)


def tex_param(mat, x, y):
    t = MEL.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    t.set_editor_property("parameter_name", "Albedo")
    any_tex = next(iter(textures.values()))
    t.set_editor_property("texture", any_tex)
    return t


def vec_param(mat, name, value, x, y):
    v = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, x, y)
    v.set_editor_property("parameter_name", name)
    v.set_editor_property("default_value", value)
    return v


def scalar(mat, name, value, x, y):
    s = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, x, y)
    s.set_editor_property("parameter_name", name)
    s.set_editor_property("default_value", value)
    return s


# Opaque
opaque = fresh("M_EnvOpaque", MAT, unreal.Material, unreal.MaterialFactoryNew())
opaque.set_editor_property("used_with_instanced_static_meshes", True)  # scattered with HISM at runtime
t = tex_param(opaque, -700, 0)
tint = vec_param(opaque, "Tint", unreal.LinearColor(1, 1, 1, 1), -700, 250)
mul = MEL.create_material_expression(opaque, unreal.MaterialExpressionMultiply, -350, 50)
MEL.connect_material_expressions(t, "RGB", mul, "A")
MEL.connect_material_expressions(tint, "", mul, "B")
MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(scalar(opaque, "Roughness", 0.85, -700, 400), "", unreal.MaterialProperty.MP_ROUGHNESS)
oglow = MEL.create_material_expression(opaque, unreal.MaterialExpressionMultiply, -300, 500)
MEL.connect_material_expressions(mul, "", oglow, "A")
MEL.connect_material_expressions(scalar(opaque, "SelfLight", 0.05, -700, 600), "", oglow, "B")
MEL.connect_material_property(oglow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(opaque)
EAL.save_asset(opaque.get_path_name())

# Foliage: masked, two-sided, wind
fol = fresh("M_EnvFoliage", MAT, unreal.Material, unreal.MaterialFactoryNew())
fol.set_editor_property("used_with_instanced_static_meshes", True)  # scattered with HISM at runtime
fol.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
fol.set_editor_property("two_sided", True)
fol.set_editor_property("opacity_mask_clip_value", 0.4)
fol.set_editor_property("shading_model", getattr(unreal.MaterialShadingModel, "MSM_TWO_SIDED_FOLIAGE", None) or getattr(unreal.MaterialShadingModel, "MSM_TWOSIDED_FOLIAGE"))  # leaves glow when backlit
t = tex_param(fol, -800, 0)
tint = vec_param(fol, "Tint", unreal.LinearColor(1, 1, 1, 1), -800, 250)
mul = MEL.create_material_expression(fol, unreal.MaterialExpressionMultiply, -450, 50)
MEL.connect_material_expressions(t, "RGB", mul, "A")
MEL.connect_material_expressions(tint, "", mul, "B")
MEL.connect_material_property(mul, "", unreal.MaterialProperty.MP_BASE_COLOR)
MEL.connect_material_property(t, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
sss = MEL.create_material_expression(fol, unreal.MaterialExpressionMultiply, -450, 250)
MEL.connect_material_expressions(mul, "", sss, "A")
MEL.connect_material_expressions(scalar(fol, "Translucency", 0.6, -800, 800), "", sss, "B")
MEL.connect_material_property(sss, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
MEL.connect_material_property(scalar(fol, "Roughness", 0.9, -800, 400), "", unreal.MaterialProperty.MP_ROUGHNESS)
# Stylised self-light: foliage keeps its colour even deep inside a dense canopy (never goes black).
glow = MEL.create_material_expression(fol, unreal.MaterialExpressionMultiply, -300, 600)
MEL.connect_material_expressions(mul, "", glow, "A")
MEL.connect_material_expressions(scalar(fol, "SelfLight", 0.22, -800, 1000), "", glow, "B")
MEL.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
# Wind: engine material function SimpleGrassWind -> World Position Offset
wind_fn = unreal.load_asset("/Engine/Functions/Engine_MaterialFunctions01/WorldPositionOffset/SimpleGrassWind")
if wind_fn:
    call = MEL.create_material_expression(fol, unreal.MaterialExpressionMaterialFunctionCall, -450, 500)
    call.set_editor_property("material_function", wind_fn)
    MEL.connect_material_expressions(scalar(fol, "WindIntensity", 0.35, -800, 500), "", call, "WindIntensity")
    MEL.connect_material_expressions(scalar(fol, "WindWeight", 1.0, -800, 600), "", call, "WindWeight")
    MEL.connect_material_expressions(scalar(fol, "WindSpeed", 0.6, -800, 700), "", call, "WindSpeed")
    zero = MEL.create_material_expression(fol, unreal.MaterialExpressionConstant3Vector, -800, 900)  # required input
    MEL.connect_material_expressions(zero, "", call, "AdditionalWPO")
    MEL.connect_material_property(call, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
else:
    unreal.log_warning("SORA: SimpleGrassWind not found, foliage will be static")
MEL.recompile_material(fol)
EAL.save_asset(fol.get_path_name())

TINTS = {  # the grass atlas is near-white; the coloured leaf atlases are very dark, brighten them
    "grass": unreal.LinearColor(0.42, 0.72, 0.26, 1),
    "leaves_normaltree": unreal.LinearColor(0.5, 0.85, 0.28, 1),   # fresh green
    "leaf_pine": unreal.LinearColor(0.32, 0.68, 0.34, 1),          # pine green
    "leaves_twistedtree": unreal.LinearColor(0.95, 0.32, 0.14, 1), # momiji red-orange
    "leaves": unreal.LinearColor(1.5, 1.6, 1.3, 1),
}
FOLIAGE_WORDS = ("leaf", "leaves", "grass", "flower", "petal", "fern", "clover", "plant", "bush", "mushroom")
mi_cache = {}


def material_for(texture_key, foliage, tint=None, suffix=""):
    key = (texture_key, foliage, suffix)
    if key in mi_cache:
        return mi_cache[key]
    name = "MI_" + texture_key.replace("t_", "", 1).title().replace("_", "") + suffix
    path = f"{MAT}/{name}"
    if EAL.does_asset_exist(path):
        EAL.delete_asset(path)
    mi = TOOLS.create_asset(name, MAT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, fol if foliage else opaque)
    MEL.set_material_instance_texture_parameter_value(mi, "Albedo", textures[texture_key])
    if tint:
        MEL.set_material_instance_vector_parameter_value(mi, "Tint", tint)
    EAL.save_asset(mi.get_path_name())
    mi_cache[key] = mi
    return mi


def guess_texture(slot_name, mesh_name):
    """Pick the texture for a material slot: exact name, then partial, then by mesh type."""
    s = slot_name.lower()
    if s.startswith("mi_"):  # props: MI_Trim_Furniture -> T_Trim_Furniture_BaseColor
        part = s[3:].replace("_vertex", "")
        if part == "banner":
            part = "trim_cloth"
        key = "t_" + part + "_basecolor"
        return key if key in textures else "t_trim_props_basecolor"
    if s == "leaves_pine":
        return "leaf_pine"
    if s in ("leaves_normaltree", "leaves_twistedtree"):  # white masks + our own tints look best
        return s
    for candidate in (s + "_c", s, s + "_diffuse"):  # "_C" = Coloured atlas; the plain one is a white mask for tinting
        if candidate in textures:
            return candidate
    for k in textures:
        if s and (s in k or k in s):
            return k
    m = mesh_name.lower()
    if "pebble" in m or "rock" in m:
        return "pathrocks_diffuse" if "path" in m else "rocks_diffuse"
    if "grass" in m or "clover" in m:
        return "grass"
    if "flower" in m or "petal" in m:
        return "flowers"
    if "mushroom" in m:
        return "mushrooms"
    if "fern" in m or "plant" in m or "bush" in m:
        return "leaves"
    if "pine" in m:
        return "leaf_pine" if "leaf" in s or "leav" in s else "bark_normaltree"
    if "twisted" in m:
        return "leaves_twistedtree_c" if "leaf" in s or "leav" in s else "bark_twistedtree"
    if "dead" in m:
        return "bark_deadtree"
    if "tree" in m:
        return "leaves_normaltree_c" if "leaf" in s or "leav" in s else "bark_normaltree"
    return "t_trim_props_basecolor"


# ------------------------------------------------------------------ meshes
def import_meshes(folder, dest, wanted=None):
    count = 0
    for f in sorted(os.listdir(folder)):
        if not f.lower().endswith(".fbx"):
            continue
        base = os.path.splitext(f)[0]
        if wanted and base not in wanted:
            continue
        path = f"{dest}/SM_{base}"
        if not EAL.does_asset_exist(path):
            import_file(os.path.join(folder, f), dest, "SM_" + base, mesh_options())
        mesh = unreal.load_asset(path)
        if not isinstance(mesh, unreal.StaticMesh):
            unreal.log_warning("SORA: skipped (not a static mesh) " + f)
            if mesh:
                EAL.delete_asset(path)
            continue
        slots = mesh.get_editor_property("static_materials")
        names = []
        for i, slot in enumerate(slots):
            slot_name = str(slot.get_editor_property("material_slot_name"))
            key = guess_texture(slot_name, base)
            foliage = any(w in key for w in FOLIAGE_WORDS) or any(w in slot_name.lower() for w in ("leaf", "leaves", "grass", "flower"))
            mesh.set_material(i, material_for(key, foliage, TINTS.get(key)))
            names.append(f"{slot_name}->{key}{'*' if foliage else ''}")
        mesh.modify()
        EAL.save_asset(path, only_if_is_dirty=False)  # set_material does not mark the asset dirty
        unreal.log("SORA: mesh %-28s %s" % (base, ", ".join(names)))
        count += 1
    return count


n1 = import_meshes(os.path.join(NATURE, "FBX"), ENV + "/Nature")
n2 = import_meshes(os.path.join(PROPS, "Exports", "FBX"), ENV + "/Props", PROPS_WANTED)

# Sakura: pink-tinted twisted-tree leaves (used by the map builder)
material_for("leaves_twistedtree", True, unreal.LinearColor(1.0, 0.66, 0.8, 1), "_Sakura")
material_for("leaves_normaltree", True, unreal.LinearColor(1.0, 0.72, 0.86, 1), "_Sakura")

unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
unreal.log("SORA: env import done: %d nature, %d props" % (n1, n2))
