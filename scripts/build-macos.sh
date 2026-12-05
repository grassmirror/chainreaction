#!/usr/bin/env bash
# One-command macOS build + install for Refractor (VST3 / AU / Standalone).
# Run on a Mac with Xcode or Xcode Command Line Tools:
#
#   ./scripts/build-macos.sh
#
# Optional env:
#   ARCHS="arm64"              # default: host arch only (same as Grass Lab)
#   ARCHS="arm64;x86_64"       # universal (needs a healthy Xcode/SDK pair)
#   SKIP_INSTALL=1             # build only, do not copy into ~/Library/...
#   JOBS=8                     # parallel build jobs (default: ncpu)

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

red()  { printf '\033[31m%s\033[0m\n' "$*"; }
green(){ printf '\033[32m%s\033[0m\n' "$*"; }
bold() { printf '\033[1m%s\033[0m\n' "$*"; }

if [[ "$(uname -s)" != "Darwin" ]]; then
  red "This script must run on macOS (got $(uname -s))."
  exit 1
fi

if ! xcode-select -p >/dev/null 2>&1; then
  red "Xcode Command Line Tools not found."
  echo "Install with:  xcode-select --install"
  echo "Or install full Xcode from the App Store, then open it once to accept the license."
  exit 1
fi

if ! command -v cmake >/dev/null 2>&1; then
  red "cmake not found."
  echo "Install with Homebrew:  brew install cmake"
  exit 1
fi

# Respect the active developer dir (CLT or Xcode). Do NOT auto-switch to
# Xcode.app — that forces a license prompt and breaks CLT-only workflows
# (Grass Lab style). Override with: DEVELOPER_DIR=... ./scripts/build-macos.sh
if [[ -z "${DEVELOPER_DIR:-}" ]]; then
  DEV_DIR="$(xcode-select -p 2>/dev/null || true)"
  if [[ -n "$DEV_DIR" ]]; then
    export DEVELOPER_DIR="$DEV_DIR"
  fi
fi
bold "Using developer dir: ${DEVELOPER_DIR:-"(default)"}"
if ! xcrun --show-sdk-path >/dev/null 2>&1; then
  red "Apple SDK not usable yet."
  echo "If you see a license error, run:"
  echo "  sudo xcodebuild -license accept"
  echo "Or select CLT explicitly:"
  echo "  sudo xcode-select -s /Library/Developer/CommandLineTools"
  exit 1
fi

# Default to the machine's native arch (arm64 on Mac Studio) — Grass Lab style.
if [[ -z "${ARCHS:-}" ]]; then
  ARCHS="$(uname -m)"
  [[ "$ARCHS" == "x86_64" ]] || ARCHS="arm64"
fi
JOBS="${JOBS:-$(sysctl -n hw.ncpu 2>/dev/null || echo 4)}"
SKIP_INSTALL="${SKIP_INSTALL:-0}"

bold "=== Refractor - macOS build ==="
echo "  archs:  $ARCHS"
echo "  jobs:   $JOBS"
echo "  root:   $ROOT"
echo "  xcode:  $(xcode-select -p 2>/dev/null || echo missing)"
echo "  sdk:    $(xcrun --show-sdk-path 2>/dev/null || echo unknown)"
echo

if [[ ! -f libs/JUCE/CMakeLists.txt ]]; then
  bold "Fetching JUCE 8.0.6..."
  if [[ -f .gitmodules ]] && command -v git >/dev/null 2>&1; then
    git submodule update --init --recursive libs/JUCE || true
  fi
fi
if [[ ! -f libs/JUCE/CMakeLists.txt ]]; then
  mkdir -p libs
  git clone --depth 1 --branch 8.0.6 https://github.com/juce-framework/JUCE.git libs/JUCE
fi

bold "Configuring..."
# Wipe a half-broken build tree from a previous failed configure.
rm -rf build
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="$ARCHS" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="${CMAKE_OSX_DEPLOYMENT_TARGET:-11.0}"

bold "Building..."
cmake --build build --config Release -j"$JOBS"

ART="build/ChainReaction_artefacts/Release"
VST3_SRC="$ART/VST3/Refractor.vst3"
AU_SRC="$ART/AU/Refractor.component"
APP_SRC="$ART/Standalone/Refractor.app"

# JUCE may also emit artefacts without the Release/ subdir depending on generator.
if [[ ! -d "$VST3_SRC" && -d "build/ChainReaction_artefacts/VST3/Refractor.vst3" ]]; then
  ART="build/ChainReaction_artefacts"
  VST3_SRC="$ART/VST3/Refractor.vst3"
  AU_SRC="$ART/AU/Refractor.component"
  APP_SRC="$ART/Standalone/Refractor.app"
fi

missing=0
[[ -d "$VST3_SRC" ]] || { red "Missing VST3: $VST3_SRC"; missing=1; }
[[ -d "$APP_SRC"  ]] || { red "Missing Standalone: $APP_SRC"; missing=1; }
# AU is expected on macOS with Xcode; warn but do not fail hard if the SDK lacks it.
if [[ ! -d "$AU_SRC" ]]; then
  red "AU component not found at: $AU_SRC"
  echo "  (VST3 + Standalone may still be usable in Ableton.)"
fi
[[ "$missing" -eq 0 ]] || exit 1

# Verify architectures when lipo is available.
if command -v lipo >/dev/null 2>&1; then
  BIN="$VST3_SRC/Contents/MacOS/Refractor"
  if [[ -f "$BIN" ]]; then
    echo
    bold "VST3 architectures:"
    lipo -info "$BIN" || true
  fi
fi

VST3_DST="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DST="$HOME/Library/Audio/Plug-Ins/Components"

if [[ "$SKIP_INSTALL" != "1" ]]; then
  bold "Installing into user Plug-Ins folders..."
  mkdir -p "$VST3_DST" "$AU_DST"
  rm -rf "$VST3_DST/Refractor.vst3" "$VST3_DST/Chain Reaction.vst3"
  cp -R "$VST3_SRC" "$VST3_DST/"
  if [[ -d "$AU_SRC" ]]; then
    rm -rf "$AU_DST/Refractor.component" "$AU_DST/Chain Reaction.component"
    cp -R "$AU_SRC" "$AU_DST/"
  fi
  mkdir -p "$HOME/Applications"
  rm -rf "$HOME/Applications/Refractor.app" "$HOME/Applications/Chain Reaction.app"
  cp -R "$APP_SRC" "$HOME/Applications/" 2>/dev/null || true
fi

echo
green "Build complete."
echo
bold "Artefacts (build tree):"
echo "  VST3:       $VST3_SRC"
[[ -d "$AU_SRC" ]] && echo "  AU:         $AU_SRC"
echo "  Standalone: $APP_SRC"
echo
if [[ "$SKIP_INSTALL" != "1" ]]; then
  bold "Installed for Ableton:"
  echo "  $VST3_DST/Refractor.vst3"
  [[ -d "$AU_DST/Refractor.component" ]] && echo "  $AU_DST/Refractor.component"
  [[ -d "$HOME/Applications/Refractor.app" ]] && echo "  $HOME/Applications/Refractor.app"
  echo
  bold "Ableton Live:"
  echo "  1. Quit Live if it is open"
  echo "  2. Re-open Live (or Preferences -> Plug-Ins -> Rescan)"
  echo "  3. Find Instruments -> Plug-Ins -> Refractor (or AU Instruments)"
  echo "  4. Drop on a MIDI track; press transport - it follows project tempo"
fi
