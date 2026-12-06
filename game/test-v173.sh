#!/bin/sh
set -eu
cd "$(dirname "$0")"
./test-v171.sh
temp=$(mktemp -d)
trap 'rm -rf "$temp"' EXIT
cc -std=c99 -Wall -Wextra -Werror -Wno-unknown-pragmas -DUSAGI_GBC \
    -Itests/sprite_mock sprite_render.c test_sprite_publish.c -o "$temp/sprite_publish"
"$temp/sprite_publish"
cc -std=c99 -Wall -Wextra -Werror -Wno-unknown-pragmas -Itests/title_mock \
    title.c test_title.c -o "$temp/title"
"$temp/title"
cc -std=c99 -Wall -Wextra -Werror save_checkpoint.c test_save_checkpoint.c -o "$temp/save_checkpoint"
"$temp/save_checkpoint"
