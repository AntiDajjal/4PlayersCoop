# Contributing to 4 Players Co-op Mod

Pull requests, bug reports, and feature ideas are very welcome!

## Repository Layout

- `probe/story_probe.cpp` — Main ScriptHook VI co-op plugin (clone lifecycle, input handling, auto-aim, weapons/pickups, dynamic camera bridge, overhead badges).
- `probe/coop_menu.h` — Co-op overlay menu structure, pages, and custom renderer.
- `probe/coop_input_bridge.h` / `probe/coop_input_bridge.cpp` — Shared input routing bridge between the plugin and `larp-coop.exe`.
- `probe/build/coop_regression.cpp` & `probe/build/bridge_regression.cpp` — Offline regression test suite.
- `scripts/launch-coop.ps1` & `Play-Coop.cmd` — English plug-and-play launcher.
- `runtime/shvi/` contains only the default configuration and NativeDB table.

## Building locally

Follow [BUILD.md](BUILD.md) for a clean build and the offline CTest commands.
Keep all three outputs together. Never commit compiled release components.

## Pull Request Guidelines

- Keep all code, comments, UI text, and docs in **English**.
- Never commit game assets, saves (`profile/`), build artifacts (`*.obj`, `*.pdb`), or logs (`*.log`).
- Describe clearly what your PR fixes or adds and how you tested it in-game.
