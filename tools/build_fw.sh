#!/bin/sh
# Build the device package that tools/publish_fw.sh publishes.
#
#   tools/build_fw.sh [--release X.Y]
#
# Two checkouts outside this repository are needed, and build.py has no default for either when it packages the image
# (it does have one for the Bluetooth sources, which is why a bare build.py gets far enough to fail at the package):
#
#   AC79_SDK         the JieLi AC79 SDK (its cpu/wl82 SPL, cfg_tool and libraries)
#   JIELI_TOOLCHAIN  JieLi's Linux clang for pi32v2 (base/tools/get_toolchain.sh fetches it)
#
# Both are looked for where this host keeps them - ~/fw-AC79_AIoT_SDK and ~/.jieli/toolchain - and either may be
# overridden in the environment. The browser emulator and the host simulator need neither: tools/dev.sh.
set -e
cd "$(dirname "$0")/.."
: "${AC79_SDK:=$HOME/fw-AC79_AIoT_SDK}"
: "${JIELI_TOOLCHAIN:=$HOME/.jieli/toolchain}"
export AC79_SDK JIELI_TOOLCHAIN
[ -d "$AC79_SDK/cpu/wl82/tools" ] || {
    echo "build_fw: no AC79 SDK at $AC79_SDK (set AC79_SDK to a JieLi AC79 SDK checkout)" >&2
    exit 2
}
[ -d "$JIELI_TOOLCHAIN/pi32v2" ] || {
    echo "build_fw: no JieLi toolchain at $JIELI_TOOLCHAIN (base/tools/get_toolchain.sh; set JIELI_TOOLCHAIN)" >&2
    exit 2
}
exec python3 base/tools/build.py app "$@"
