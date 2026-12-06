#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

CC="${CC:-clang}"
TESTDIR=$(mktemp -d)

trap 'rm -rf "$TESTDIR"' EXIT

FLAGS=(-std=c99 -Wall -Wextra -Werror
       -fsanitize=address,undefined
       -fno-sanitize-recover=all)

echo "===== FRAME PHASE SCHEDULER ====="

"$CC" "${FLAGS[@]}" \
    examples/frame-phase/test_smooth.c \
    -o "$TESTDIR/test_smooth"

"$TESTDIR/test_smooth"

echo "===== PAUSE STATE MACHINE ====="

"$CC" "${FLAGS[@]}" \
    examples/pause-state/pause_menu.c \
    examples/pause-state/test_pause_menu.c \
    -o "$TESTDIR/test_pause"

"$TESTDIR/test_pause"

echo "===== CHECKPOINT STORAGE ====="

"$CC" "${FLAGS[@]}" \
    examples/checkpoint-storage/save_checkpoint.c \
    examples/checkpoint-storage/test_save_checkpoint.c \
    -o "$TESTDIR/test_save"

"$TESTDIR/test_save"

echo
echo "ALL TESTS PASSED"
