#!/bin/sh
set -eu
cd "$(dirname "$0")"
# Refuse partial patches before the linker can produce an incomplete ROM.
for id in 00 01 02 03 04 05 06 07 08 09 10 11 12 13 14 15 16 17; do
    test -s "area_banks/area_$id.c" || { echo "Missing area_banks/area_$id.c" >&2; exit 1; }
done
for id in 29 30 31 32 33 34 35 36 37 38 39 40 41 42 43 44 45 46 47 48; do
    test -s "area_banks/audio_$id.c" || { echo "Missing area_banks/audio_$id.c" >&2; exit 1; }
done
for id in 0 1 2 3 4 extra; do
    test -s "area_banks/graphics_$id.c" || { echo "Missing area_banks/graphics_$id.c" >&2; exit 1; }
done
output_dir=${GBDK_OUTPUT_DIR:-.}
rom_name=${GBDK_ROM_NAME:-usagi-v20.gbc}
mkdir -p "$output_dir"
stage=$(mktemp -d "$output_dir/.usagi-build.XXXXXX")
trap 'rm -rf "$stage"' EXIT
trap 'exit 1' HUP INT TERM
lcc=${GBDK_LCC:-$HOME/toolchains/gbdk/bin/lcc}
romusage=${GBDK_ROMUSAGE:-$(dirname "$lcc")/romusage}
set -- -Wl-j -Wl-m
if [ "${USAGI_MUTED_PALETTE:-0}" = 1 ]; then
    set -- "$@" -DUSAGI_MUTED_PALETTE
fi
# Fixed bank: interrupts, manual ROM banking and small shared helpers.
# Switchable banks 1 map renderer, 2
# sprite renderer/data, 3 dialogue, 4 battle scripts/code, 5 audio queue producer,
# 6 player scripts, 7 world simulation and actor spawn. MBC5, 1 MiB ROM;
# 8..25 areas, 26..28 sprites, 29..48 audio, 49 title, 50 pause/SRAM,
# 51..55 additional graphics, 56 foreground scene.
# Historical frame-exact gameplay tests can bypass the title only when explicitly requested.
if [ "${USAGI_DIRECT_BOOT:-0}" = 1 ]; then
    set -- "$@" -DUSAGI_DIRECT_BOOT
    title_source=""
else
    title_source="title.c"
fi
"$lcc" "$@" -DUSAGI_GBC -Wm-yC -Wm-ynUSAGISCENE -Wm-yt0x1B -Wm-ya1 -Wm-yo64 -o "$stage/$rom_name" scene.c pause_overlay.c save_checkpoint.c checkpoint_sram.c stack_watermark.c audio.c audio_timer.c audio_stream.c sprite_render.c actor.c stats.c hud.c hud_raster.c combat.c actor_step.c actor_frame.c actor_command.c encounter.c game_random.c battle.c battle_render.c portrait.c portrait_alt.c dialogue.c talk_ui.c world.c world_render.c terrain.c player_action.c player_action_render.c area_assets.c actor_spawn.c $title_source area_banks/*.c
# SDCC can link successfully even when fixed-bank areas extend into ROMX.
stem=${rom_name%.*}
test -s "$stage/$stem.map"
"$romusage" "$stage/$stem.map" -q -R -E
mv "$stage/$stem.map" "$stage/$stem.noi" "$output_dir/"
mv "$stage/$rom_name" "$output_dir/$rom_name"
