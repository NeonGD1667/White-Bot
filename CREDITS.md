# Credits

## Homeless Team

Primary development of **White Bot**.

## Upstream / derived work

- **XDBot** by **Zilko** — foundation credited in `about.md` / README. Respect the original project’s license and attribution requirements.
- Community Geometry Dash modding ecosystem (Geode SDK authors and contributors).

## Format specifications (no code copied in M0)

- **Hydro** / **Oxy** replay format docs — EESports / meticulousRose (MIT). Future adapters must retain MIT notice if code is used.
- **GDR / GDR2** public format documentation (maxnut and collaborators).

## Libraries

- **FFmpeg** and codec libraries (see `DEPENDENCIES.md`) — licenses depend on the linked package (GPL package with x264 is common in this project’s CMake defaults).
- **nlohmann/json** — vendored header under `src/replay/json.hpp`.
- **SLC** — vendored under `src/replay/slc/` (license clarification pending).

## Permissions

Human-readable consent notes for third-party code use: `docs/permissions/README.md` (screenshots / messages to be filled by project maintainers).

## Format specifications (clean-room implementations)

- **Hydro** (H2OGMD) and **Oxy** (OXYGMD) public format documentation by EESports / meticulousRose (**MIT**).
  White Bot includes independent encode/decode under `src/replay/v4/HydroCodec.*` and `OxyCodec.*` written from the published layout (magic, CRC32 poly `0xEDB88320`, bit packing, vu128 groups). No source files from those repositories were copied.

## GPL community bots

Project owner confirmed AGPL-3.0 for White Bot and stated that authors of referenced GPL-3.0 bots granted permission to reuse code with credit.
Any adapted logic is attributed here; avoid unsafe techniques (unverified DLL injection, memory-patching unrelated modules).

## Ecosystem feature matrix

White Bot V4 reimplements common Geometry Dash bot capabilities as first-party features
(registry + settings), informed by public behavior of tools such as xdBot lineage,
ReplayBot (conversion hub idea), Hydro/Oxy (MIT formats), and other community bots.
Source code from GPL projects is only used when the project license (AGPL-3.0) and
owner permission allow; unsafe techniques are excluded.

## ReplayBot RPLY

Binary layout for `.replay` / RPLY implemented from the public MIT source of
[matcool/ReplayBot](https://github.com/matcool/ReplayBot) (copyright mat).
MIT notice retained by this credit entry.

## ToastyReplay

Licensed PolyForm Strict 1.0.0 — **not** redistributed. See `src/replay/v4/toasty/README.md`.

## Hitbox overlay & visual assists

Hitbox classification categories and draw approach informed by GPL community bots
(skkBot and similar). Reimplemented in White Bot (AGPL-3.0) under project owner
permission to reuse GPL ideas/code with attribution. No ToastyReplay/PolyForm sources.
