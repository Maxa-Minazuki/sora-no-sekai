"""Imports dialogue portraits: SourceArt/Portraits/{kaito,saigo,tsukiyomi}.png -> /Game/Sora/Portraits/T_<name>.
Run with the editor closed (Scripts\\import_portraits.ps1). Missing files are skipped; the HUD shows a placeholder."""
import os

import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SRC = os.path.join(ROOT, "SourceArt", "Portraits")
DEST = "/Game/Sora/Portraits"
tools = unreal.AssetToolsHelpers.get_asset_tools()

os.makedirs(SRC, exist_ok=True)
for name in ("kaito", "saigo", "tsukiyomi"):
    path = None
    for ext in (".png", ".jpg", ".jpeg", ".webp"):
        if os.path.exists(os.path.join(SRC, name + ext)):
            path = os.path.join(SRC, name + ext)
            break
    if not path:
        unreal.log("SORA: portrait %s not found (placeholder stays)" % name)
        continue
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", "T_" + name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])
    tex = unreal.load_asset(f"{DEST}/T_{name}")
    if tex:
        tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
        tex.set_editor_property("never_stream", True)
        unreal.EditorAssetLibrary.save_asset(tex.get_path_name())
    unreal.log("SORA: portrait %s %s" % (name, "imported" if tex else "FAILED"))
