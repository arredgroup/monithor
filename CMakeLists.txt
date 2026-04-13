cmake_minimum_required(VERSION 3.22)
project(Monithor VERSION 0.1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── JUCE ──────────────────────────────────────────────────────────────────────
add_subdirectory(host/JUCE)

# ── libopus (via Homebrew) ────────────────────────────────────────────────────
# Install with: brew install opus
execute_process(
    COMMAND brew --prefix opus
    OUTPUT_VARIABLE OPUS_BREW_PREFIX
    OUTPUT_STRIP_TRAILING_WHITESPACE
    ERROR_QUIET
)

find_path(OPUS_INCLUDE_DIR opus/opus.h
    HINTS
        "${OPUS_BREW_PREFIX}/include"
        /opt/homebrew/include
        /usr/local/include
    REQUIRED
)

find_library(OPUS_LIBRARY
    NAMES opus
    HINTS
        "${OPUS_BREW_PREFIX}/lib"
        /opt/homebrew/lib
        /usr/local/lib
    REQUIRED
)

message(STATUS "Opus include: ${OPUS_INCLUDE_DIR}")
message(STATUS "Opus library: ${OPUS_LIBRARY}")

# ── nlohmann/json (header-only JSON, via Homebrew) ───────────────────────────
# Install with: brew install nlohmann-json
find_package(nlohmann_json REQUIRED)

# ── Host application ──────────────────────────────────────────────────────────
add_subdirectory(host)
