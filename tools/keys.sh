#!/bin/sh
# Scripted input to the main menu with DOS32_EPOCH=788918400 (page 37 asked).
# English at 20 s, the manual's code for page 37 at 30-37 s, enter at 40 s.
# The code is read from your own GEOSCAPE.EXE (run_lift.py --code 37).
C=$(py -3 "$(dirname "$0")/../run_lift.py" --code 37)
K="20:click@160;100"; t=30
for d in $(echo "$C" | fold -w1); do K="$K,$t:$d"; t=$((t+1)); done
echo "$K,40:enter"
