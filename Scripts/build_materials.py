"""Creates the project's code-built materials:
  /Game/Sora/Materials/M_Flat + colour instances (grass, stone, rock, ruin, sakura)
  /Game/Sora/PostProcess/M_AnimePost  (outlines + soft cel bands, after tonemapping)
Idempotent: existing assets are deleted and rebuilt.
"""
import unreal

MEL = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()

MAT_DIR = "/Game/Sora/Materials"
PP_DIR = "/Game/Sora/PostProcess"


def fresh(name, folder, cls, factory):
    path = f"{folder}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    return TOOLS.create_asset(name, folder, cls, factory)


def scalar(mat, name, value, x, y):
    node = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, x, y)
    node.set_editor_property("parameter_name", name)
    node.set_editor_property("default_value", value)
    return node


# ---------------------------------------------------------------- flat colour
flat = fresh("M_Flat", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
flat.set_editor_property("used_with_skeletal_mesh", True)  # characters use it too
flat.set_editor_property("used_with_instanced_static_meshes", True)  # petals (HISM)
color = MEL.create_material_expression(flat, unreal.MaterialExpressionVectorParameter, -400, 0)
color.set_editor_property("parameter_name", "Color")
color.set_editor_property("default_value", unreal.LinearColor(0.7, 0.7, 0.7, 1))
MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
rough = scalar(flat, "Roughness", 0.8, -400, 200)
MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
# Hit flash: characters set "Flash" > 0 for a moment when they take damage.
flash = scalar(flat, "Flash", 0.0, -400, 350)
flash_col = MEL.create_material_expression(flat, unreal.MaterialExpressionVectorParameter, -400, 450)
flash_col.set_editor_property("parameter_name", "FlashColor")
flash_col.set_editor_property("default_value", unreal.LinearColor(1.0, 0.95, 0.9, 1))
flash_mul = MEL.create_material_expression(flat, unreal.MaterialExpressionMultiply, -150, 400)
MEL.connect_material_expressions(flash, "", flash_mul, "A")
MEL.connect_material_expressions(flash_col, "", flash_mul, "B")
MEL.connect_material_property(flash_mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(flat)
unreal.EditorAssetLibrary.save_asset(flat.get_path_name())

COLOURS = {
    "MI_Grass": (0.20, 0.52, 0.22),
    "MI_GrassLight": (0.42, 0.68, 0.30),
    "MI_Stone": (0.70, 0.67, 0.62),
    "MI_Rock": (0.30, 0.26, 0.25),
    "MI_Ruin": (0.84, 0.78, 0.68),
    "MI_RuinRoof": (0.62, 0.16, 0.14),
    "MI_Sakura": (1.00, 0.62, 0.75),
    "MI_Wood": (0.32, 0.20, 0.13),
    "MI_KageBody": (0.06, 0.03, 0.10),
    "MI_HeroBody": (0.10, 0.20, 0.50),
    "MI_KageElite": (0.28, 0.02, 0.06),
    "MI_RaiBody": (0.03, 0.08, 0.22),
    "MI_RaiElite": (0.10, 0.25, 0.65),
    "MI_Cloud": (0.95, 0.96, 1.00),
    "MI_Steel": (0.82, 0.85, 0.9),
    "MI_Gold": (0.85, 0.62, 0.2),
    "MI_ToriiRed": (0.78, 0.09, 0.05),
    "MI_ToriiBlack": (0.03, 0.025, 0.025),
    "MI_GroundGrass": (0.26, 0.50, 0.17),
    "MI_GroundSoil": (0.36, 0.25, 0.16),
}
for name, rgb in COLOURS.items():
    mi = fresh(name, MAT_DIR, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MEL.set_material_instance_parent(mi, flat)
    MEL.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1))
    unreal.EditorAssetLibrary.save_asset(mi.get_path_name())

# ---------------------------------------------------------------- FX (unlit, translucent, glowing)
fx = fresh("M_FX", MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
fx.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
fx.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
fx.set_editor_property("two_sided", True)
fx.set_editor_property("used_with_instanced_static_meshes", True)
fx_col = MEL.create_material_expression(fx, unreal.MaterialExpressionVectorParameter, -500, 0)
fx_col.set_editor_property("parameter_name", "Color")
fx_col.set_editor_property("default_value", unreal.LinearColor(0.5, 0.9, 1.0, 1))
fx_glow = scalar(fx, "Glow", 1.6, -500, 150)
fx_mul = MEL.create_material_expression(fx, unreal.MaterialExpressionMultiply, -250, 50)
MEL.connect_material_expressions(fx_col, "", fx_mul, "A")
MEL.connect_material_expressions(fx_glow, "", fx_mul, "B")
MEL.connect_material_property(fx_mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
# Soft edges: fresnel makes the rim fade, opacity param fades the whole effect.
fresnel = MEL.create_material_expression(fx, unreal.MaterialExpressionFresnel, -500, 300)
one_minus = MEL.create_material_expression(fx, unreal.MaterialExpressionOneMinus, -300, 300)
MEL.connect_material_expressions(fresnel, "", one_minus, "")
fx_op = scalar(fx, "Opacity", 0.6, -500, 450)
op_mul = MEL.create_material_expression(fx, unreal.MaterialExpressionMultiply, -150, 350)
MEL.connect_material_expressions(one_minus, "", op_mul, "A")
MEL.connect_material_expressions(fx_op, "", op_mul, "B")
MEL.connect_material_property(op_mul, "", unreal.MaterialProperty.MP_OPACITY)
MEL.recompile_material(fx)
unreal.EditorAssetLibrary.save_asset(fx.get_path_name())

# ---------------------------------------------------------------- anime post
HLSL = r"""
float2 uv = GetDefaultSceneTextureUV(Parameters, 14);
float2 px = View.BufferSizeAndInvSize.zw * Thickness;

float3 col = SceneTextureLookup(uv, 14, false).rgb;
float d  = SceneTextureLookup(uv, 1, false).r;
float dl = SceneTextureLookup(uv + float2(-px.x, 0), 1, false).r;
float dr = SceneTextureLookup(uv + float2( px.x, 0), 1, false).r;
float du = SceneTextureLookup(uv + float2(0, -px.y), 1, false).r;
float dd = SceneTextureLookup(uv + float2(0,  px.y), 1, false).r;

float3 n  = SceneTextureLookup(uv, 8, false).rgb;
float3 nl = SceneTextureLookup(uv + float2(-px.x, 0), 8, false).rgb;
float3 nr = SceneTextureLookup(uv + float2( px.x, 0), 8, false).rgb;
float3 nu = SceneTextureLookup(uv + float2(0, -px.y), 8, false).rgb;
float3 nd = SceneTextureLookup(uv + float2(0,  px.y), 8, false).rgb;

float sky = d > 500000.0 ? 1.0 : 0.0;

// Outlines only around characters (they render Custom Depth); foliage stays clean.
float cd  = SceneTextureLookup(uv, 13, false).r;
float cdl = SceneTextureLookup(uv + float2(-px.x, 0), 13, false).r;
float cdr = SceneTextureLookup(uv + float2( px.x, 0), 13, false).r;
float cdu = SceneTextureLookup(uv + float2(0, -px.y), 13, false).r;
float cdd = SceneTextureLookup(uv + float2(0,  px.y), 13, false).r;
float isChar = cd < d + 1.0 ? 1.0 : 0.0;
float nChar = (cdl < dl + 1.0 ? 1.0 : 0.0) + (cdr < dr + 1.0 ? 1.0 : 0.0) + (cdu < du + 1.0 ? 1.0 : 0.0) + (cdd < dd + 1.0 ? 1.0 : 0.0);
float silhouette = (isChar > 0.5 && nChar < 3.5) || (isChar < 0.5 && nChar > 0.5) ? 1.0 : 0.0;

float normalEdge = saturate((4.0 - dot(n, nl) - dot(n, nr) - dot(n, nu) - dot(n, nd)) * NormalSensitivity - 0.25) * isChar;
float edge = max(silhouette, normalEdge) * (1.0 - sky);
edge *= saturate(1.0 - d / OutlineFadeDistance);
float depthEdge = 0.0 * DepthSensitivity;

// Soft cel bands on luminance
float3 lumW = float3(0.2126, 0.7152, 0.0722);
float L = dot(col, lumW);
float steps = L * Bands;
float banded = (floor(steps) + smoothstep(0.42, 0.58, frac(steps))) / Bands;
// Never crush dark tones to black (dark green leaves, shadows): keep at least 85% of the original light.
banded = max(banded, L * 0.85);
float3 toon = col * (banded / max(L, 0.0001));
toon = lerp(col, toon, ToonAmount * (1.0 - sky));

// Anime colour: a touch more saturation
float L2 = dot(toon, lumW);
toon = lerp(L2.xxx, toon, Saturation);

float3 outline = toon * OutlineDarkness;
return lerp(toon, outline, saturate(edge));
"""

pp = fresh("M_AnimePost", PP_DIR, unreal.Material, unreal.MaterialFactoryNew())
pp.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
pp.set_editor_property("blendable_location", unreal.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)

custom = MEL.create_material_expression(pp, unreal.MaterialExpressionCustom, -300, 0)
custom.set_editor_property("code", HLSL)
custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
custom.set_editor_property("description", "AnimePost")

params = [
    ("Thickness", 1.5),
    ("DepthSensitivity", 6.0),
    ("NormalSensitivity", 1.2),
    ("OutlineFadeDistance", 6000.0),
    ("OutlineDarkness", 0.18),
    ("Bands", 4.0),
    ("ToonAmount", 0.35),
    ("Saturation", 1.18),
]
dummy_names = ["SceneColorIn", "DepthIn", "NormalIn", "CustomDepthIn"]
inputs = []
for name, _ in params:
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", name)
    inputs.append(ci)
for name in dummy_names:
    ci = unreal.CustomInput()
    ci.set_editor_property("input_name", name)
    inputs.append(ci)
custom.set_editor_property("inputs", inputs)

for i, (name, value) in enumerate(params):
    node = scalar(pp, name, value, -800, -300 + i * 90)
    MEL.connect_material_expressions(node, "", custom, name)

# SceneTexture nodes make the scene textures available to SceneTextureLookup.
for i, (name, tex_id) in enumerate(zip(dummy_names, [
        unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0,
        unreal.SceneTextureId.PPI_SCENE_DEPTH,
        unreal.SceneTextureId.PPI_WORLD_NORMAL,
        unreal.SceneTextureId.PPI_CUSTOM_DEPTH])):
    st = MEL.create_material_expression(pp, unreal.MaterialExpressionSceneTexture, -800, 500 + i * 120)
    st.set_editor_property("scene_texture_id", tex_id)
    MEL.connect_material_expressions(st, "Color", custom, name)

MEL.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
MEL.recompile_material(pp)
unreal.EditorAssetLibrary.save_asset(pp.get_path_name())

unreal.log("SORA: materials built")
