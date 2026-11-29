# Mac Studio — same workflow as Grass Lab

Chain Reaction is a JUCE **VST3 + Standalone** (+ AU) plug-in, built the same way as [Grass Lab](https://origin.cursor.com/git/kirk-johnson/grass-lab) on **Kirk’s Mac Studio**. Ableton needs a **native macOS** binary — not a Linux cloud Standalone.

Grass Lab lives at `~/Vibes/grass-lab`. Put this repo next to it.

---

## 1. Clone next to Grass Lab

On the Mac Studio Terminal (or a Cursor chat already attached to that machine / My Machines worker).

### Install Origin CLI (required — Mac Studio may not have it yet)

If `zsh: command not found: origin`, install it **before** auth/clone:

```bash
curl -fsSL https://downloads.cursor.com/origin/install.sh | sh
echo 'export PATH="$HOME/.local/bin:$PATH"' >> ~/.zshrc
source ~/.zshrc
which origin && origin --version
```

### Fix Origin auth (if clone says token not accepted)

Stale `CURSOR_AUTH_TOKEN` / Keychain passwords override a good login. Reset, then clone:

```bash
# Drop ambient / expired tokens that steal priority from login
unset CURSOR_AUTH_TOKEN CURSOR_API_KEY

# Clear stored Origin session + reinstall git helper
origin auth logout 2>/dev/null || true
origin auth login          # browser → your Cursor account
origin auth setup-git
origin auth status         # should show YOUR email, Token: valid

mkdir -p ~/Vibes && cd ~/Vibes
origin repo clone kirk-johnson/tmp-cf09ddda9be01248 chain-reaction
# or:
# git clone --recurse-submodules \
#   https://origin.cursor.com/kirk-johnson/tmp-cf09ddda9be01248.git \
#   chain-reaction

cd ~/Vibes/chain-reaction
```

Do **not** type your Cursor account password into the git Username/Password prompt. If git still asks:

| Field | Value |
|--------|--------|
| Username | `x-access-token` |
| Password | output of `origin auth token` (after a successful login) |

Optional: clear a bad Keychain entry — Keychain Access → search `origin.cursor.com` → delete internet password entries, then retry.

If the clone already exists without JUCE:

```bash
git submodule update --init --recursive
```

Requirements (same as Grass Lab): **Xcode** or **CLT** (`xcode-select --install`), and **CMake** (`brew install cmake`).

---

## 2. Build — Grass Lab–style commands

Grass Lab’s README uses:

```bash
git submodule update --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target GrassLab_Standalone --parallel
cmake --build build --target GrassLab_VST3 --parallel
```

Chain Reaction mirrors that exactly (targets `ChainReaction_*`):

```bash
cd ~/Vibes/chain-reaction
git submodule update --init --recursive
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target ChainReaction_Standalone --parallel
cmake --build build --target ChainReaction_VST3 --parallel
# optional AU for Ableton AU Instruments:
cmake --build build --target ChainReaction_AU --parallel
```

Artefacts land under:

```
build/ChainReaction_artefacts/Release/
  Standalone/Chain Reaction.app
  VST3/Chain Reaction.vst3
  AU/Chain Reaction.component
```

### One-command shortcut (build + install)

```bash
./scripts/build-macos.sh
```

Same as the manual targets, then copies into the user Plug-Ins folders (Grass Lab’s README says “scan the built `.vst3` **or** copy into your VST3 folder” — this script does the copy):

| What | Path |
|------|------|
| VST3 | `~/Library/Audio/Plug-Ins/VST3/Chain Reaction.vst3` |
| AU | `~/Library/Audio/Plug-Ins/Components/Chain Reaction.component` |
| Standalone | `~/Applications/Chain Reaction.app` |

Default is **native arm64 only** (same spirit as Grass Lab). Universal is optional:

```bash
ARCHS="arm64;x86_64" ./scripts/build-macos.sh
```

Build without installing:

```bash
SKIP_INSTALL=1 ./scripts/build-macos.sh
```

### If CMake says `cc is broken` / `tapi error: malformed file`

This is **not** Chain Reaction vs Grass Lab source — it is the Mac toolchain.

Your log shows linking against:

`/Library/Developer/CommandLineTools/SDKs/MacOSX27.0.sdk`

That CLT SDK is incompatible with the shipped `ld` (`unknown architecture arm64e.x1`). Grass Lab almost certainly built when **full Xcode** was selected, or before this SDK landed.

Check:

```bash
xcode-select -p
xcrun --show-sdk-path
ls /Applications/Xcode.app 2>/dev/null
```

**Fix A (recommended — same as a normal Ableton plugin build):**

```bash
# Install Xcode from the App Store if missing, open it once, then:
sudo xcode-select -s /Applications/Xcode.app/Contents/Developer
sudo xcodebuild -license accept
xcrun --show-sdk-path   # should be under Xcode.app, not CommandLineTools

cd ~/Vibes/chain-reaction
git pull
rm -rf build
./scripts/build-macos.sh
```

**Fix B — reinstall Command Line Tools:**

```bash
sudo rm -rf /Library/Developer/CommandLineTools
xcode-select --install
# after installer finishes:
cd ~/Vibes/chain-reaction && rm -rf build && ./scripts/build-macos.sh
```

Until `xcrun --show-sdk-path` no longer points at a broken `MacOSX27.0.sdk` under CommandLineTools, **no** JUCE project (including a fresh Grass Lab rebuild) will configure cleanly.

If you used the Grass Lab–style cmake targets and want a manual install (parity with “copy into your VST3 folder”):

```bash
mkdir -p ~/Library/Audio/Plug-Ins/VST3 ~/Library/Audio/Plug-Ins/Components ~/Applications
cp -R "build/ChainReaction_artefacts/Release/VST3/Chain Reaction.vst3" \
  ~/Library/Audio/Plug-Ins/VST3/
cp -R "build/ChainReaction_artefacts/Release/AU/Chain Reaction.component" \
  ~/Library/Audio/Plug-Ins/Components/ 2>/dev/null || true
cp -R "build/ChainReaction_artefacts/Release/Standalone/Chain Reaction.app" \
  ~/Applications/
```

---

## 3. Ableton Live (same as Grass Lab)

Grass Lab: *Scan the built `Grass Lab.vst3` (or copy into your VST3 folder), then load **Grass Lab** on a MIDI track.*

Chain Reaction:

1. Quit Live if it is open (or **Preferences → Plug-Ins → Rescan**)
2. Find **Instruments → Plug-Ins → Chain Reaction** (VST3) or **AU Instruments → Chain Reaction**
3. Drop onto a **MIDI** track
4. Press Live’s transport — tempo follows the project

Standalone smoke check (no Ableton): open `~/Applications/Chain Reaction.app` or the artefact under `build/ChainReaction_artefacts/Release/Standalone/`.

---

## 4. Cursor agents on the Mac (not this Linux cloud chat)

Grass Lab builds work because the project is open on the **Mac Studio self-hosted worker** (`~/Vibes/grass-lab`, My Machines).

This Linux cloud agent **cannot** place Tasks on that worker. To get agents building Chain Reaction the same way:

1. On Kirk’s Mac Studio, open Cursor → **My Machines** → the grass-lab / Mac Studio worker
2. Open or clone `~/Vibes/chain-reaction` in that chat
3. Ask the agent to run `./scripts/build-macos.sh` (or the Grass Lab–style cmake targets above)

Then Ableton on that same Mac sees the installed VST3 immediately after rescan.
