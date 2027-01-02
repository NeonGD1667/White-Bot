cmake_minimum_required(VERSION 3.21)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Platform architectures
if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(WhiteBot
    VERSION 4.0.0
    LANGUAGES CXX
)

# This mod is built with clang everywhere (GitHub Actions already does).
# cl.exe is not supported.
if (CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    message(WARNING
        "WhiteBot is built with clang. cl.exe is not supported; "
        "configure with clang/clang-cl instead."
    )
endif()

# Read mod ID from mod.json
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/mod.json" MOD_JSON)
string(JSON MOD_ID GET "${MOD_JSON}" id)

# ---------------------------------------------------------------------------
# Mod source files
# ---------------------------------------------------------------------------
add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/hooks/FeatureHooks.cpp
    src/global.cpp
    src/pathfinder.cpp
    src/macro.cpp
    src/keybinds.cpp
    src/utils/utils.cpp
    src/utils/sha256.cpp
    src/replay/gdr.cpp
    src/replay/legacy/legacy_gdr.cpp
    src/renderer/renderer.cpp
    src/macro/format_bootstrap.cpp
    src/renderer/render_hud.cpp
    src/download/version_manager.cpp

    src/hacks/other.cpp
    src/hacks/seasonal_logo.cpp
    src/features/port_features.cpp
    src/features/macro_diff.cpp
    src/hacks/visual_extras.cpp
    src/hacks/hitboxes.cpp
    src/hacks/tps_bypass.cpp
    src/hacks/frame_stepper.cpp
    src/hacks/layout_mode.cpp
    src/hacks/show_trajectory.cpp
    src/hacks/coin_finder.cpp
    src/hacks/clickbot.cpp
    src/hacks/autoclicker.cpp
    src/macro/formats/GDR2Format.cpp
    src/macro/formats/WBRFormat.cpp
    src/replay/v4/OxyCodec.cpp
    src/replay/v4/XdAdapter.cpp
    src/replay/v4/HydroCodec.cpp
    src/replay/v4/FormatRegistry.cpp
    src/macro/formats/OxyFormat.cpp
    src/macro/formats/HydroFormat.cpp
    src/features/ecosystem_features.cpp
    src/macro/formats/PlaintextFormat.cpp
    src/macro/formats/ToastyTtrGate.cpp
    src/macro/formats/WbtFormat.cpp
    src/macro/formats/RplyFormat.cpp
    src/macro/formats/GdrFormat.cpp
    src/macro/formats/XdFormat.cpp
    src/macro/MacroFormat.cpp
    src/features/FeatureManager.cpp
    src/features/LegacyBridges.cpp
    src/features/bot_extras.cpp
    src/features/GlobalSync.cpp
    src/hacks/auto_wave_spam.cpp
    src/hacks/auto_straight_fly.cpp
    src/hacks/fake_taps.cpp
    src/hacks/noclip_tint.cpp

    src/ui/macro_editor.cpp
    src/ui/macro_timeline_layer.cpp
    src/ui/button_edit_layer.cpp
    src/ui/game_ui.cpp
    src/ui/record_layer.cpp
    src/ui/wb_tab_menu.cpp
    src/ui/FeatureListLayer.cpp
    src/ui/feature_menu_hook.cpp
    src/ui/render_settings_layer.cpp
    src/ui/load_macro_layer.cpp
    src/ui/macro_swapper.cpp
    src/ui/macro_cell.cpp
    src/ui/clickbot_layer.cpp
    src/ui/button_setting.cpp

    src/practice_fixes/input.cpp
    src/practice_fixes/player.cpp
    src/practice_fixes/play_layer.cpp
)

# ---------------------------------------------------------------------------
# Geode SDK
# ---------------------------------------------------------------------------
if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR
        "Unable to find Geode SDK! "
        "Please define GEODE_SDK environment variable to point to Geode"
    )
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory(
    "$ENV{GEODE_SDK}"
    "${CMAKE_CURRENT_BINARY_DIR}/geode"
)

setup_geode_mod(${PROJECT_NAME})

