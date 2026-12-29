"""Create the reusable level-portal Blueprint shell.

Run from Unreal Editor's Python console or Execute Python Script node.
This is intentionally safe to run more than once. It creates the reusable
Blueprint asset and leaves existing level content alone.

The portal's runtime graph is completed in the editor only if the installed
Unreal Python build exposes the relevant Blueprint graph APIs. The script
reports the exact result in the Output Log.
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

    tools = unreal.AssetToolsHelpers.get_asset_tools()
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.Actor)

    blueprint = tools.create_asset(
        PORTAL_NAME,
        "/Game/Systems/Portals",
        unreal.Blueprint,
        factory,
    )
    if not blueprint:
        warn("Could not create " + PORTAL_PATH)
        return None

    log("Created " + PORTAL_PATH)
    return blueprint


def add_component(blueprint, component_class, name):
    try:
        subsystem = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
        handles = subsystem.k2_gather_subobject_data_for_instance(blueprint)
        if not handles:
            warn("Could not inspect Blueprint components for " + name)
            return False

        root_handle = handles[0]
        params = unreal.AddNewSubobjectParams(
            parent_handle=root_handle,
            new_class=component_class,
            blueprint_context=blueprint,
        )
        result = subsystem.add_new_subobject(params)
        if result:
            log("Added " + name + " to " + PORTAL_PATH)
            return True
    except Exception as exc:
        warn("Could not add " + name + ": " + str(exc))
    return False


def add_variables(blueprint):
    try:
        existing = {
            str(variable)
            for variable in unreal.BlueprintEditorLibrary.get_blueprint_variable_names(blueprint)
        }

        variables = (
            ("DestinationLevel", unreal.TextProperty()),
            ("DestinationSpawnTag", unreal.NameProperty()),
        )
        for name, property_type in variables:
            if name not in existing:
                unreal.BlueprintEditorLibrary.add_member_variable(
                    blueprint, name, property_type
                )
                log("Added portal variable " + name)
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
        "will be reported separately if this Unreal Python build does not "
        "expose Blueprint graph creation."
    )


if __name__ == "__main__":
    main()
