#!/bin/bash
# Builds SDL3, FreeType and RmlUi as static libraries into ext/<linux|win>.
set -e
cd "$(dirname "$0")/../ext"
P=$1; OUT=$PWD/$P; EXTRA=(); [ "$P" = win ] && EXTRA=(-DCMAKE_TOOLCHAIN_FILE=$PWD/../cmake/mingw.cmake)
b(){ cmake -S "$1" -B "build-$P/$1" -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=OFF -DCMAKE_INSTALL_PREFIX="$OUT" -DCMAKE_PREFIX_PATH="$OUT" "${EXTRA[@]}" "${@:2}" && cmake --build "build-$P/$1" && cmake --install "build-$P/$1"; }
b freetype -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_BZIP2=ON -DFT_DISABLE_PNG=ON -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON
b rmlui -DRMLUI_SAMPLES=OFF -DRMLUI_FONT_ENGINE=freetype -DBUILD_TESTING=OFF
b sdl -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_WAYLAND=OFF -DSDL_CAMERA=OFF -DSDL_GPU=OFF -DSDL_RENDER=OFF
