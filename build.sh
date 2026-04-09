#!/usr/bin/env bash
# ──────────────────────────────────────────────────────────────────────────────
#  Monithor — Unified build script
#  Usage: ./build.sh [options]
#
#  Options:
#    --host-only    Build only the JUCE host application
#    --app-only     Build only the Flutter mobile app
#    --ios          Build Flutter app for iOS (requires Xcode)
#    --android      Build Flutter app for Android (requires Android SDK)
#    --clean        Remove previous build artifacts before building
#    --debug        Build in Debug mode (default: Release)
#    --help         Show this help message
# ──────────────────────────────────────────────────────────────────────────────
set -euo pipefail

# ── Colors ────────────────────────────────────────────────────────────────────
RED='\033[0;31m'; GREEN='\033[0;32m'; YELLOW='\033[1;33m'
CYAN='\033[0;36m'; BOLD='\033[1m'; RESET='\033[0m'

ok()   { echo -e "${GREEN}✓${RESET} $*"; }
info() { echo -e "${CYAN}→${RESET} $*"; }
warn() { echo -e "${YELLOW}⚠${RESET} $*"; }
err()  { echo -e "${RED}✗ ERROR:${RESET} $*" >&2; }
step() { echo -e "\n${BOLD}${CYAN}━━ $* ${RESET}"; }

# ── Defaults ──────────────────────────────────────────────────────────────────
BUILD_HOST=true
BUILD_APP=true
BUILD_IOS=false
BUILD_ANDROID=false
CLEAN=false
BUILD_TYPE="Release"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
START_TIME=$(date +%s)

# ── Parse arguments ───────────────────────────────────────────────────────────
for arg in "$@"; do
  case "$arg" in
    --host-only)  BUILD_APP=false ;;
    --app-only)   BUILD_HOST=false ;;
    --ios)        BUILD_IOS=true ;;
    --android)    BUILD_ANDROID=true ;;
    --clean)      CLEAN=true ;;
    --debug)      BUILD_TYPE="Debug" ;;
    --release)    BUILD_TYPE="Release" ;;
    --help|-h)
      grep '^#' "$0" | head -20 | sed 's/^# \{0,2\}//'
      exit 0 ;;
    *)
      err "Unknown argument: $arg"
      echo "Run './build.sh --help' for usage."
      exit 1 ;;
  esac
done

# ── Header ────────────────────────────────────────────────────────────────────
echo -e "${BOLD}"
echo "  ███╗   ███╗ ██████╗ ███╗   ██╗██╗████████╗██╗  ██╗ ██████╗ ██████╗"
echo "  ████╗ ████║██╔═══██╗████╗  ██║██║╚══██╔══╝██║  ██║██╔═══██╗██╔══██╗"
echo "  ██╔████╔██║██║   ██║██╔██╗ ██║██║   ██║   ███████║██║   ██║██████╔╝"
echo "  ██║╚██╔╝██║██║   ██║██║╚██╗██║██║   ██║   ██╔══██║██║   ██║██╔══██╗"
echo "  ██║ ╚═╝ ██║╚██████╔╝██║ ╚████║██║   ██║   ██║  ██║╚██████╔╝██║  ██║"
echo "  ╚═╝     ╚═╝ ╚═════╝ ╚═╝  ╚═══╝╚═╝   ╚═╝   ╚═╝  ╚═╝ ╚═════╝ ╚═╝  ╚═╝"
echo -e "${RESET}"
echo -e "  Build type: ${BOLD}${BUILD_TYPE}${RESET}  |  Host: $([ "$BUILD_HOST" = true ] && echo yes || echo no)  |  App: $([ "$BUILD_APP" = true ] && echo yes || echo no)"
echo ""

cd "$SCRIPT_DIR"

# ── Check prerequisites ───────────────────────────────────────────────────────
step "Checking prerequisites"

