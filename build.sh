#!/usr/bin/env bash
# ──────────────────────────────────────────────────────────────────────────────
#  Monithor — Unified build script
#  Usage: ./build.sh [options]
#
#  Options:
#    --host-only       Build only the JUCE host application
#    --app-only        Build only the Flutter mobile app
#    --ios             Build Flutter app for iOS (requires Xcode)
#    --android         Build Flutter app for Android (requires Android SDK)
#    --clean           Remove previous build artifacts before building
#    --debug           Build in Debug mode (default: Release)
#    --dist            Sign the macOS host app (set MONITHOR_SIGNING_ID env var for Developer ID)
#    --gen-keystore    Generate Android release keystore (requires MONITHOR_KEYSTORE_PASS)
#    --help            Show this help message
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
DIST_SIGN=false
GEN_KEYSTORE=false
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
START_TIME=$(date +%s)

# ── Parse arguments ───────────────────────────────────────────────────────────
for arg in "$@"; do
  case "$arg" in
    --host-only)  BUILD_APP=false ;;
    --app-only)   BUILD_HOST=false ;;
    --ios)        BUILD_IOS=true ;;
    --android)    BUILD_ANDROID=true ;;
    --clean)         CLEAN=true ;;
    --debug)         BUILD_TYPE="Debug" ;;
    --release)       BUILD_TYPE="Release" ;;
    --dist)          DIST_SIGN=true ;;
    --gen-keystore)  GEN_KEYSTORE=true ;;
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

if $BUILD_HOST; then
  for tool in cmake git pkg-config; do
    if command -v "$tool" &>/dev/null; then
      ok "$tool"
    else
      err "$tool not found. Install via: brew install $tool"
      exit 1
    fi
  done

  if ! xcode-select -p &>/dev/null; then
    err "Xcode Command Line Tools not installed. Run: xcode-select --install"
    exit 1
  fi
  ok "Xcode CLT ($(xcode-select -p))"

  # ── Install libopus via Homebrew if not present ───────────────────────────
  if ! pkg-config --exists opus 2>/dev/null; then
    if command -v brew &>/dev/null; then
      info "libopus not found — installing via Homebrew..."
      brew install opus
      ok "libopus installed"
    else
      err "libopus not found and Homebrew is not available."
      err "Install Homebrew: https://brew.sh  then run: brew install opus"
      exit 1
    fi
  else
    ok "libopus $(pkg-config --modversion opus)"
  fi
fi

if $BUILD_APP; then
  if command -v flutter &>/dev/null; then
    ok "flutter"
  else
    err "flutter not found. Install: https://flutter.dev/docs/get-started/install"
    exit 1
  fi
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

  info "CMake configure (${BUILD_TYPE}, ${CPU_COUNT} cores)..."
  cmake -B build \
        -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
        -DCMAKE_OSX_DEPLOYMENT_TARGET="12.0"

  info "Compiling..."
  cmake --build build \
        --target MonithorHost \
        -- -j"${CPU_COUNT}"

  # Locate the built app bundle
  APP_PATH=$(find build -name "Monithor Host.app" -maxdepth 6 2>/dev/null | head -1)
  if [ -n "$APP_PATH" ]; then
    ok "Host built: ${APP_PATH}"

    if $DIST_SIGN; then
      SIGNING_ID="${MONITHOR_SIGNING_ID:--}"   # default: ad-hoc sign
      info "Signing ${APP_PATH} with identity: ${SIGNING_ID}..."
      codesign --force --deep --sign "${SIGNING_ID}" \
               --entitlements "${SCRIPT_DIR}/host/Entitlements.plist" \
               "${APP_PATH}"
      ok "Signed: $(codesign -d --verbose "${APP_PATH}" 2>&1 | head -1)"
    fi
  else
    ok "Host build complete (binary in build/)"
  fi
fi

# ── Generate Android keystore ─────────────────────────────────────────────────
if $GEN_KEYSTORE; then
  step "Generating Android release keystore"
  KEYSTORE_PATH="${MONITHOR_KEYSTORE_PATH:-monithor-release.jks}"
  KEYSTORE_PASS="${MONITHOR_KEYSTORE_PASS:?Set MONITHOR_KEYSTORE_PASS before running --gen-keystore}"
  KEY_PASS="${MONITHOR_KEY_PASS:-$KEYSTORE_PASS}"

  if [ -f "$KEYSTORE_PATH" ]; then
    warn "Keystore already exists at $KEYSTORE_PATH — skipping"
  else
    keytool -genkeypair -v \
      -keystore "$KEYSTORE_PATH" \
      -alias monithor \
      -keyalg RSA -keysize 2048 -validity 10000 \
      -storepass "$KEYSTORE_PASS" \
      -keypass "$KEY_PASS" \
      -dname "CN=Monithor, O=Christopher Arredondo, C=ES"
    ok "Keystore created: $KEYSTORE_PATH"
    echo ""
    warn "Keep $KEYSTORE_PATH safe — losing it means you cannot update the app on the Play Store."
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
    if [ "$BUILD_TYPE" = "Debug" ]; then
      flutter build ios --no-codesign --debug
    else
      flutter build ios --no-codesign --release
    fi
    ok "iOS build complete: build/ios/iphoneos/Runner.app"
  fi

  if $BUILD_ANDROID; then
    info "Building Android APK..."
    if [ "$BUILD_TYPE" = "Debug" ]; then
      flutter build apk --debug
    else
      flutter build apk --release
    fi
    ok "Android APK: build/app/outputs/flutter-apk/app-release.apk"
  fi

  if ! $BUILD_IOS && ! $BUILD_ANDROID; then
    ok "Flutter dependencies ready. Use --ios or --android to compile."
  fi

  cd "$SCRIPT_DIR"
fi

# ── Summary ───────────────────────────────────────────────────────────────────
END_TIME=$(date +%s)
ELAPSED=$((END_TIME - START_TIME))
MINUTES=$((ELAPSED / 60))
SECS=$((ELAPSED % 60))

echo ""
echo -e "${GREEN}${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "${GREEN}${BOLD}  Build completado en ${MINUTES}m ${SECS}s${RESET}"
echo -e "${GREEN}${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""
