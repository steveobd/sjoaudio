# FET Compressor

A 1176-style FET compressor for Logic Pro (Audio Unit), with an added DIRT control.

![The plugin's front panel](docs/panel.png)

## Install

You need an Apple silicon Mac with macOS 12 or later.

1. Download the newest `FET-Compressor` `.pkg` file from [Releases](https://github.com/steveobd/sjoaudio/releases).
2. Open it. The installer isn't signed with an Apple certificate, so macOS will block it the first time.
3. Go to **System Settings > Privacy & Security**, scroll down, and click **Open Anyway** next to the message about the installer.
4. Follow the installer, then quit and reopen Logic Pro.
5. On a track, choose an audio effect slot, then **Audio Units > SJO Audio > FET Compressor**.

If you'd rather not open an unsigned installer, build the plugin yourself as described below.

### Uninstall

Delete `FET Compressor.component` from `/Library/Audio/Plug-Ins/Components`, or from
`~/Library/Audio/Plug-Ins/Components` if you built it yourself. Then reopen Logic Pro.

## Controls

| Control | What it does |
|---|---|
| INPUT | Drives the signal into a fixed threshold. Turn it up for more compression. |
| OUTPUT | Sets the final level. |
| ATTACK, RELEASE | 1 is slowest and 7 is fastest, as on the hardware. |
| RATIO | 4, 8, 12 or 20 to 1. ALL is the "all buttons in" mode, with much more distortion. |
| DIRT | Adds saturation. 0 is the standard sound. |

The meter shows gain reduction. Drag the bottom-right corner to resize the window.

This is an independent project, not affiliated with or endorsed by Universal Audio or UREI.

## Build from source

You need Xcode and [CMake](https://cmake.org) 3.22 or later. The first build downloads [JUCE](https://juce.com).
Run these from the `fet-compressor` folder:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Building also installs the plugin in `~/Library/Audio/Plug-Ins/Components`.

### Make the installer

```bash
packaging/make-installer.sh
```

This writes a `.pkg` to `dist/`. The version comes from the `project` line in `CMakeLists.txt`, so raise it there and
rebuild first. The installer puts the plugin in `/Library/Audio/Plug-Ins/Components`. On a Mac where you also
build the plugin, keep only one of the two copies.

## Licence

Copyright (C) 2026 steveobd. Licensed under the [GNU Affero General Public License v3.0](../LICENSE).
Built with [JUCE](https://juce.com), used under the same licence.
