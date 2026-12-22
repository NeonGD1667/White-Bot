# Dependencies — White Bot

This document reflects the **actual** build wiring in `CMakeLists.txt` (M0 correction).

## Geode SDK

- Required to build the mod (Geode CMake toolchain / `GEODE_SDK`).
- Version target: see `mod.json` (`geode` field).

## FFmpeg (render pipeline)

FFmpeg is **not** fully vendored as source under `src/renderer/ffmpeg/lib`.  
Headers under `src/renderer/ffmpeg/include` (and related trees) may exist for IDE/reference; **runtime/link libraries** are obtained as a **prebuilt package** when needed.

### How CMake resolves FFmpeg

1. `-DWB_FFMPEG_DIR=<dir>` if it contains `lib/<target>/` and `include/`.
2. Otherwise download via CPM from `-DWB_FFMPEG_URL` (default set in `CMakeLists.txt`).
3. Default package (when URL not overridden) is identified in CMake with **`URL_HASH SHA256=77593abf2c821bdf7e04d927dd2415345033d1536c2b2a12c7addd176eed19f1`** (verify against current `CMakeLists.txt` if changed).
4. Package name historically referenced as White Bot FFmpeg **8.1.2-r1** style **GPL** build (includes **x264**).

`WB_FFMPEG_EMBEDDED` is defined for platforms that use this embedded/prebuilt path (including Windows when the package is present).

### License note

A **GPL** FFmpeg build with x264 has copyleft implications for distribution. See `OPEN_QUESTIONS.md` and project `LICENSE` (AGPL-3.0 file present on some trees; `about.md` may still say Apache-2.0 — **do not change without written confirmation**).

## Other third-party code in-tree

| Component | Path | Notes |
|-----------|------|--------|
| nlohmann JSON | `src/replay/json.hpp` | Vendored; confirm version/license in header |
| SLC | `src/replay/slc/*` | Vendored; **license header incomplete** — OPEN_QUESTIONS |
| gdr library | `src/replay/gdr.*` | In-tree replay format stack |

## Build platforms (CI)

Workflows under `.github/workflows/` historically cover Windows / Android / iOS (macOS may be commented). Exact matrix: read workflow files in the branch you build.
