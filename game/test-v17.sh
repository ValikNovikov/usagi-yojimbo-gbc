#!/bin/sh
set -eu
cd "$(dirname "$0")"
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
core='reference/tools/mos6502/mos6502.c reference/reconstructed/tests/cpu6502.c'
game='actor.c actor_step.c actor_frame.c combat.c actor_command.c stats.c encounter.c game_random.c battle.c actor_spawn.c'
cc -std=c99 -Wall -Wextra -Werror $game player_action.c world.c terrain.c area_assets.c area_banks/area_*.c area_banks/graphics_*.c test_combat_v17.c $core -o "$D/combat_v17"
"$D/combat_v17"
