#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/test
flags=(-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -Isrc)
gcc "${flags[@]}" -std=c11 -c src/engine.c -o build/test/engine.o
gcc "${flags[@]}" -std=c11 -c src/platform.c -o build/test/platform.o
g++ "${flags[@]}" -std=c++17 -Ivendor/sample-sdk tests/plugin_test.cpp build/test/engine.o build/test/platform.o -lm -o build/test/plugin-test
ASAN_OPTIONS=detect_leaks=0 build/test/plugin-test
gcc "${flags[@]}" -std=c11 tests/engine_regression.c build/test/engine.o build/test/platform.o -lm -o build/test/engine-regression
ASAN_OPTIONS=detect_leaks=0 build/test/engine-regression
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc -Ivendor/sample-sdk tests/load_test.cpp -ldl -o build/test/load-test
build/test/load-test
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc tests/instrument_test.cpp -ldl -o build/test/instrument-test
build/test/instrument-test

g++ -std=c++17 -O2 -Wall -Wextra -Werror -Isrc tests/zero_input_test.cpp -ldl -o build/test/zero-input-test
build/test/zero-input-test
