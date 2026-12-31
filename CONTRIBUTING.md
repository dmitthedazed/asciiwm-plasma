# Contributing

## Setup

```sh
git clone https://github.com/dmitthedazed/asciiwm-plasma.git
cd asciiwm-plasma
cmake -B build -DCMAKE_INSTALL_PREFIX=~/.local
cmake --build build -j$(nproc)
ctest --test-dir build --output-on-failure
```

The test runs all scenes at four sizes. It doesn't need Plasma.

## Rules of thumb

- Scenes keep their state in globals and call `exit` when memory runs out. Never link them into the plugin, they belong in the renderer process.
- Keep `renderer/scenes/` as close to AsciiWm as possible, so that new scenes can be copied over. Changes there go under `#ifdef CELLS_ONLY`.
- A scene has to keep its speed at any frame rate: use the real time or `tempo`.
- Plasma keeps a loaded plugin in memory. After `cmake --install build` run `systemctl --user restart plasma-plasmashell`.

## Adding a scene from AsciiWm

1. Copy its header from `lib/eye/` to `renderer/scenes/`, together with the changes to `scenes.h` and `ascii.h`.
2. Add its name and accent color to `package/contents/ui/scenes.js`, and to one of the groups there.
3. Put a preview into `package/contents/images/<name>.jpg`. The test finds the scene by this file.

## Translations

Copy `po/uk.po` to `po/<language>.po` and translate it. The name and description of the wallpaper are in `package/metadata.json`.

## Pull requests

Keep them small. In the description, say which Plasma version and monitor setup you tested on.
