#!/bin/sh
# Host-side memory-contract check for the renderer.
#
# Compiles the renderer on its own and inspects the object file, so a change
# that would grow CE RAM usage (extra static buffers, heap use, a larger
# framebuffer) fails here without needing the CE toolchain.
#
# Contract (see src/README.md):
#   - the only writable static storage is the 96*64 = 6,144 byte framebuffer
#   - no heap allocation
#   - no 320x240 software backbuffer anywhere in src/

set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail=0
expect_bytes=6144

report_fail() {
    echo "FAIL: $1" >&2
    fail=1
}

cc -std=c99 -Os -Wall -Wextra -Werror -pedantic \
    -I"$root/src" -c "$root/src/renderer/renderer.c" -o "$tmp/renderer.o"

# Writable static storage: every data/bss symbol (nm types b B d D), so
# initialised data is counted too.
nm -S "$tmp/renderer.o" | awk '$3 ~ /^[bBdD]$/ { print $2, $4 }' > "$tmp/rw.txt"

symbol_count=$(wc -l < "$tmp/rw.txt" | tr -d ' ')
total=0
while read -r size name; do
    total=$((total + 0x$size))
done < "$tmp/rw.txt"

if [ "$symbol_count" -ne 1 ]; then
    report_fail "renderer has $symbol_count writable static symbols, expected exactly 1:"
    cat "$tmp/rw.txt" >&2
fi

if [ "$total" -ne "$expect_bytes" ]; then
    report_fail "renderer writable static storage is $total bytes, expected $expect_bytes"
fi

if ! grep -q ' logical_buffer$' "$tmp/rw.txt"; then
    report_fail "the single writable symbol is not logical_buffer"
fi

# No heap, no dynamic stack allocation.
if nm -u "$tmp/renderer.o" | grep -E -w 'malloc|calloc|realloc|free|alloca|brk|sbrk|mmap'; then
    report_fail "renderer references a heap allocation symbol"
fi

# Source-level guards over all CE sources.
if grep -R -n -E '\b(malloc|calloc|realloc|free|alloca)\s*\(' "$root/src" \
    --include='*.c' --include='*.h'; then
    report_fail "heap allocation found in src/"
fi

if grep -R -n -E '76800|320[[:space:]]*\*[[:space:]]*240|240[[:space:]]*\*[[:space:]]*320' \
    "$root/src" --include='*.c' --include='*.h'; then
    report_fail "320x240 buffer size found in src/ (no software backbuffer allowed)"
fi

# The platform layer must not own any frame storage.
if grep -n -E '^[[:space:]]*(static[[:space:]]+)?(const[[:space:]]+)?(u?int8_t|unsigned char|char)[[:space:]]+[A-Za-z_][A-Za-z0-9_]*\[' \
    "$root/src/platform/ce_platform.c"; then
    report_fail "platform layer declares a static/global array"
fi

# The framebuffer accessor must stay read-only.
if ! grep -q 'const uint8_t \*renderer_framebuffer(void);' "$root/src/renderer/renderer.h"; then
    report_fail "renderer_framebuffer() no longer returns const uint8_t *"
fi

# Logical resolution constants must stay 96x64.
for pair in 'ZDOOM84_LOGICAL_WIDTH 96' 'ZDOOM84_LOGICAL_HEIGHT 64'; do
    if ! grep -q "#define $pair\$" "$root/src/platform/ce_platform.h"; then
        report_fail "expected '#define $pair' in ce_platform.h"
    fi
done

if [ "$fail" -ne 0 ]; then
    exit 1
fi

echo "renderer memory contract holds: $total bytes writable static (logical_buffer), no heap"

# The performance branch intentionally adds bounded RAM-resident ray math
# tables. Keep their footprint explicit so they cannot silently become frame-sized.
cc -std=c99 -Os -Wall -Wextra -Werror -pedantic \
    -I"$root/src" -c "$root/src/renderer/raycaster.c" -o "$tmp/raycaster.o"
nm -S "$tmp/raycaster.o" | awk '$3 ~ /^[bBdD]$/ { print $2, $4 }' > "$tmp/ray-rw.txt"
ray_total=0
while read -r size name; do
    ray_total=$((ray_total + 0x$size))
done < "$tmp/ray-rw.txt"

if [ "$ray_total" -ne 4801 ]; then
    report_fail "raycaster RAM tables changed size: $ray_total bytes (expected 4801)"
fi

echo "raycaster RAM contract holds: $ray_total bytes (column depth, rays, reciprocals)"

if [ "$fail" -ne 0 ]; then
    exit 1
fi
