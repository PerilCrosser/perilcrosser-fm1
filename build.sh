#!/bin/sh
# CI entry point: the shared FM-1 builder calls ./build.sh; the real entry is tools/build_fw.sh.
exec tools/build_fw.sh "$@"
