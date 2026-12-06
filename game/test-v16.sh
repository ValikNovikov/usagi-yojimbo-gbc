#!/bin/sh
set -eu
cd "$(dirname "$0")"
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
core='reference/tools/mos6502/mos6502.c reference/reconstructed/tests/cpu6502.c'
game='actor.c actor_step.c actor_frame.c combat.c actor_command.c stats.c encounter.c game_random.c battle.c actor_spawn.c'
assets='area_assets.c terrain.c'
run(){ name=$1; shift; cc -std=c99 -Wall -Wextra -Werror "$@" -o "$D/$name"; "$D/$name"; }
# Regenerate fixtures in a temp directory and compare byte-for-byte; never
# replace the committed reference with output of the port under test.
if [ "${USAGI_CHECK_FIXTURE_GENERATION:-1}" = 1 ]; then
    cc -std=c99 -Wall -Wextra -Werror tools/extract_world_v16.c $core -o "$D/extractor"
    mkdir "$D/areas"
    "$D/extractor" reference/vice-initial.ram "$D/areas"
    for f in reference/generated-world-v16/*.bin; do cmp "$f" "$D/areas/${f##*/}"; done
fi
run world $game world.c $assets area_banks/area_*.c area_banks/graphics_*.c test_world_original_v16.c $core
run terrain $assets area_banks/area_*.c area_banks/graphics_*.c test_terrain_original_v16.c $core
run view $game world.c $assets area_banks/area_*.c area_banks/graphics_*.c test_view_v16.c
run render -Wno-unknown-pragmas -Itests/world_mock world_render.c $assets area_banks/area_*.c area_banks/graphics_*.c test_world_render_v16.c
