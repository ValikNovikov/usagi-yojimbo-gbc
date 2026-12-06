#!/bin/sh
set -eu
cd "$(dirname "$0")"

# Run the maintained host regressions. The historical graphics-piece test
# requires a reference fixture that is not present in this checkout.
exec ./test-v173.sh
