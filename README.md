# RunMemory

A Geometry Dash Geode mod for **Windows / Geometry Dash 2.2091**.

## Pause-menu interface

RunMemory adds a circular button to Geometry Dash's pause menu. Press it to open a custom session panel styled with the game's native popup and button assets.

The panel shows:

- Current progress when the game was paused.
- Best progress reached during the current level session.
- Total deaths and the current attempt number.
- The six latest death percentages, newest first.
- A **RESET SESSION** button to clear the session's death history and restart its best marker from the current progress.
- A **DONE** button to close the panel.

The old always-visible gameplay HUD has been removed, so RunMemory no longer covers the level while playing.

## Build

This project uses Geode SDK 6.1.0.

1. Install the Geode SDK and set the `GEODE_SDK` environment variable.
2. Configure and build with CMake, or run the GitHub Actions workflow.
3. Download the packaged `.geode` file from the successful workflow run's artifact.

Session statistics reset when the level scene is exited or a new level is started.
