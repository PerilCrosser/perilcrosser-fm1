#!/bin/sh
# Build PerilCrosser for the browser and publish it to the dev server, then print the URL to open.
#   tools/dev.sh          the browser emulator (the usual loop: change code, run this, reload the page)
#   tools/dev.sh --host   the host simulator and its tests instead
set -e
cd "$(dirname "$0")/.."
if [ "${1:-}" = "--host" ]; then
    shift
    # the suite and its checkers live in tests/run.sh - one definition of "the suite passes", which the CI job
    # (.github/workflows/host-tests.yml) runs unchanged. The developer loop alone publishes the shots, where the
    # browser can open them: https://emu.perilcrosser.com/shots/. This must stay above the EMSDK PATH mutation
    # below: the host build is plain cc, and the dev loop must build with the same toolchain CI does.
    exec env PUBLISH_SHOTS=1 sh tests/run.sh "$@"
fi
EMSDK="${EMSDK:-$HOME/emsdk}"
if [ -d "$EMSDK/upstream/emscripten" ]; then
    PATH="$EMSDK/upstream/emscripten:$EMSDK/upstream/bin:$EMSDK/node/$(ls "$EMSDK/node" 2>/dev/null | head -1)/bin:$PATH"
    export EMSDK PATH
fi
python3 base/tools/build.py app --web
mkdir -p "$HOME/emu-web"
cp -f app/build/emu/app.wasm app/build/emu/index.html app/build/emu/worklet.js "$HOME/emu-web/" 2>/dev/null || true
echo "open: https://emu.perilcrosser.com/   (built and published; reload the page)"