# ---------------------------------------------------------------------------
# Include directories
# ---------------------------------------------------------------------------
# SLC replay format include root.
# (nlohmann/json is NOT taken from CMake/CPM: the sources include the vendored
#  copy src/replay/json.hpp directly, see macro_index_popup.hpp / record_layer.cpp.)
target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/replay/slc"
)

# ---------------------------------------------------------------------------
# Embedded FFmpeg (Android, iOS, macOS and Windows)
# ---------------------------------------------------------------------------
# Replaces the eclipse.ffmpeg-api dependency on every platform.
# Windows additionally keeps ffmpeg.exe for "Legacy Render".
#
# Package layout (built by https://github.com/NeonGD1667/White-Bot-FFMPEG):
#   include/libavcodec/... include/libavformat/... include/libavutil/... (FFmpeg headers)
#   lib/arm64-v8a/        Android arm64
#   lib/armeabi-v7a/      Android armv7
#   lib/ios-arm64/        iOS
#   lib/macos-universal/  macOS (arm64 + x86_64)
#   lib/windows-x64/      Windows (MSVC ABI, dynamic CRT /MD)
#
# Required libraries: avformat avcodec avfilter swscale swresample avutil
# Optional libraries: aom vpx x264 x265 (linked only if present)
#
# GPL note: linking GPL libraries such as x264/x265 makes the resulting
# distribution subject to the GPL.
#
# Package selection, in this order:
#   1. -DWB_FFMPEG_DIR=<dir> (default: <source dir>/src/renderer/ffmpeg) if it contains lib/<target>
#   2. -DWB_FFMPEG_URL=<package .tar.gz>
#   3. the default release URL below

set(WB_IS_IOS FALSE)
if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(WB_IS_IOS TRUE)
endif()

set(WB_IS_MACOS FALSE)
if (APPLE AND NOT WB_IS_IOS)
    set(WB_IS_MACOS TRUE)
endif()

