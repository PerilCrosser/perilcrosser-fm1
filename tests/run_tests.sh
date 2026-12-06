#!/bin/sh
# CI entry point: the shared builder calls tests/run_tests.sh; the suite definition is tests/run.sh.
exec sh tests/run.sh "$@"
