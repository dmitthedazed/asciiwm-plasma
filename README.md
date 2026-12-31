<div align="center">

# AsciiWm for Plasma

**78 live ASCII scenes as a wallpaper type for KDE Plasma 6.**

A dragon, a black hole, a city at night: everything is drawn with characters and reacts to your mouse.

![Plasma 6](https://img.shields.io/badge/Plasma-6-1d99f3?style=flat-square&logo=kdeplasma&logoColor=white)
[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-lightgrey?style=flat-square)](LICENSE)

**[Install](#install)**

<img src="docs/screens.webp" width="90%" alt="The dragon scene running across a landscape and a portrait monitor">

</div>

The scenes come from [AsciiWm](https://github.com/Euroysx/asciiwm) by Euroysx, a compositor with its own desktop. This fork keeps only the scenes and turns them into a normal Plasma wallpaper, so you don't need AsciiWm itself.

<img src="docs/scenes.webp" alt="Twelve of the scenes">

## What it can do

- **One scene across all monitors.** Screens with the same settings show parts of one large picture and follow your monitor layout, portrait screens included. Pick another scene on one of them and it goes its own way.
- **Follows the mouse over windows.** Wayland tells a wallpaper about the pointer only over the bare desktop, so the plugin asks KWin for the rest.
- **Pauses when you can't see it.** A scene stops once windows hide every screen it is on, either maximized or tiled next to each other. "Show desktop" wakes it.
- **Slows down when you're away from the mouse.** After 3 seconds without movement a scene drops to 24 frames per second. Its speed stays the same. About half of the scenes stop completely.
- **Can't take Plasma down.** Each picture is drawn by a separate process. If it crashes, it is restarted, and after four crashes in a row you get a still picture.

## Install

There are no packages yet, so you build it from source. On Arch and its relatives:

```sh
sudo pacman -S --needed base-devel cmake gettext cairo qt6-declarative qt6-shadertools ttf-dejavu
git clone https://github.com/dmitthedazed/asciiwm-plasma.git
cd asciiwm-plasma
cmake -B build -DCMAKE_INSTALL_PREFIX=~/.local
cmake --build build -j$(nproc)
cmake --install build
```

This installs into your home folder and doesn't need root. Then right-click the desktop, open `Desktop and Wallpaper` and choose the wallpaper type `AsciiWm Scenes`.

> [!NOTE]
> Tested on Plasma 6.8 with Qt 6.12, on Wayland. On other distributions you need the same libraries with their development files: Qt 6.5 or newer (Quick, DBus, ShaderTools), cairo, gettext and CMake 3.22.

After an update of this plugin, restart Plasma with `systemctl --user restart plasma-plasmashell`: it keeps the old version in memory. After a big Qt update, build it again.

To remove it, run `cmake --build build --target uninstall`.

## Settings

<img src="docs/settings.webp" width="70%" alt="The settings with previews of the scenes">

| | |
| --- | --- |
| Character size | 75 to 400 %. Larger characters mean less work for the processor |
| Frames per second | 10 to 60, 45 by default |
| Several screens | One scene across screens with the same settings, or a separate one on each |
| Mouse | Follow it over windows and pause when they hide the scene. When off, the scene sees the mouse only over the bare desktop and never pauses |

The settings are in English, Russian and Ukrainian.

## What it costs

The processor computes the characters and the GPU only draws them. At 3640×1920 (a 1440p and a portrait 1080p monitor together) an average scene takes about 40 % of one 4 GHz core while the mouse moves and about 20 % when it rests. `lighthouse`, `koi` and `silk` need up to twice as much. On one Full HD screen it is about a third of that.

<details>
<summary>How it works</summary>

`asciiwm-renderer` runs one scene. It reads the pointer position from its input and answers with the rows of characters that changed: one 32-bit number per character, with the code and the color. The plugin hands them to the GPU as a small texture and a shader draws the glyphs at the exact pixel size of the screen.

On x86-64 the renderer is built twice. Processors with AVX2 use the second build, which needs 11 % less time.

For the mouse, the plugin loads `plugin/pointer.js` into KWin while a scene is running. It reports the pointer position and which screens are hidden, only to the plugin. Nothing is written to the KWin settings, and the script is unloaded with the last scene.

</details>

<details>
<summary>Repository layout</summary>

```text
package/    the wallpaper package: QML, settings, previews
plugin/     C++ QML module: runs the renderer, talks to KWin, feeds the GPU
renderer/   the scenes in C, from AsciiWm, and the program that runs them
po/         translations
tests/      runs every scene at four sizes
```

</details>

See [CONTRIBUTING.md](CONTRIBUTING.md) for development.

## Credits

All scenes: [Euroysx](https://github.com/Euroysx), from [AsciiWm](https://github.com/Euroysx/asciiwm). [NOTICE](NOTICE) says what was changed. If a scene itself looks wrong, check whether it does so in AsciiWm too and report it there.

## License

[GPL-3.0](LICENSE), same as AsciiWm. Not affiliated with KDE.