if (ANDROID OR WB_IS_IOS OR WB_IS_MACOS OR WIN32)

    # Tells the sources to use the embedded FFmpeg (src/renderer/ffmpeg/backend.hpp).
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        WB_FFMPEG_EMBEDDED
    )

    # Platform folder inside the package.
    if (ANDROID)
        if (NOT ANDROID_ABI STREQUAL "arm64-v8a"
            AND NOT ANDROID_ABI STREQUAL "armeabi-v7a")
            message(FATAL_ERROR
                "Unsupported Android ABI '${ANDROID_ABI}'. "
                "Expected arm64-v8a or armeabi-v7a."
            )
        endif()

        set(WB_FFMPEG_TARGET "${ANDROID_ABI}")
    elseif (WB_IS_IOS)
        set(WB_FFMPEG_TARGET "ios-arm64")
    elseif (WIN32)
        set(WB_FFMPEG_TARGET "windows-x64")
    else()
        set(WB_FFMPEG_TARGET "macos-universal")
    endif()

    # The package is vendored inside the repository (byte-identical to the
    # v1.0.0 release tarball, see DEPENDENCIES.md), so a clean checkout builds
    # hermetically without network access.
    set(WB_FFMPEG_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/src/renderer/ffmpeg"
        CACHE PATH
        "Prebuilt FFmpeg package directory (include/ + lib/<target>/)"
    )

    set(WB_FFMPEG_URL
        ""
        CACHE STRING
        "URL of the prebuilt FFmpeg package (.tar.gz)"
    )

    # Default: the official White Bot FFmpeg v1.0.0 package (GPL build, with x264).
    # A URL passed through -DWB_FFMPEG_URL takes priority.
    if ("${WB_FFMPEG_URL}" STREQUAL "")
        set(WB_FFMPEG_URL
            "https://github.com/NeonGD1667/White-Bot-FFMPEG/releases/download/v1.0.0/white-bot-ffmpeg-8.1.2-r1-gpl.tar.gz"
        )
    endif()

    message(STATUS "White Bot FFmpeg target: ${WB_FFMPEG_TARGET}")
    message(STATUS "White Bot FFmpeg directory: ${WB_FFMPEG_DIR}")

    # Download and extract the package if it is not available locally.
    if (NOT EXISTS "${WB_FFMPEG_DIR}/lib/${WB_FFMPEG_TARGET}")
        if ("${WB_FFMPEG_URL}" STREQUAL "")
            message(FATAL_ERROR
                "FFmpeg package not found. Set WB_FFMPEG_DIR or WB_FFMPEG_URL."
            )
        endif()

        message(STATUS "Downloading White Bot FFmpeg package: ${WB_FFMPEG_URL}")

        # Immutable pin: refuse to use a package whose bytes differ from the
        # v1.0.0 release we audited (FFmpeg 8.1.2-r1, GPL, x264, 5 targets).
        CPMAddPackage(
            NAME wb_ffmpeg
            URL "${WB_FFMPEG_URL}"
            URL_HASH SHA256=77593abf2c821bdf7e04d927dd2415345033d1536c2b2a12c7addd176eed19f1
            DOWNLOAD_ONLY YES
        )

        if (NOT wb_ffmpeg_SOURCE_DIR)
            message(FATAL_ERROR
                "Failed to download or extract the White Bot FFmpeg package."
            )
        endif()

        set(WB_FFMPEG_DIR "${wb_ffmpeg_SOURCE_DIR}")
        message(STATUS "FFmpeg package extracted to: ${WB_FFMPEG_DIR}")
    endif()

    # Validate the package.
    if (NOT EXISTS "${WB_FFMPEG_DIR}/include")
        message(FATAL_ERROR "FFmpeg headers not found: ${WB_FFMPEG_DIR}/include")
    endif()

    if (NOT EXISTS "${WB_FFMPEG_DIR}/lib/${WB_FFMPEG_TARGET}")
        message(FATAL_ERROR
            "Missing prebuilt FFmpeg for ${WB_FFMPEG_TARGET}: "
            "${WB_FFMPEG_DIR}/lib/${WB_FFMPEG_TARGET}"
        )
    endif()

    # lib<name>.a (Android / Apple), lib<name>.lib or <name>.lib (Windows / MSVC).
    function(wb_find_ffmpeg_lib out name)
        set(found "")

        foreach (candidate "lib${name}.a" "lib${name}.lib" "${name}.lib")
            if (EXISTS "${WB_FFMPEG_DIR}/lib/${WB_FFMPEG_TARGET}/${candidate}")
                set(found "${WB_FFMPEG_DIR}/lib/${WB_FFMPEG_TARGET}/${candidate}")
                break()
            endif()
        endforeach()

        set(${out} "${found}" PARENT_SCOPE)
    endfunction()

    set(WB_FFMPEG_STATIC)

    # Required libraries.
    foreach (lib IN ITEMS avformat avcodec avfilter swscale swresample avutil)
        wb_find_ffmpeg_lib(lib_path "${lib}")

        if ("${lib_path}" STREQUAL "")
            message(FATAL_ERROR
                "Missing required FFmpeg library '${lib}' in "
                "${WB_FFMPEG_DIR}/lib/${WB_FFMPEG_TARGET}"
            )
        endif()

        list(APPEND WB_FFMPEG_STATIC "${lib_path}")
    endforeach()

    # Optional codec libraries.
    foreach (lib IN ITEMS aom vpx x264 x265)
        wb_find_ffmpeg_lib(lib_path "${lib}")

        if (NOT "${lib_path}" STREQUAL "")
            list(APPEND WB_FFMPEG_STATIC "${lib_path}")
        endif()
    endforeach()

    message(STATUS "FFmpeg static libraries:")
    foreach (lib_path IN LISTS WB_FFMPEG_STATIC)
        message(STATUS "  ${lib_path}")
    endforeach()

    # FFmpeg wrapper sources (recorder / audio mixer).
    target_sources(${PROJECT_NAME} PRIVATE
        src/renderer/ffmpeg/recorder.cpp
        src/renderer/ffmpeg/audio_mixer.cpp
        src/renderer/ffmpeg/ffmpeg_utils.cpp
    )

    # The armeabi-v7a prebuilt x264 uses 64-bit file offsets and therefore
    # references ftello64/fseeko64, which bionic only exports from API 24.
    # Provide API-23 fallbacks so Android32 keeps building (see the file).
    if (ANDROID AND ANDROID_ABI STREQUAL "armeabi-v7a")
        target_sources(${PROJECT_NAME} PRIVATE
            src/renderer/ffmpeg/android32_lfs_compat.cpp
        )
    endif()

    # Headers must match the prebuilt libraries (not src/renderer/ffmpeg/libav*).
    target_include_directories(${PROJECT_NAME} PRIVATE
        "${WB_FFMPEG_DIR}/include"
    )

    # Platform-specific linking.
    if (ANDROID)

        target_link_libraries(${PROJECT_NAME}
            -Wl,--start-group
            ${WB_FFMPEG_STATIC}
            -Wl,--end-group
            z
            android
            mediandk
            EGL
            log
        )

        # Keep FFmpeg symbols private so they never clash with other mods.
        target_link_options(${PROJECT_NAME} PRIVATE
            -Wl,--exclude-libs,ALL
        )

        # Do NOT define __USE_FILE_OFFSET64 / _FILE_OFFSET_BITS=64 for armeabi-v7a here: Geode
        # builds Android with ANDROID_PLATFORM 23, and on 32-bit bionic below API 24 that define
        # hides fseeko/ftello, which breaks libc++'s <fstream> (precompiled header fails).
        # The ffmpeg static libs carry their own file-offset settings; White Bot code does not
        # use off_t with them.
        if (NOT ANDROID_ABI STREQUAL "armeabi-v7a")
            # Android 16 KB page-size compatibility (64-bit only).
            target_link_options(${PROJECT_NAME} PRIVATE
                -Wl,-z,max-page-size=16384
            )
        endif()

    elseif (WIN32)

        target_link_libraries(${PROJECT_NAME}
            ${WB_FFMPEG_STATIC}
            ws2_32
            secur32
            bcrypt
            ole32
            user32
            uuid
            strmiids
            mfuuid
            mfplat
            ncrypt
            shlwapi
            crypt32
        )

    else()

        # iOS / macOS: VideoToolbox is the hardware encoder.
        target_link_libraries(${PROJECT_NAME}
            ${WB_FFMPEG_STATIC}
            z
            bz2
            iconv
            c++
            "-framework VideoToolbox"
            "-framework CoreMedia"
            "-framework CoreVideo"
            "-framework CoreFoundation"
            "-framework AudioToolbox"
            "-framework Security"
        )
        # CoreVideo texture caches need GL (zero-copy)
        if (WB_IS_IOS)
            target_link_libraries(${PROJECT_NAME} "-framework OpenGLES")
        else()
            target_link_libraries(${PROJECT_NAME} "-framework OpenGL")
        endif()

    endif()

    message(STATUS "White Bot FFmpeg configured for ${WB_FFMPEG_TARGET}")

