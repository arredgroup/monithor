cmake_minimum_required(VERSION 3.22)
project(Monithor VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── JUCE ──────────────────────────────────────────────────────────────────────
add_subdirectory(host/JUCE)

# ── libopus (via Homebrew / system pkg-config) ────────────────────────────────
# Install with: brew install opus
find_package(PkgConfig REQUIRED)
pkg_check_modules(OPUS REQUIRED opus)
if(OPUS_FOUND)
    message(STATUS "Found opus: ${OPUS_LIBRARIES} (includes: ${OPUS_INCLUDE_DIRS})")
endif()

# ── nlohmann/json (header-only JSON) ──────────────────────────────────────────
include(FetchContent)
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(json)

# ── Host application ──────────────────────────────────────────────────────────
add_subdirectory(host)
