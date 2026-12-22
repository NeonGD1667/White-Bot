# Open questions (M0+)

## Resolved (user 2026-12-18)

1. **License:** AGPL-3.0 is authoritative. `LICENSE` present; `about.md` updated (no longer claims Apache 2.0).
2. **SHA-256 updater:** Implemented (`src/utils/sha256.hpp` / `sha256.cpp`). When `update_package_sha256` is set, mismatch refuses install. When unset, install allowed with warning + logged actual hash. CI writes `.sha256` siblings and `checksums.txt`.
3. **Dead code:** Approved removals applied. **Kept** `src/replay/test/*` sources for M1 CTest.

## Still open

1. **XDBot** derivation: exact license + required attribution text.
2. Vendored **`src/replay/slc/*`**: SPDX / upstream project.
3. **nlohmann `json.hpp`**: confirm version string in NOTICE.
4. **FFmpeg GPL (x264)** package vs AGPL project redistribution obligations.
5. **“NakoMod”** string origins in sources.

## Architecture decisions applied in M2 (override if needed)

- **QĐ-1 (default applied):** integer frame/tick at `framerate` (gdr model). Sub-tick Q0.32 reserved in V4 capability flags; not yet stored as separate field until you confirm.
- **QĐ-2 (default applied):** keep **WBR** as writable native; Hydro/Oxy registered as experimental stubs (sniff only).

## Audit notes

- Tree `/home/workdir/artifacts/WB321` is the working V3.2-era source for M0.
- Incomplete extracts without `ui/` / `replay/` must not be treated as full V3.
