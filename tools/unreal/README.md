# Unreal automation

## `setup_foundation.py`

Run this script from Unreal Editor after opening `CosmicDefenderHeroes.uproject`.
It safely prepares the first foundation pass:

- Creates the project Content folders.
- Verifies `MainBase` and `TrainingRoom` exist, duplicating the Top Down template only when missing.
- Keeps `MainBase` as the startup and default game map.
- Places tagged portal trigger markers in both levels.
- Returns the editor to `MainBase`.

The script does not overwrite existing levels or assets. The portal markers are intentionally separate from runtime portal behavior so the reusable portal Blueprint can be implemented and tested as its own change.

Unreal's Python Editor scripting is an editor-only workflow; run this while the project is open in the Unreal Editor, not in a packaged game.
