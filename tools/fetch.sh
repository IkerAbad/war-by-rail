#!/bin/bash
# Downloads the three libraries the window needs, pinned to a version, into ext/.
set -e
mkdir -p "$(dirname "$0")/../ext"; cd "$(dirname "$0")/../ext"
get(){ [ -d "$1" ] || git -c advice.detachedHead=false clone -q --depth 1 -b "$2" "https://github.com/$3" "$1"; }
get sdl release-3.4.8 libsdl-org/SDL        # zlib licence
get rmlui 6.3 mikke89/RmlUi                 # MIT licence
get freetype VER-2-14-3 freetype/freetype   # FreeType licence
