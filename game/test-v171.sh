#!/bin/sh
set -eu
cd "$(dirname "$0")"
./test-restored.sh
./test-v15.sh
./test-v16.sh
./test-v17.sh
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
cc -std=c99 -Wall -Wextra -Werror combat.c encounter.c test_v171_hit.c -o "$D/hit"
"$D/hit"
