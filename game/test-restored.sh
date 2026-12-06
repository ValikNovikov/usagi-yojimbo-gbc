#!/bin/sh
set -eu
cd "$(dirname "$0")"
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
core='reference/tools/mos6502/mos6502.c reference/reconstructed/tests/cpu6502.c'
run(){ name=$1; shift; cc -std=c99 -Wall -Wextra -Werror "$@" -o "$D/$name"; "$D/$name"; }
run stats stats.c test_stats.c
run actor actor.c test_actor.c
run combat combat.c test_combat.c $core
run step actor_step.c test_actor_step.c $core
run frame actor.c actor_step.c actor_frame.c test_actor_frame.c $core
run replay test_replay.c
run command actor.c actor_step.c actor_frame.c combat.c actor_command.c test_actor_command.c $core
run live actor.c actor_step.c actor_frame.c combat.c actor_command.c test_live.c

run encounter encounter.c combat.c test_encounter.c $core
run battle actor.c actor_step.c actor_frame.c combat.c actor_command.c stats.c encounter.c game_random.c battle.c actor_spawn.c test_battle.c
run random game_random.c test_random.c $core
run dialogue dialogue.c test_dialogue.c $core
run world_live actor.c actor_step.c actor_frame.c combat.c actor_command.c stats.c encounter.c game_random.c battle.c actor_spawn.c world.c terrain.c area_assets.c area_banks/*.c test_world_live.c

run audio audio_stream.c area_banks/audio_*.c test_audio.c




run column_read area_assets.c area_banks/area_*.c area_banks/graphics_*.c test_column_read.c

run variant_pieces test_variant_pieces.c $core
