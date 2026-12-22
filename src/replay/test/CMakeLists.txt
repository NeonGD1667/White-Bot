# Standalone gdr unit tests — no Geode SDK required.
# Build:
#   cmake -S src/replay/test -B build-gdr-tests
#   cmake --build build-gdr-tests
#   ctest --test-dir build-gdr-tests --output-on-failure

cmake_minimum_required(VERSION 3.20)
project(wb_gdr_tests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(WB_SRC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set(WB_REPLAY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/..")

add_library(wb_gdr STATIC
    "${WB_REPLAY_ROOT}/gdr.cpp"
    "${WB_REPLAY_ROOT}/v4/FormatRegistry.cpp"
    "${WB_REPLAY_ROOT}/v4/OxyCodec.cpp"
    "${WB_REPLAY_ROOT}/v4/HydroCodec.cpp"
    "${WB_REPLAY_ROOT}/v4/XdAdapter.cpp"
)
target_include_directories(wb_gdr
    PUBLIC
        "${WB_REPLAY_ROOT}"
        "${WB_SRC_ROOT}"
)
if(MSVC)
    target_compile_options(wb_gdr PRIVATE /W4 /permissive-)
else()
    target_compile_options(wb_gdr PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

add_executable(gdr_tests gdr_tests.cpp)
target_link_libraries(gdr_tests PRIVATE wb_gdr)
target_include_directories(gdr_tests PRIVATE "${WB_REPLAY_ROOT}")

enable_testing()
add_test(NAME gdr_tests COMMAND gdr_tests)

# Optional micro-bench (not registered as a failing test)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/gdr_bench.cpp")
    add_executable(gdr_bench gdr_bench.cpp)
    target_link_libraries(gdr_bench PRIVATE wb_gdr)
endif()

add_executable(v4_registry_tests v4_registry_tests.cpp)
target_link_libraries(v4_registry_tests PRIVATE wb_gdr)
target_include_directories(v4_registry_tests PRIVATE "${WB_REPLAY_ROOT}")
add_test(NAME v4_registry_tests COMMAND v4_registry_tests)

# Optional liblzma for Oxy LZMA2 decode
find_library(LZMA_LIB lzma)
find_path(LZMA_INCLUDE lzma.h)
if(LZMA_LIB AND LZMA_INCLUDE)
  message(STATUS "liblzma found — enabling WB_HAVE_LZMA")
  target_compile_definitions(wb_gdr PUBLIC WB_HAVE_LZMA)
  target_include_directories(wb_gdr PUBLIC ${LZMA_INCLUDE})
  target_link_libraries(wb_gdr PUBLIC ${LZMA_LIB})
else()
  message(STATUS "liblzma not found — Oxy LZMA2 decode disabled")
endif()