check_cmd() {
  if command -v "$1" &>/dev/null; then
    ok "$1 $(${2:-$1 --version 2>&1 | head -1})"
  else
    err "$1 not found. $3"
    exit 1
  fi
}

if $BUILD_HOST; then
  check_cmd cmake "" "Install via: brew install cmake"
  check_cmd git  "" "Install Xcode Command Line Tools"
  if ! xcode-select -p &>/dev/null; then
    err "Xcode Command Line Tools not installed. Run: xcode-select --install"
    exit 1
  fi
  ok "Xcode CLT ($(xcode-select -p))"
fi

if $BUILD_APP; then
  check_cmd flutter "flutter --version 2>&1 | head -1" \
    "Install Flutter SDK: https://flutter.dev/docs/get-started/install"
fi

# ── Git submodules ────────────────────────────────────────────────────────────
step "Updating git submodules"
if [ -f ".gitmodules" ]; then
  git submodule update --init --recursive
  ok "Submodules up to date"
else
  warn "No .gitmodules found — skipping"
fi

# ── Clean ─────────────────────────────────────────────────────────────────────
if $CLEAN; then
  step "Cleaning previous builds"
  if $BUILD_HOST && [ -d "build" ]; then
    rm -rf build/
    ok "Removed build/"
  fi
  if $BUILD_APP && [ -d "app/.dart_tool" ]; then
    rm -rf app/.dart_tool app/build/
    ok "Removed app/.dart_tool and app/build/"
  fi
fi

# ── Host build (JUCE / CMake) ─────────────────────────────────────────────────
if $BUILD_HOST; then
  step "Building JUCE Host (macOS)"

  CPU_COUNT=$(sysctl -n hw.logicalcpu 2>/dev/null || echo 4)

  info "CMake configure (${BUILD_TYPE})..."
  cmake -B build \
        -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
        -DCMAKE_OSX_DEPLOYMENT_TARGET="12.0" \
        2>&1 | grep -E "^(--|\[|CMake|Error|error)" || true

  info "Compiling with ${CPU_COUNT} threads..."
  cmake --build build \
        --target MonithorHost \
        --config "${BUILD_TYPE}" \
        -j "${CPU_COUNT}"

  # Locate the built app
  APP_PATH=$(find build -name "Monithor Host.app" -maxdepth 5 2>/dev/null | head -1)
  if [ -n "$APP_PATH" ]; then
    ok "Host built: ${APP_PATH}"
  else
    ok "Host build complete (binary in build/)"
  fi
fi

# ── Flutter App build ─────────────────────────────────────────────────────────
if $BUILD_APP; then
  step "Building Flutter App"

  cd app

  info "Installing dependencies (flutter pub get)..."
  flutter pub get

  if $BUILD_IOS; then
    info "Building iOS (no codesign)..."
    flutter build ios --no-codesign \
      $([ "$BUILD_TYPE" = "Debug" ] && echo "--debug" || echo "--release")
    ok "iOS build complete: build/ios/iphoneos/Runner.app"
  fi

  if $BUILD_ANDROID; then
    info "Building Android APK..."
    flutter build apk \
      $([ "$BUILD_TYPE" = "Debug" ] && echo "--debug" || echo "--release")
    ok "Android APK: build/app/outputs/flutter-apk/app-release.apk"
  fi

  if ! $BUILD_IOS && ! $BUILD_ANDROID; then
    ok "Flutter dependencies ready. Run with --ios or --android to compile."
  fi

  cd "$SCRIPT_DIR"
fi

# ── Summary ───────────────────────────────────────────────────────────────────
END_TIME=$(date +%s)
ELAPSED=$((END_TIME - START_TIME))
MINUTES=$((ELAPSED / 60))
SECONDS=$((ELAPSED % 60))

echo ""
echo -e "${GREEN}${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "${GREEN}${BOLD}  Build completado en ${MINUTES}m ${SECONDS}s${RESET}"
echo -e "${GREEN}${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""
