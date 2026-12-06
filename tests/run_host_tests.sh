#!/bin/sh
# Builds and runs every host-side renderer test.
# Usage: tests/run_host_tests.sh [--no-sanitizers]
set -eu

root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

strict="-std=c99 -Wall -Wextra -Werror -pedantic"
src="$root/src/renderer/renderer.c"
world_src="$root/src/world/map.c $root/src/world/collision.c"
raycaster_src="$root/src/renderer/renderer.c $root/src/renderer/raycaster.c $root/src/renderer/sprites.c $root/src/renderer/palette.c $root/src/world/objects.c $world_src"
object_src="$raycaster_src"
gameplay_src="$root/src/gameplay/gameplay.c $root/src/world/objects.c $root/src/world/map.c $root/src/world/collision.c"

echo "== basic renderer tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_renderer.c" "$src" -o "$tmp/basic"
"$tmp/basic"

echo "== scaler tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_scaler.c" "$root/src/platform/scaler.c" -o "$tmp/scaler"
"$tmp/scaler"

echo "== math lookup-table tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_math_tables.c" -o "$tmp/math-tables"
"$tmp/math-tables"

echo "== palette and contrast tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_palette.c" "$root/src/renderer/palette.c" -o "$tmp/palette"
"$tmp/palette"

echo "== map tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_map.c" "$root/src/world/map.c" -o "$tmp/map"
"$tmp/map"

echo "== level tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_levels.c" "$root/src/world/levels.c" "$root/src/world/map.c" -o "$tmp/levels"
"$tmp/levels"

echo "== level selection tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_level_selection.c" "$root/src/gameplay/level_selection.c" "$root/src/world/levels.c" $gameplay_src -o "$tmp/level-selection"
"$tmp/level-selection"

echo "== sprite asset tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_sprites.c" "$root/src/renderer/sprites.c" "$root/src/world/objects.c" $world_src -o "$tmp/sprites"
"$tmp/sprites"

echo "== sprite rendering tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_sprite_render.c" $raycaster_src -o "$tmp/sprite-render"
"$tmp/sprite-render"

echo "== UI tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_ui.c" "$root/src/renderer/ui.c" "$root/src/renderer/renderer.c" -o "$tmp/ui"
"$tmp/ui"

echo "== game session tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_session.c" "$root/src/gameplay/session.c" "$root/src/gameplay/settings.c" "$root/src/gameplay/pacing.c" "$root/src/gameplay/gameplay.c" "$root/src/gameplay/level_selection.c" "$root/src/world/levels.c" "$root/src/renderer/ui.c" $raycaster_src -o "$tmp/session"
"$tmp/session"

echo "== settings tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_settings.c" "$root/src/gameplay/session.c" "$root/src/gameplay/settings.c" "$root/src/gameplay/gameplay.c" "$root/src/gameplay/level_selection.c" "$root/src/world/levels.c" "$root/src/renderer/ui.c" $raycaster_src -o "$tmp/settings"
"$tmp/settings"

echo "== settings AppVar tests"
cc $strict -O2 -I"$root/tests/mocks" -I"$root/src" "$root/tests/test_settings_storage.c" "$root/src/platform/settings_ce.c" "$root/src/gameplay/settings.c" -o "$tmp/settings-storage"
"$tmp/settings-storage"

echo "== campaign scenario"
cc $strict -O2 -I"$root/src" "$root/tests/test_campaign.c" "$root/src/gameplay/session.c" "$root/src/gameplay/settings.c" "$root/src/gameplay/gameplay.c" "$root/src/gameplay/level_selection.c" "$root/src/world/levels.c" "$root/src/renderer/ui.c" $raycaster_src -o "$tmp/campaign"
"$tmp/campaign"

echo "== collision tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_collision.c" $world_src -o "$tmp/collision"
"$tmp/collision"

echo "== exhaustive renderer tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_renderer_exhaustive.c" "$src" -o "$tmp/exhaustive"
"$tmp/exhaustive"

echo "== raycaster tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_raycaster.c" $raycaster_src -o "$tmp/raycaster"
"$tmp/raycaster"

echo "== object tests"
cc $strict -O2 -DZDOOM84_HOST_TEST -I"$root/src" "$root/tests/test_objects.c" "$root/src/main.c" $object_src -o "$tmp/objects"
"$tmp/objects"

echo "== gameplay tests"
cc $strict -O2 -I"$root/src" "$root/tests/test_gameplay.c" $gameplay_src -o "$tmp/gameplay"
"$tmp/gameplay"

echo "== memory contract"
sh "$root/tests/check_memory.sh"

if [ "${1:-}" != "--no-sanitizers" ]; then
    # A real leak verifies runtime support as well as the detect_leaks setting.
    cat > "$tmp/leak-probe.c" <<'EOF'
#include <stdlib.h>
int main(void) { return malloc(17) == NULL; }
EOF
    cc -O0 -fsanitize=address "$tmp/leak-probe.c" -o "$tmp/leak-probe"
    leak_status=unavailable
    set +e
    LSAN_OPTIONS="${LSAN_OPTIONS:+$LSAN_OPTIONS:}exitcode=23" "$tmp/leak-probe" > "$tmp/leak-probe.log" 2>&1
    leak_result=$?
    set -e
    if [ "$leak_result" -eq 23 ] && grep -q 'detected memory leaks' "$tmp/leak-probe.log"; then
        leak_status=available
    fi
    echo "LeakSanitizer: $leak_status (runtime probe)"
    if [ -n "${LEAK_SANITIZER_STATUS_FILE:-}" ]; then
        printf '%s\n' "$leak_status" > "$LEAK_SANITIZER_STATUS_FILE"
    fi
    echo "== exhaustive tests under ASan + UBSan"
    cc -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
        -I"$root/src" "$root/tests/test_renderer.c" "$src" -o "$tmp/basic-san"
    "$tmp/basic-san"
    cc -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
        -I"$root/src" "$root/tests/test_renderer_exhaustive.c" "$src" -o "$tmp/exhaustive-san"
    "$tmp/exhaustive-san"
    cc -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
        -I"$root/src" "$root/tests/test_map.c" "$root/src/world/map.c" -o "$tmp/map-san"
    "$tmp/map-san"
    cc -std=c99 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
        -I"$root/src" "$root/tests/test_collision.c" $world_src -o "$tmp/collision-san"
    "$tmp/collision-san"
else
    leak_status=skipped
    echo "LeakSanitizer: skipped (sanitizers disabled)"
    if [ -n "${LEAK_SANITIZER_STATUS_FILE:-}" ]; then
        printf '%s\n' "$leak_status" > "$LEAK_SANITIZER_STATUS_FILE"
    fi
fi

echo "host tests passed; LeakSanitizer: $leak_status"
