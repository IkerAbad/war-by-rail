#!/bin/bash
# tools/run.sh <game> <script> [width height]: plays a script in a virtual screen and turns the pictures into PNG
S=$(mktemp -d); export LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER=x11
timeout ${T:-120} xvfb-run -a -s "-screen 0 2600x1500x24" "$1" --script "$2" --size ${3:-1680} ${4:-940} --save "$S/partida.sav" 2>&1 | grep -v -E "^(MESA|libEGL)" | tail -${L:-25}; r=${PIPESTATUS[0]}
for f in $(grep -oE '[^ ]+\.bmp' "$2"); do [ -f "$f" ] && python3 -c "import sys;from PIL import Image;Image.open(sys.argv[1]).save(sys.argv[1][:-3]+'png')" "$f" && rm "$f"; done; rm -rf "$S"; exit $r
