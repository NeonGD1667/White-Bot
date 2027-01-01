# DLL Bot → White Bot

## v4.0.0

> Zero-Copy is experimental. Items marked **WIP** are not finished yet. Back up your macros before updating.

### Added
- New UI with horizontal tabs, a white theme and a morphing two-color background (Classic UI is still available).
- Experimental Zero-Copy rendering for Android, Windows (NVIDIA), macOS and iOS.
- Hardware encoding on mobile and Mac, motion blur, and Fast Render (not on iOS).
- Render queue, Render HUD, render presets and quick 1080p60 / 1440p60 / 4K60 buttons.
- GPU / FFmpeg check.
- Format registry with more macro formats, macro swapping and an editor button.
- AutoStraightFly, AutoWaveSpam and FakeTaps.
- PathFinder checkpoint option.
- Version Manager with Dev-beta / Main channels, Discord button and menu opacity settings.
- Desync Report and seasonal logos on the pause menu button.

### Improved
- WBR frame fixes now store vertical and horizontal velocity.
- Falls back to libx264 when a GPU encoder cannot be opened.
- Click Between Steps is turned off while recording or playing.
- Watermark shows the mod version.
- Updated to Geode SDK 6.2.1.

### Fixed
- Crash when pressing Load in the new UI.
- Broken or overflowing layouts: sidebar, Path Finder, Macro Timeline, save popups and the editor button.
- Missing-texture Play button.
- Pre-releases with tags like v3.0.1pre_release not listed in the updater.
- Zero-Copy selecting NVENC on unsupported devices.

### Roadmap Status

#### Renderer
- Overhaul the rendering system **(WIP)**
- Add one-pass rendering for simultaneous audio and video rendering **(WIP)**
- Add Zero-Copy rendering (experimental)
- Add CUDA acceleration (Windows NVIDIA Zero-Copy, experimental)
- Add dedicated hardware acceleration for AMD GPUs
- Optimize rendering for extremely large macros **(WIP)**
- Add real-time 4K mobile rendering **(WIP)**
- Add new FFmpeg API rendering
- Add FFmpeg library loading improvements **(WIP)**
- Add automatic resolution selection for mobile rendering **(WIP)**
- Add proper codec information for Windows and mobile architectures **(WIP)**
- Add unlimited render presets **(WIP)**
- Add Render HUD with real-time rendering speed
- Add render preview with custom arguments (PC only) **(WIP)**
- Add fast video filters **(WIP)**
- Improve rendering smoothness and performance **(WIP)**
- Fix rendering crashes on heavy levels **(WIP)**
- Fix rendering freezes and finalization issues **(WIP)**
- Fix rendering stopping abruptly at the end of macros **(WIP)**
- Fix robot animations during rendering **(WIP)**
- Fix mobile rendering issues **(WIP)**
- Fix mobile AutoResize resolution detection **(WIP)**

#### Macro System
- Add a scalable macro format registration system
- Add support for additional macro formats
- Improve macro format detection **(WIP)**
- Improve macro import/export handling **(WIP)**
- Improve Vanilla macro handling **(WIP)**
- Improve AutoSave **(WIP)**
- Add Macro Button in the Editor
- Add macro swapping during playback
- Fix sub-frame macro handling **(WIP)**
- Fix random deaths and missed initial inputs **(WIP)**
- Fix ghost Release inputs on restart and respawn **(WIP)**
- Fix input holding on level restart **(WIP)**
- Fix high-CPS bursts during macro playback **(WIP)**
- Fix StartPos playback issues **(WIP)**

#### Botting & Gameplay
- Add AutoStraightFly
- Add AutoWaveSpam
- Improve PathFinder **(WIP)**
- Better Show Hitboxes **(WIP)**
- Add automatic checkpoint placement to PathFinder (PC only)
- Fix PathFinder freezing/hanging on mobile **(WIP)**
- Add FakeTaps during macro playback
- Improve FakeTaps visuals **(WIP)**
- Update TPS Bypass **(WIP)**
- Add Sync TPS With FPS **(WIP)**
- Improve TPS Bypass status display **(WIP)**
- Improve Frame Stepper with proper Hold support **(WIP)**
- Restore and improve Show Trajectory **(WIP)**
- Improve support for all game modes **(WIP)**
- Improve Dual Portal handling **(WIP)**

#### Interface
- Further improve the interface design
- Add animated gradient effects
- Add menu background opacity settings
- Improve Blur with configurable target areas **(WIP)**
- Add official Discord server button
- Add Version Manager with version downgrading support
- Add Dev-Beta / Main release channels

#### Platform & Compatibility
- Improve Windows compatibility **(WIP)**
- Improve Android ARM64 compatibility **(WIP)**
- Improve Android ARMv7 compatibility **(WIP)**
- Improve iOS support **(WIP)**
- Improve macOS support **(WIP)**
- Improve cross-platform macro compatibility **(WIP)**
- Fix platform-specific rendering issues **(WIP)**
- Improve overall stability **(WIP)**

#### Documentation
- Update README **(WIP)**
- Update About page **(WIP)**
- Keep changelog synchronized with releases **(WIP)**
- Document supported macro formats **(WIP)**
- Document Macro Index **(WIP)**
- Document rendering system **(WIP)**

---

## ❄️ White Bot — Winter Update 2

