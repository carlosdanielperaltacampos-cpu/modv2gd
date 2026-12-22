# RunMemory

A small Geometry Dash Geode mod for **Windows / Geometry Dash 2.2091**.

## Features

- Live progress percentage while playing.
- Best progress reached during the current PlayLayer session.
- Death counter and run number.
- The six latest death percentages, newest first.
- Counts simultaneous dual deaths as one event.
- No gameplay automation or changes to level completion/progress.

## Build

This project uses Geode SDK 6.1.0.

1. Install the Geode SDK and set the `GEODE_SDK` environment variable.
2. Configure and build with CMake, or run the GitHub Actions workflow.
3. The packaged `.geode` artifact is available from the workflow run when the build succeeds.

Statistics are session-only and reset when the level scene is exited.
