#!/bin/sh
# Fun with SWMR: run the writer and reader together.
#
# The writer must be alive and publishing while the reader watches, so
# this script launches the reader in the background (it retries until
# the file appears) and runs the writer in the foreground.
#
# Usage: fun_swmr.sh <directory containing the fun_swmr_* programs>
# Edward Hartnett, Intelligent Data Design, Inc.

set -e
DIR="${1:-.}"
FILE="fun_swmr.nc"
rm -f "$FILE"

"$DIR/fun_swmr_reader" "$FILE" &
READER=$!
"$DIR/fun_swmr_writer" "$FILE"
wait "$READER"
