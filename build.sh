#!/usr/bin/env bash
set -euo pipefail

cmake -B build && cmake --build build
ctest --test-dir build --output-on-failure
./build/services/replayer/replayer services/replayer/data/itch/01302020.NASDAQ_ITCH50
