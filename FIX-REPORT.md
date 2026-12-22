# White Bot V4 — Fix Report (v3 / Pass-3)

## Pass-1 / Pass-2 retained
Hydro/Oxy enum + save, Feature hooks, seasonal logos, CRC, vu128 validation, EditorUI init hook, uint64 Oxy deltas, etc.

## Pass-3 fixes

### 1. Oxy frame accumulation overflow
- **File:** `src/replay/v4/OxyCodec.cpp`
- **Bug:** `frame += delta` could wrap `uint64_t`
- **Fix:**
```cpp
if (delta > UINT64_MAX - frame)
    return mkErr(gdr::ErrorCode::Corrupt, "oxy: frame overflow");
frame += delta;
```
- Includes `<climits>`.

### 2. Redundant encoder loop removed
- **File:** `src/replay/v4/OxyCodec.cpp`
- **Bug:** preliminary loop computed unused `prev` / `f`
- **Fix:** deleted dead loop; keep absolute-frame → delta path only.

### 3. EditorUI hook
- **File:** `src/hooks/FeatureHooks.cpp`
- **Status:** Hook remains `bool EditorUI::init(LevelEditorLayer*)` → `onEditorInit(this)`.
- Matches in-tree `DllBotEditorUI` usage (`m_editorLayer`).
- **Geode SDK headers not present in this environment** — signature not re-verified against official bindings; treat as *pattern-verified, SDK-unverified*.

### 4. gdr_tests / t10 investigation
- **Test:** `t10_empty_truncated_bad_header` encodes a 200-input / 50-fix replay for 4 formats and imports **every strict prefix** (0 … size-1).
- **Finding:** Not an infinite loop. Reader `varint` is bounded to 10 bytes; section loop exits on `atEnd` / `failed`.
- **Cost:** O(n) imports per format → ~60s wall time on this host (ctest: **62.65s**, PASSED).
- Independent audit “TIMEOUT” is consistent with a short CI timeout, not a hang.
- **Action:** No test removal; no artificial timeout bump. Documented only.

## Changed files (Pass-3)
- `src/replay/v4/OxyCodec.cpp`
- `src/replay/test/v4_registry_tests.cpp` (near-max frame regression)
- `FIX-REPORT.md`

## Build & test logs (actual)
```
cmake configure: OK (liblzma not found — Oxy LZMA2 decode disabled)
cmake --build: OK (gdr_tests, v4_registry_tests, gdr_bench)
ctest:
  gdr_tests ............... Passed   62.65 sec
  v4_registry_tests ....... Passed    0.00 sec
  100% tests passed
v4_registry_tests binary: all passed
```
Full Geode mod compile: **NOT performed** (SDK unavailable).

## Remaining known issues
- Geode/Windows CI required for full mod link and final EditorUI signature confirmation
- Oxy LZMA2 needs liblzma at build time
- Hydro delta bit-width limited by format design
- TTR disabled
- Mod-list icon is static `logo.png`
- `gdr_tests` ~1 minute on modest CPU due to exhaustive prefix scan in t10