endif()


# ---------------------------------------------------------------------------
# M1: optional Geode-free gdr tests (also buildable via src/replay/test/CMakeLists.txt)
# ---------------------------------------------------------------------------
option(WB_BUILD_GDR_TESTS "Build standalone gdr unit tests (no Geode)" OFF)
if (WB_BUILD_GDR_TESTS)
    enable_testing()
    add_library(wb_gdr STATIC src/replay/gdr.cpp)
    target_include_directories(wb_gdr PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/src/replay"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
    )
    target_compile_features(wb_gdr PUBLIC cxx_std_20)
    add_executable(gdr_tests src/replay/test/gdr_tests.cpp)
    target_link_libraries(gdr_tests PRIVATE wb_gdr)
    add_test(NAME gdr_tests COMMAND gdr_tests)
endif()

# Optional liblzma for Oxy LZMA2
find_library(WB_LZMA_LIB lzma)
find_path(WB_LZMA_INCLUDE lzma.h)
if(WB_LZMA_LIB AND WB_LZMA_INCLUDE)
  message(STATUS "White Bot: liblzma found — Oxy LZMA2 enabled")
  target_compile_definitions(${PROJECT_NAME} PRIVATE WB_HAVE_LZMA)
  target_include_directories(${PROJECT_NAME} PRIVATE ${WB_LZMA_INCLUDE})
  target_link_libraries(${PROJECT_NAME} ${WB_LZMA_LIB})
endif()
