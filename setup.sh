#!/usr/bin/env bash
# Creates ~/bookreader from the BlocksDS ARM9 template and builds it.
# Keep main.c in the same folder as this script.
set -e

here="$(cd "$(dirname "$0")" && pwd)"
templates="${BLOCKSDS:-/opt/wonderful/thirdparty/blocksds/core}/templates"
template="$templates/rom_arm9_only"
[ -d "$template" ] || template="$templates/rom_arm9"
[ -d "$template" ] || { echo "No ARM9 template found in $templates"; exit 1; }

project="$HOME/bookreader"
mkdir -p "$project"
cp -r "$template/." "$project/"
cp "$here/main.c" "$project/source/main.c"
cd "$project"

sed -i \
  -e 's/^NAME[[:space:]]*:=.*/NAME\t\t:= bookreader/' \
  -e 's/^GAME_TITLE[[:space:]]*:=.*/GAME_TITLE\t:= DSi Book Reader/' \
  -e 's/^GAME_SUBTITLE[[:space:]]*:=.*/GAME_SUBTITLE\t:= Version 2.0/' \
  -e 's/^GAME_AUTHOR[[:space:]]*:=.*/GAME_AUTHOR\t:= Dylin Kirkpatrick/' \
  -e 's/^GFXDIRS[[:space:]]*:=.*/GFXDIRS\t\t:=/' \
  -e 's/^BINDIRS[[:space:]]*:=.*/BINDIRS\t\t:=/' \
  -e 's/^AUDIODIRS[[:space:]]*:=.*/AUDIODIRS\t:=/' \
  Makefile

make
echo "Done: $project/bookreader.nds"
