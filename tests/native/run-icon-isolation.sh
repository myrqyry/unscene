#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
repo="$PWD"
peer=$(realpath "${1:-../obs-streaming-media}")
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
cxx="${CXX:-g++}"
"$cxx" -std=c++17 -fPIC tests/native/icon-isolation-probe.cpp $(pkg-config --cflags --libs Qt6Widgets) -o "$d/probe"
"$cxx" -std=c++17 -fPIC -shared tests/native/icon-isolation-module.cpp -DICON_NAMESPACE=unscene_dockicons -I"$repo/src" $(pkg-config --cflags --libs Qt6Widgets Qt6Svg) -o "$d/unscene.so"
"$cxx" -std=c++17 -fPIC -shared tests/native/icon-isolation-module.cpp -DICON_NAMESPACE=streaming_media_dockicons -I"$peer/src" $(pkg-config --cflags --libs Qt6Widgets Qt6Svg) -o "$d/media.so"
QT_QPA_PLATFORM=offscreen "$d/probe" "$d/media.so" "$d/unscene.so"
QT_QPA_PLATFORM=offscreen "$d/probe" "$d/unscene.so" "$d/media.so"
