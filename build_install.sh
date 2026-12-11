#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Build SoundPlant (full firmware + resources) and install it on an attached FM-1 over USB-MIDI.
#   ./build_install.sh [--release X.Y.Z] [--port NAME] [--classic] [--no-resources] [--no-build] [--ask]
set -e
case $0 in */*) cd -- "${0%/*}";; esac

usage() {
    cat <<'EOF'
Usage: ./build_install.sh [options] [extra ./build.sh flags...]

Builds the full SoundPlant firmware package (.fwsc + resources) and installs it
onto an attached M-VAVE FM-1 over USB-MIDI via base/tools/fm1_install.py.

Options:
  --release VER   Build and install release package soundplant-VER.fwsc (default: dev soundplant.fwsc)
  --port NAME     Only use the MIDI port matching NAME (default: auto-detect any attached FM-1)
  --classic       Disable fast sector-diff install protocol
  --force         Install a package without the Felucca loader marker
  --no-resources  Skip writing the resource region after the firmware update
  --no-build      Skip building and install the existing .fwsc package directly
  --ask           Prompt for confirmation before flashing (default: auto-confirm with --yes)
  -h, --help      Show this help message

Environment:
  PYTHON          Python with Pillow for build.sh (auto-detected if unset)
  INSTALL_PYTHON  Python with mido + python-rtmidi (falls back to uv if available)
  AC79_SDK        JieLi AC79 SDK checkout (default: ~/fw-AC79_AIoT_SDK)
  JIELI_TOOLCHAIN JieLi Linux toolchain (default: ~/.jieli/toolchain)
EOF
}

RELEASE=""
NO_BUILD=0
AUTO_YES=1
BUILD_ARGS=""
INSTALL_PORT=""
INSTALL_CLASSIC=0
INSTALL_FORCE=0
INSTALL_NORES=0

while [ $# -gt 0 ]; do
    case "$1" in
        -h|--help)
            usage
            exit 0
            ;;
        --release)
            [ $# -ge 2 ] || { echo "build_install.sh: --release requires a version (e.g. 2.0.0)" >&2; exit 2; }
            RELEASE="$2"
            shift 2
            ;;
        --port)
            [ $# -ge 2 ] || { echo "build_install.sh: --port requires a port name" >&2; exit 2; }
            INSTALL_PORT="$2"
            shift 2
            ;;
        --classic)
            INSTALL_CLASSIC=1
            shift
            ;;
        --force)
            INSTALL_FORCE=1
            shift
            ;;
        --no-resources)
            INSTALL_NORES=1
            shift
            ;;
        --no-build)
            NO_BUILD=1
            shift
            ;;
        --ask)
            AUTO_YES=0
            shift
            ;;
        *)
            BUILD_ARGS="$BUILD_ARGS $1"
            shift
            ;;
    esac
done

# 1. Pick a Python with Pillow for ./build.sh
find_build_python() {
    if [ -n "${PYTHON:-}" ]; then
        echo "$PYTHON"
        return 0
    fi
    for cand in python3 "$HOME/.pyenv/shims/python3" /opt/homebrew/bin/python3 /usr/local/bin/python3; do
        if command -v "$cand" >/dev/null 2>&1 && "$cand" -c 'import PIL' 2>/dev/null; then
            echo "$cand"
            return 0
        fi
    done
    return 1
}

# 2. Resolve or auto-fetch AC79 SDK (only the 3 pinned files needed for .fwsc packaging)
ensure_ac79_sdk() {
    for cand in "${AC79_SDK:-}" "$PWD/base/.toolchain/ac79-sdk" "$HOME/fw-AC79_AIoT_SDK"; do
        [ -n "$cand" ] || continue
        if [ -f "$cand/cpu/wl82/tools/uboot.boot" ] && [ -f "$cand/cpu/wl82/tools/cfg_tool.bin" ] && [ -f "$cand/cpu/wl82/tools/cfg/eq_cfg_hw.bin" ]; then
            echo "$cand"
            return 0
        fi
    done
    if [ -x "$PWD/base/tools/setup_toolchain.sh" ]; then
        echo "==> Fetching pinned AC79 SDK boot files into base/.toolchain/ac79-sdk..." >&2
        "$PWD/base/tools/setup_toolchain.sh" --only ac79-sdk >&2
        if [ -f "$PWD/base/.toolchain/ac79-sdk/cpu/wl82/tools/uboot.boot" ]; then
            echo "$PWD/base/.toolchain/ac79-sdk"
            return 0
        fi
    fi
    return 1
}

# 3. Build the full firmware (.fwsc + -res.bin)
if [ "$NO_BUILD" -eq 0 ]; then
    BUILD_PY=$(find_build_python) || {
        echo "build_install.sh: no Python with Pillow found (pip install Pillow or set PYTHON=/path/to/python3)" >&2
        exit 1
    }
    AC79_SDK=$(ensure_ac79_sdk) || {
        echo "build_install.sh: could not locate or fetch AC79_SDK (set AC79_SDK=/path/to/ac79-sdk)" >&2
        exit 1
    }
    export PYTHON="$BUILD_PY" AC79_SDK

    echo "==> Building SoundPlant firmware..."
    if [ -n "$RELEASE" ]; then
        # shellcheck disable=SC2086
        ./build.sh --release "$RELEASE" $BUILD_ARGS
    else
        # shellcheck disable=SC2086
        ./build.sh $BUILD_ARGS
    fi
fi

# 3. Locate the built package
if [ -n "$RELEASE" ]; then
    PKG="app/build/soundplant-${RELEASE}.fwsc"
else
    PKG="app/build/soundplant.fwsc"
fi
[ -f "$PKG" ] || { echo "build_install.sh: package not found: $PKG" >&2; exit 1; }

# 4. Run base/tools/fm1_install.py using a Python with mido + python-rtmidi (or uv)
run_installer() {
    if [ -n "${INSTALL_PYTHON:-}" ]; then
        exec "$INSTALL_PYTHON" base/tools/fm1_install.py "$@"
    fi
    for cand in "${PYTHON:-}" python3 "$HOME/.pyenv/shims/python3" /opt/homebrew/bin/python3; do
        [ -n "$cand" ] || continue
        if command -v "$cand" >/dev/null 2>&1 && "$cand" -c 'import mido, rtmidi' 2>/dev/null; then
            exec "$cand" base/tools/fm1_install.py "$@"
        fi
    done
    UV_BIN=""
    if command -v uv >/dev/null 2>&1; then
        UV_BIN="$(command -v uv)"
    elif [ -x "$HOME/.local/bin/uv" ]; then
        UV_BIN="$HOME/.local/bin/uv"
    fi
    if [ -n "$UV_BIN" ]; then
        exec "$UV_BIN" run --with mido --with python-rtmidi python3 base/tools/fm1_install.py "$@"
    fi
    echo "build_install.sh: need mido and python-rtmidi (pip install mido python-rtmidi, or install uv)" >&2
    exit 1
}

set -- "$PKG"
[ "$AUTO_YES" -eq 1 ] && set -- "$@" --yes
[ -n "$INSTALL_PORT" ] && set -- "$@" --port "$INSTALL_PORT"
[ "$INSTALL_CLASSIC" -eq 1 ] && set -- "$@" --classic
[ "$INSTALL_FORCE" -eq 1 ] && set -- "$@" --force
[ "$INSTALL_NORES" -eq 1 ] && set -- "$@" --no-resources

echo "==> Installing $PKG on attached FM-1..."
run_installer "$@"
