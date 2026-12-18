import unreal

def methods(cls):
    return sorted(name for name in dir(cls) if not name.startswith("__"))

seq = unreal.LevelSequenceFactoryNew()
tool = unreal.AssetToolsHelpers.get_asset_tools()
asset = tool.create_asset("LS_APIProbe", "/Game/Evergreen/Narrative/Sequences", unreal.LevelSequence, seq)
unreal.log("SEQ " + repr(methods(asset)))
unreal.log("MOVIESCENE " + repr(methods(asset.get_movie_scene())))
unreal.log("CAMERACUTTRACK " + repr(methods(unreal.MovieSceneCameraCutTrack)))
unreal.log("CAMERACUTSECTION " + repr(methods(unreal.MovieSceneCameraCutSection)))
unreal.log("BINDING " + repr(methods(unreal.MovieSceneBindingProxy)))
unreal.log("TRANSFORMTRACK " + repr(methods(unreal.MovieScene3DTransformTrack)))
unreal.log("TRANSFORMSECTION " + repr(methods(unreal.MovieScene3DTransformSection)))
unreal.log("CAMERAID " + repr(methods(unreal.MovieSceneObjectBindingID)))
unreal.EditorAssetLibrary.delete_asset("/Game/Evergreen/Narrative/Sequences/LS_APIProbe")
