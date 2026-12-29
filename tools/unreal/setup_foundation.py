"""Cosmic Defender Heroes - Unreal foundation setup.

Run this from Unreal Editor's Python console or Execute Python Script node.
The script is intentionally idempotent: it creates missing folders/assets and
leaves existing project content alone.

This first pass prepares the two levels, project map settings, and clearly
tagged portal trigger markers. Runtime portal behavior will be implemented in
the reusable portal Blueprint after the foundation has been verified.
"""

import unreal


CONTENT_FOLDERS = (
    "/Game/Characters",
    "/Game/Enemies",
    "/Game/Abilities",
    "/Game/Combat",
    "/Game/UI",
    "/Game/Levels",
    "/Game/Items",
    "/Game/Systems",
    "/Game/Systems/Portals",
    "/Game/Data",
    "/Game/Audio",
    "/Game/VFX",
    "/Game/Materials",
)

MAIN_BASE = "/Game/Levels/MainBase"
TRAINING_ROOM = "/Game/Levels/TrainingRoom"
TEMPLATE_LEVEL = "/Game/TopDown/Lvl_TopDown"


def log(message):
    unreal.log("[CosmicDefenderHeroes] " + message)


def warn(message):
    unreal.log_warning("[CosmicDefenderHeroes] " + message)


def ensure_folders():
    for folder in CONTENT_FOLDERS:
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            unreal.EditorAssetLibrary.make_directory(folder)
            log("Created " + folder)


def ensure_level(asset_path):
    if unreal.EditorAssetLibrary.does_asset_exist(asset_path):
        return True

    duplicated = unreal.EditorAssetLibrary.duplicate_asset(TEMPLATE_LEVEL, asset_path)
    if duplicated:
        log("Created level " + asset_path)
        return True

    warn("Could not create level " + asset_path)
    return False


def configure_default_maps():
    try:
        settings = unreal.get_default_object(unreal.GameMapsSettings)
        settings.set_editor_property(
            "editor_startup_map", unreal.SoftObjectPath(MAIN_BASE + "." + MAIN_BASE.rsplit("/", 1)[-1])
        )
        settings.set_editor_property(
            "game_default_map", unreal.SoftObjectPath(MAIN_BASE + "." + MAIN_BASE.rsplit("/", 1)[-1])
        )
        unreal.EditorAssetLibrary.save_loaded_asset(settings)
        log("Configured MainBase as the startup and default game map")
    except Exception as exc:
        warn("Map settings were not changed: " + str(exc))


def spawn_portal_marker(level_path, label, tag, location):
    try:
        unreal.EditorLevelLibrary.load_level(level_path)
        actors = unreal.EditorLevelLibrary.get_all_level_actors()
        if any(tag in [str(actor_tag) for actor_tag in actor.tags] for actor in actors):
            log("Portal marker already exists in " + level_path)
            return

        trigger = unreal.EditorLevelLibrary.spawn_actor_from_class(
            unreal.TriggerBox, unreal.Vector(*location), unreal.Rotator(0.0, 0.0, 0.0)
        )
        trigger.set_actor_label(label)
        trigger.tags = [unreal.Name(tag)]
        trigger.set_actor_scale3d(unreal.Vector(2.0, 2.0, 1.5))

        try:
            text_actor = unreal.EditorLevelLibrary.spawn_actor_from_class(
                unreal.TextRenderActor,
                unreal.Vector(location[0], location[1], location[2] + 120.0),
                unreal.Rotator(0.0, 180.0, 0.0),
            )
            text_actor.set_actor_label(label + "_Label")
            text_component = text_actor.get_editor_property("text_render")
            text_component.set_editor_property("text", label)
            text_component.set_editor_property("text_render_color", unreal.Color(0, 220, 255, 255))
            text_component.set_editor_property("horizontal_alignment", unreal.HorizTextAligment.EHTA_Center)
        except Exception as exc:
            warn("Portal label could not be created: " + str(exc))

        unreal.EditorLevelLibrary.save_current_level()
        log("Placed portal marker " + label + " in " + level_path)
    except Exception as exc:
        warn("Could not place portal marker in " + level_path + ": " + str(exc))


def main():
    ensure_folders()
    ensure_level(MAIN_BASE)
    ensure_level(TRAINING_ROOM)
    configure_default_maps()

    # The locations are intentionally simple foundation markers. They can be
    # moved in the editor without changing the portal identity tags.
    spawn_portal_marker(
        MAIN_BASE,
        "Portal to Training Room",
        "PortalToTrainingRoom",
        (0.0, 0.0, 100.0),
    )
    spawn_portal_marker(
        TRAINING_ROOM,
        "Portal to Main Base",
        "PortalToMainBase",
        (0.0, 0.0, 100.0),
    )

    unreal.EditorLevelLibrary.load_level(MAIN_BASE)
    log("Foundation setup complete")


if __name__ == "__main__":
    main()
