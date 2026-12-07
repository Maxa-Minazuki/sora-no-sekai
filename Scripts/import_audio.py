"""Imports SourceArt/Audio/*.wav as SoundWaves into /Game/Sora/Audio (loops for music and ambience)."""
import os

import unreal

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SRC = os.path.join(ROOT, "SourceArt", "Audio")
DEST = "/Game/Sora/Audio"
tools = unreal.AssetToolsHelpers.get_asset_tools()

for f in sorted(os.listdir(SRC)):
    if not f.endswith(".wav"):
        continue
    name = "SW_" + os.path.splitext(f)[0]
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(SRC, f))
    task.set_editor_property("destination_path", DEST)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    tools.import_asset_tasks([task])
    sound = unreal.load_asset(f"{DEST}/{name}")
    if sound and (f.startswith("music_") or f.startswith("amb_")):
        sound.set_editor_property("looping", True)
        unreal.EditorAssetLibrary.save_asset(sound.get_path_name())
    unreal.log("SORA: audio %s %s" % (name, "ok" if sound else "FAILED"))

unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
