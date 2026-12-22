# RunMemory

A Geometry Dash Geode mod for **Windows / Geometry Dash 2.2091**.

## What it does

RunMemory adds a stopwatch button to the Geometry Dash pause menu. Press it to open a custom statistics panel styled with the game's native menu visuals.

### Features

- Current level progress and session best.
- Death count and attempt number.
- The six latest death percentages, newest first.
- **RESET SESSION** and **DONE** buttons.
- No permanent gameplay HUD.

## Repository contents

- `src/main.cpp` — gameplay tracking and pause-menu interface.
- `mod.json` — Geode metadata and listing tags.
- `logo.png` — square mod icon for the Geode listing.
- `about.md` — full description shown by the index.
- `changelog.md` — version history shown by the index.

## Build

This project targets Geode **v6.1.0** and Geometry Dash **2.2091**.

1. Install the matching Geode SDK and set the `GEODE_SDK` environment variable.
2. Configure and build with CMake, or use the GitHub Actions workflow.
3. Download the packaged `.geode` file from the successful workflow run's artifact.

Session statistics reset when the level scene is exited or a new level is started.

## Links

- [Source code](https://github.com/carlosdanielperaltacampos-cpu/modv2gd)
- [Latest workflow builds](https://github.com/carlosdanielperaltacampos-cpu/modv2gd/actions)
