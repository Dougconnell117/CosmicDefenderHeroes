"""Create the reusable level-portal Blueprint shell.

Run from Unreal Editor's Python console or Execute Python Script node.
This is safe to run more than once. It creates the reusable Blueprint asset
and leaves existing level content alone.
"""

import unreal

PORTAL_PATH = "/Game/Systems/Portals/BP_LevelPortal"
PORTAL_NAME = "BP_LevelPortal"


def log(message):
    unreal.log("[CosmicDefenderHeroes] " + message)


def warn(message):
    unreal.log_warning("[CosmicDefenderHeroes] " + message)


def create_portal_blueprint():
    if unreal.EditorAssetLibrary.does_asset_exist(PORTAL_PATH):
        log("Reusable portal Blueprint already exists: " + PORTAL_PATH)
        return unreal.EditorAssetLibrary.load_asset(PORTAL_PATH)

    blueprint = unreal.BlueprintEditorLibrary.create_blueprint_asset_with_parent(
        PORTAL_PATH, unreal.Actor
    )
    if not blueprint:
        warn("Could not create " + PORTAL_PATH)
        return None

    log("Created " + PORTAL_PATH)
    return blueprint


def add_component(blueprint, component_class, name):
    try:
        subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
        handles = subsystem.k2_gather_subobject_data_for_blueprint(blueprint)
        if not handles:
            warn("Could not inspect Blueprint components for " + name)
            return False

        result, fail_reason = subsystem.add_new_subobject(
            unreal.AddNewSubobjectParams(
                parent_handle=handles[0],
                new_class=component_class,
                blueprint_context=blueprint,
            )
        )
        if not fail_reason.is_empty():
            warn("Could not add " + name + ": " + str(fail_reason))
            return False

        subsystem.rename_subobject(result, unreal.Text(name))
        log("Added " + name + " to " + PORTAL_PATH)
        return True
    except Exception as exc:
        warn("Could not add " + name + ": " + str(exc))
        return False


def add_variables(blueprint):
    try:
        existing = set()
        names = []
        unreal.BlueprintEditorLibrary.list_member_variable_names(blueprint, names)
        existing = {str(variable) for variable in names}

        variables = (
            ("DestinationLevel", "string"),
            ("DestinationSpawnTag", "name"),
        )
        for name, type_name in variables:
            if name in existing:
                continue

            property_type = unreal.BlueprintEditorLibrary.get_basic_type_by_name(
                type_name
            )
            if unreal.BlueprintEditorLibrary.add_member_variable(
                blueprint, name, property_type
            ):
                log("Added portal variable " + name)
            else:
                warn("Could not add portal variable " + name)
    except Exception as exc:
        warn("Portal variables could not be added automatically: " + str(exc))


def save_and_compile(blueprint):
    try:
        unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    except Exception as exc:
        warn("Blueprint compile was not available: " + str(exc))

    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)
    log("Reusable portal Blueprint saved")


def main():
    blueprint = create_portal_blueprint()
    if not blueprint:
        return

    add_component(blueprint, unreal.BoxComponent, "PortalTrigger")
    add_component(blueprint, unreal.StaticMeshComponent, "PortalVisual")
    add_variables(blueprint)
    save_and_compile(blueprint)

    warn(
        "Portal asset shell is ready. Runtime overlap/OpenLevel graph wiring "
        "is still a separate step."
    )


if __name__ == "__main__":
    main()
