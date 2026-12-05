#!/bin/sh
# Builds and runs every host-side renderer test.
# Usage: tests/run_host_tests.sh [--no-sanitizers]
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

strict="-std=c99 -Wall -Wextra -Werror -pedantic"
src="$root/src/renderer/renderer.c"

echo "== basic renderer tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_renderer.c" "$src" -o "$tmp/basic"
"$tmp/basic"

echo "== exhaustive renderer tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_renderer_exhaustive.c" "$src" -o "$tmp/exhaustive"
"$tmp/exhaustive"

echo "== memory contract"
sh "$root/tests/check_memory.sh"

if [ "${1:-}" != "--no-sanitizers" ]; then
    echo "== exhaustive tests under ASan + UBSan"
    cc -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
        -I"$root/src" "$root/tests/test_renderer.c" "$src" -o "$tmp/basic-san"
    "$tmp/basic-san"
    cc -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
        -I"$root/src" "$root/tests/test_renderer_exhaustive.c" "$src" -o "$tmp/exhaustive-san"
    "$tmp/exhaustive-san"
fi

echo "all host tests passed"
