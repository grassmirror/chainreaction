#!/usr/bin/env bash
# One-command macOS build + install for Chain Reaction (VST3 / AU / Standalone).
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

# Prefer full Xcode over Command Line Tools. CLT's MacOSX27.0.sdk currently
# breaks linking with: tapi error / unknown architecture arm64e.x1
# (Grass Lab builds that used Xcode.app never hit this.)
if [[ -z "${DEVELOPER_DIR:-}" && -d /Applications/Xcode.app/Contents/Developer ]]; then
  export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
  bold "Using full Xcode: $DEVELOPER_DIR"
elif [[ "$(xcode-select -p 2>/dev/null)" == *CommandLineTools* ]]; then
  red "Active toolchain is Command Line Tools only:"
  echo "  $(xcode-select -p)"
  echo "  SDK: $(xcrun --show-sdk-path 2>/dev/null || echo unknown)"
  echo
  echo "MacOSX27 CLT SDKs often fail JUCE/CMake with a tapi/linker error."
  echo "Fix (pick one), then re-run this script:"
  echo
  echo "  A) Install Xcode from the App Store, open it once, then:"
  echo "       sudo xcode-select -s /Applications/Xcode.app/Contents/Developer"
  echo "       sudo xcodebuild -license accept"
  echo
  echo "  B) Reinstall CLT:"
  echo "       sudo rm -rf /Library/Developer/CommandLineTools"
  echo "       xcode-select --install"
  echo
  if [[ ! -d /Applications/Xcode.app/Contents/Developer ]]; then
    red "Xcode.app not found — install it before building (same as a normal Ableton plugin toolchain)."
    exit 1
  fi
fi

# Default to the machine's native arch (arm64 on Mac Studio) — Grass Lab style.
if [[ -z "${ARCHS:-}" ]]; then
  ARCHS="$(uname -m)"
  [[ "$ARCHS" == "x86_64" ]] || ARCHS="arm64"
fi
JOBS="${JOBS:-$(sysctl -n hw.ncpu 2>/dev/null || echo 4)}"
SKIP_INSTALL="${SKIP_INSTALL:-0}"

bold "=== Chain Reaction - macOS build ==="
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
VST3_SRC="$ART/VST3/Chain Reaction.vst3"
AU_SRC="$ART/AU/Chain Reaction.component"
APP_SRC="$ART/Standalone/Chain Reaction.app"

# JUCE may also emit artefacts without the Release/ subdir depending on generator.
if [[ ! -d "$VST3_SRC" && -d "build/ChainReaction_artefacts/VST3/Chain Reaction.vst3" ]]; then
  ART="build/ChainReaction_artefacts"
  VST3_SRC="$ART/VST3/Chain Reaction.vst3"
  AU_SRC="$ART/AU/Chain Reaction.component"
  APP_SRC="$ART/Standalone/Chain Reaction.app"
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
  BIN="$VST3_SRC/Contents/MacOS/Chain Reaction"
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
  rm -rf "$VST3_DST/Chain Reaction.vst3"
  cp -R "$VST3_SRC" "$VST3_DST/"
  if [[ -d "$AU_SRC" ]]; then
    rm -rf "$AU_DST/Chain Reaction.component"
    cp -R "$AU_SRC" "$AU_DST/"
  fi
  mkdir -p "$HOME/Applications"
  rm -rf "$HOME/Applications/Chain Reaction.app"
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
  echo "  $VST3_DST/Chain Reaction.vst3"
  [[ -d "$AU_DST/Chain Reaction.component" ]] && echo "  $AU_DST/Chain Reaction.component"
  [[ -d "$HOME/Applications/Chain Reaction.app" ]] && echo "  $HOME/Applications/Chain Reaction.app"
  echo
  bold "Ableton Live:"
  echo "  1. Quit Live if it is open"
  echo "  2. Re-open Live (or Preferences -> Plug-Ins -> Rescan)"
  echo "  3. Find Instruments -> Plug-Ins -> Chain Reaction (or AU Instruments)"
  echo "  4. Drop on a MIDI track; press transport - it follows project tempo"
fi