### 🚀 New Features
- **Macro Index completed** — Completed the Macro Index implementation.
- **New WBR Macro** — Introduced the new WBR macro format.
- **FakeTaps Scale** — Added scale customization for FakeTaps.
- **FakeTaps Color** — Added color customization for FakeTaps.
- **Noclip Tint** — Added tint customization for Noclip.

### 🔧 Improvements & Updates
- **Geode SDK 6.0.0** — Ported White Bot to Geode SDK 6.0.0.
- **Geometry Dash 2.2091** — Updated compatibility to Geometry Dash 2.2091.

### ⚠️ Temporarily Disabled
- **macOS Support** — Temporarily disabled due to missing Geode bindings for the required function offsets. Support will return once the bindings issue is resolved.

---

**White Bot — Winter Update 2**  
*New features. New technology. Better experience.*

---

## v3.1.0 — Winter Update 1 ❄️

### Added
- Added iOS support.
- Added Macro Index (**approximately 90% complete; not fully tested yet**).
- Added a **Check Updates on Startup** setting.
- Added a changelog window with an **Install** button for each version in the Version Manager.

### Improved
- Upgraded the Geode SDK from **5.9.0 to 5.11.2**.
- Improved rendering performance on Windows and macOS by approximately **2×**.
- Redesigned the Version Manager to display release channels, release dates, and **Latest** / **Current** labels, with an information button for each version.
- Improved Settings UI consistency by aligning the **Open Menu**, **Downgrade**, and update controls with the other settings buttons.

### Fixed
- Fixed the Downgrade button not opening its intended interface.
- Fixed an `FMOD_RESULT` issue in the iOS build.
- Fixed the SDK target configuration.
- Fixed incorrect RGB rendering in the Record Layer.
- Fixed panel alignment issues in the Record Layer.

### Removed
- Removed the Blur API dependency and replaced it with a custom implementation in `blur.hpp`.

> **Compatibility:** White Bot v3.1.0 supports Geometry Dash **2.2081 only**. Geometry Dash 2.2091 is not supported yet.
>
> **White Bot Winter Update 1 — 2026** ❄️☃️

---

## v3.0.1 — Pre-release

### Added

- Added Macro Index (WIP again?).
- Added additional UI improvements.

### Fixed

- Fixed various bugs and stability issues.
- Fixed build issues with C++23 and Android ARMv7.

### Improved

- Improved overall stability.
- Improved macro handling.
- Improved UI and small details.

> DLL Bot v3.0.1 — Final pre-release before the White Bot rebrand. 🗿

---

## v3.0.0

### Added

- Added GDR2 macro format.
- Added SLC2 macro format.
- Added SLC3 macro format.
- Added Macro Index (WIP).
- Added RGB UI (Testing).
- Added format selection in Save Macro.
- Added SLC macro loading support.

### Fixed

- Fixed Android ARMv7 compilation issues.
- Fixed frame type handling when exporting macros.
- Fixed SLC atom size handling on 32-bit platforms.

### Improved

- Improved macro format compatibility.
- Improved the macro saving workflow.
- Improved UI for selecting macro formats.

> DLL Bot v3.0.0 — Macro formats are getting serious. 🗿

---

## v1.1.2

- **Add:** GDR2 (`.gdr2`) macro format — export and import support.
- **Add:** Format selector when saving macros (GDR / JSON / GDR2).
- **Fix:** Build error on GD 2.2081 (missing `m_dashFireFrame` in `PlayerData`).
- **Fix:** Platformer mode not saved/loaded correctly in GDR2 macros.

---

## v1.0.0

### Added

- Added HDR rendering (Libx265 / HEVC_NVENC).
- Added menu background blur (requires mod).
- Added custom keybinds for Frame Stepper.
- Added Frame Stepper Hold functionality with mobile on-screen button support.
- Added Telegram channel icon to the bot menu.
- Added `.gdr2` macro import support.
- Added built-in custom keybind support for opening the menu and toggling the macro.
- Added warning toast for legacy `.gdr` macros not recorded with DLL Bot.
- Added macro playback support during editor playtest.
- Added DLL Bot menu button to the editor pause layer.
- Added option to disable Auto Safe Mode.
- Added PathFinder (TEST).
- Added Ghost Playback (TEST).
- Added Auto Swift Click.
- Added Seamless Hold Continuity to prevent input drops when loading macros during holds.
- Added SpeedHack audio support.
- Added Speed Audio Sync.
- Completely rewrote the rendering system.
- Integrated Mobile FFmpeg API for native Android rendering.
- Added Confirm to Exit/Edit dialogs.
- Updated avatar/logo.
- Added CBF (Click Between Frames) and CBS support.
- Added Fast PBO rendering.
- Added Async Queue for rendering.
- Added Hardware Acceleration.
- Added Manual C++ VFlip.
- Added Macro Continue Botting.

### Improved

- Reworked the core botting system for improved stability.
- Ported the bot to Geometry Dash 2.2081.
- Rewrote the macro system from scratch.
- Updated Geode SDK targeting to v5.4.1.
- Improved cross-platform compilation and Geode v5 compatibility.

### Fixed

- Fixed various rendering, audio synchronization, macro playback, Frame Stepper, mobile, UI, and stability issues.
- Optimized the exact 1-frame stepper engine.

### v4.0.0 complete merge notes
- Feature bridges, HUD, PathFinder checkpoint setting, format registry helper, pause feature button

- MacroData↔Macro converter, GlobalSync, zero-copy setting
