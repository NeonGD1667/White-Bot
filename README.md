# White Bot

A high-performance Geometry Dash replay bot developed by **Homeless Team**.

> ⚠️ **Rebranding Notice**
>
> Starting with **DLL Bot v3.0.1 pre-release**, the project will be rebranded as **White Bot**.
>
> **v3.0.1** is the final pre-release under the DLL Bot name. Future releases will use the **White Bot** name and identity.

[![Build Stupid Mod](https://github.com/NeonGD1667/DLL-Bot/actions/workflows/build.yml/badge.svg)](https://github.com/NeonGD1667/DLL-Bot/actions/workflows/build.yml)
[![GitHub Release](https://img.shields.io/github/v/release/NeonGD1667/DLL-Bot?include_prereleases)](https://github.com/NeonGD1667/DLL-Bot/releases)
[![Total Downloads](https://img.shields.io/github/downloads/NeonGD1667/DLL-Bot/total)](https://github.com/NeonGD1667/DLL-Bot/releases)
[![Latest Downloads](https://img.shields.io/github/downloads/NeonGD1667/DLL-Bot/latest/total)](https://github.com/NeonGD1667/DLL-Bot/releases/latest)
[![GitHub Stars](https://img.shields.io/github/stars/NeonGD1667/DLL-Bot)](https://github.com/NeonGD1667/DLL-Bot/stargazers)
[![GitHub Issues](https://img.shields.io/github/issues/NeonGD1667/DLL-Bot)](https://github.com/NeonGD1667/DLL-Bot/issues)
[![License](https://img.shields.io/github/license/NeonGD1667/DLL-Bot)](https://github.com/NeonGD1667/DLL-Bot/blob/main/LICENSE)
[![C++23](https://img.shields.io/badge/C%2B%2B-23-blue.svg)](https://en.cppreference.com/w/cpp/23)

## Features

* 🎥 Replay Recorder
* ▶️ Replay Player
* 🎨 Modern UI
* ⚙️ Config System
* 🧩 Modular Architecture
* ⚡ High Performance
* 📊 Macro Index
* 🔧 Practice & Gameplay Tools

## Why "White Bot"?

The name **White Bot** was chosen through an internal vote among the **Homeless Team Admins**.

After discussing the future identity of DLL Bot, the Admin team voted on the new name, with **White Bot** being selected as the name for the project's next generation.

**DLL Bot → White Bot**

The original DLL Bot releases will remain part of the project's history, with **v3.0.1 pre-release** serving as the final release under the DLL Bot name.

## Credits & community contributions

Developed and maintained by **Homeless Team** (NeonGD1667 and admins).

White Bot is an **independent** codebase. Ideas, public specifications, and (where licenses allow) patterns from the Geometry Dash bot community informed architecture and features. Attribution:

| Project | Author / org | Role in White Bot | License notes |
|---------|----------------|-------------------|---------------|
| **[xdBot](https://github.com/zilkinoxd/xdBot)** | Zilko | Historical foundation / patterns in earlier DLL Bot lineage | Respect upstream license |
| **[ReplayBot](https://github.com/matcool/ReplayBot)** | matcool | Practice-fix and replay-system ideas (rewrite branch) | MIT — see [`CREDITS.md`](CREDITS.md) |
| **[DashReplay](https://github.com/EESports7/DashReplay)** | EESports7 | Replay engine / utility ideas | MIT |
| **[skkBot](https://github.com/Skiro1/skkBot)** | Skiro1 | Hitbox classification approach, visual/practice assists (reimplemented) | GPL — reused with project owner permission + AGPL distribution of White Bot |
| **Hydro** (H2OGMD ecosystem) | Hydro authors | Long-macro format design; clean-room codec in `src/replay/v4/HydroCodec.*` | Follow Hydro/spec license; our implementation is original |
| **Oxy** (OXYGMD) | Oxy authors | Format groups / vu128 layout; clean-room codec + optional LZMA2 | Spec-oriented; `liblzma` when enabled |
| **GDR / GDR2** | Community | Interop formats for sharing macros | As published by format authors |
| **ToastyReplay** | ToastexGD | *Research only* — **TTR not shipped** (PolyForm Strict) | No TTR code in this tree |

Special thanks to **Zilko** (xdBot), **matcool**, **EESports7**, **Skiro1**, and everyone publishing open GD bot research.

Full third-party notices: [`CREDITS.md`](CREDITS.md), [`NOTICE`](NOTICE), [`DEPENDENCIES.md`](DEPENDENCIES.md).

## How to build

### Requirements

| Item | Notes |
|------|--------|
| **Geode SDK** | **6.1.0** (see `mod.json` → `"geode"`) |
| **Geometry Dash** | **2.2091** (win / android / mac / ios) |
| **CMake** | ≥ 3.21 |
| **C++ toolchain** | **C++23** (MSVC, Clang, or GCC as required by Geode for your platform) |
| **Geode CLI** | Recommended for local install into GD |
| **liblzma** (optional) | Enables **Oxy LZMA2** encode/decode (`WB_HAVE_LZMA`). Linux: `liblzma-dev` / `xz-devel` |

FFmpeg for the in-mod renderer is resolved by CMake (local `-DWB_FFMPEG_DIR` or CPM download). See [`DEPENDENCIES.md`](DEPENDENCIES.md).

### Environment

```bash
# Point at your Geode SDK clone (required)
export GEODE_SDK=/path/to/geode

# Optional: prebuilt FFmpeg tree (include/ + lib/<target>/)
# export or pass -DWB_FFMPEG_DIR=...
```

Windows (PowerShell):

```powershell
$env:GEODE_SDK = "C:\path\to\geode"
```

### Configure & build (example)

```bash
git clone https://github.com/NeonGD1667/White-Bot.git
cd White-Bot
# use the branch you develop on (e.g. v3.2.1 / v4)

cmake -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --config RelWithDebInfo
```

Geode’s `setup_geode_mod()` (see `CMakeLists.txt`) produces the platform mod package. Typical next step:

```bash
# Install into Geometry Dash (Geode CLI; exact flags depend on your Geode version)
geode profile install build/...   # or drag the .geode package in-game
```

CI reference: `.github/workflows/` (Windows / Android / iOS matrix may vary by branch).

### Standalone replay tests (no GD)

Format registry / Hydro / Oxy / WBR unit tests:

```bash
cmake -S src/replay/test -B build-gdr-tests
cmake --build build-gdr-tests
ctest --test-dir build-gdr-tests --output-on-failure
```

If `liblzma` is found, `WB_HAVE_LZMA` is enabled automatically for Oxy compression tests.

### Notes

* Mod id is fixed: **`homeless.white-bot`** (`mod.json`) — do not change without coordinating releases.
* Project license file is **AGPL-3.0** (`LICENSE`). Do not relicense without written confirmation from the project owner.
* **Toasty TTR** format is intentionally not implemented until a separate permission is obtained.

## Disclaimer

**White Bot** is an unofficial Geometry Dash modification and is not affiliated with or endorsed by RobTop Games.

Please respect the original license of **White Bot** and all third-party libraries used by this project.

## License

This project is licensed under the terms specified in the [`LICENSE`](LICENSE) file.

Third-party components may be distributed under their own respective licenses.
