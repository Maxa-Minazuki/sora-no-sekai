"""Imports the Mixamo character + 'Sword and Shield' animations.

  /Game/Sora/Characters/Knight/SK_Knight (+ skeleton, physics asset, materials)
  /Game/Sora/Characters/Knight/Anims/A_<Name>

Run with the editor closed:
  UnrealEditor-Cmd.exe SoraNoSekai.uproject -run=pythonscript -script=Scripts/import_mixamo.py
"""
import os
import re

import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
PACK = os.path.join(ROOT, "SourceArt", "Mixamo", "Animations", "Pack")
CHARACTER_FBX = os.path.join(ROOT, "SourceArt", "Mixamo", "Character", "Ganfaul M Aure.fbx")
DEST = "/Game/Sora/Characters/Knight"
ANIM_DEST = DEST + "/Anims"

# Prefer the classic FBX importer: its options are scriptable.
for cmd in ("Interchange.FeatureFlags.Import.FBX False", "Interchange.FeatureFlags.Import.FBX 0"):
    unreal.SystemLibrary.execute_console_command(None, cmd)

tools = unreal.AssetToolsHelpers.get_asset_tools()


def anim_name(file_name):
    """'sword and shield slash (2).fbx' -> 'A_Slash_2'"""
    base = os.path.splitext(file_name)[0].lower().replace("sword and shield", "").strip()
    m = re.match(r"(.*?)\s*\((\d+)\)$", base)
    suffix = ""
    if m:
        base, suffix = m.group(1), "_" + m.group(2)
    words = re.split(r"[^a-z0-9]+", base)
    return "A_" + "".join(w.capitalize() for w in words if w) + suffix


def run_task(task):
    tools.import_asset_tasks([task])
    return list(task.get_editor_property("imported_object_paths") or [])


# ------------------------------------------------------------------ character
mesh_path = DEST + "/SK_Knight"
if not unreal.EditorAssetLibrary.does_asset_exist(mesh_path):
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("import_materials", True)
    ui.set_editor_property("import_textures", True)
    ui.set_editor_property("create_physics_asset", True)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
    ui.skeletal_mesh_import_data.set_editor_property("import_morph_targets", False)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", CHARACTER_FBX)
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", "SK_Knight")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", ui)
    unreal.log("SORA: imported character -> %s" % run_task(task))

mesh = unreal.load_asset(mesh_path)
if not mesh:
    raise RuntimeError("SORA: character import failed")
skeleton = mesh.get_editor_property("skeleton")
unreal.log("SORA: skeleton = %s" % skeleton.get_path_name())

# ------------------------------------------------------------------ animations
count = 0
for file_name in sorted(os.listdir(PACK)):
    if not file_name.lower().endswith(".fbx") or not file_name.lower().startswith(("sword", "sheath")):
        continue
    name = anim_name(file_name) if file_name.lower().startswith("sword") else "A_" + "".join(
        w.capitalize() for w in os.path.splitext(file_name)[0].split())
    if unreal.EditorAssetLibrary.does_asset_exist(f"{ANIM_DEST}/{name}"):
        continue

    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", False)
    ui.set_editor_property("import_as_skeletal", True)
    ui.set_editor_property("import_animations", True)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("skeleton", skeleton)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_ANIMATION)
    ui.anim_sequence_import_data.set_editor_property("import_bone_tracks", True)
    ui.anim_sequence_import_data.set_editor_property(
        "animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(PACK, file_name))
    task.set_editor_property("destination_path", ANIM_DEST)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    task.set_editor_property("options", ui)
    run_task(task)
    count += 1

# Report lengths so the gameplay timings can be matched to the animations.
for path in sorted(unreal.EditorAssetLibrary.list_assets(ANIM_DEST, recursive=False)):
    asset = unreal.load_asset(path)
    if isinstance(asset, unreal.AnimSequence):
        unreal.log("SORA: anim %-28s %.2fs" % (asset.get_name(), asset.get_play_length()))

unreal.log("SORA: imported %d animations" % count)

# The import tasks only save the main asset; skeleton, physics asset, materials and textures
# are created as side packages and must be saved explicitly.
unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
for path in unreal.EditorAssetLibrary.list_assets(DEST, recursive=True):
    unreal.log("SORA: saved %s" % path)
