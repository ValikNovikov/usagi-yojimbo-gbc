#!/bin/sh
set -eu
cd "$(dirname "$0")"
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
core='reference/tools/mos6502/mos6502.c reference/reconstructed/tests/cpu6502.c'
game='actor.c actor_step.c actor_frame.c combat.c actor_command.c stats.c encounter.c game_random.c battle.c actor_spawn.c'
run(){ name=$1; shift; cc -std=c99 -Wall -Wextra -Werror "$@" -o "$D/$name"; "$D/$name"; }
run smooth test_smooth.c
run mood $game test_mood.c $core
run hud -Wno-unknown-pragmas -Itests/hud_mock hud.c hud_raster.c test_hud.c $game
run talk -Wno-unknown-pragmas -Itests/hud_mock talk_ui.c dialogue.c test_talk_ui.c
run sprite_budget -Wno-unknown-pragmas -Itests/sprite_mock sprite_render.c test_sprite_budget.c
run actor_render -Wno-unknown-pragmas -Itests/sprite_mock battle_render.c portrait.c portrait_alt.c actor_spawn.c area_assets.c terrain.c area_banks/area_*.c area_banks/graphics_*.c test_actor_render.c
cc -std=c99 -Wall -Wextra -Werror $game player_action.c test_player_action.c $core -o "$D/player_action"
"$D/player_action" reference/vice-initial.ram
cc -std=c99 -Wall -Wextra -Werror $game test_bow.c $core -o "$D/bow"
"$D/bow" reference/vice-initial.ram
